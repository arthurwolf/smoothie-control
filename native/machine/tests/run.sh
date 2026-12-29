#!/usr/bin/env bash
# Invoke only through the installed whole-job ni-build service.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
root=$(pwd)
build=$(mktemp -d "$root/.machine-verification.XXXXXX")
trap 'rm -rf -- "$build"' EXIT
mkdir qualification-output
suite=${1:-all}
bun=/home/arthur/.bun/bin/bun
if [[ "$suite" == all || "$suite" == typescript ]]; then
  mkdir "$build/typescript-tools"
  cat > "$build/typescript-tools/package.json" <<'JSON'
{"private":true,"devDependencies":{"typescript":"7.0.2","@types/bun":"1.4.3"}}
JSON
  (cd "$build/typescript-tools" && "$bun" install --ignore-scripts --backend=copyfile --cache-dir "$build/package-cache")
  python3 - "$root" "$build" <<'PY'
import json,sys
from pathlib import Path
root,build=map(Path,sys.argv[1:])
config={'compilerOptions':{'target':'ES2022','module':'ESNext','moduleResolution':'Bundler','strict':True,'noImplicitAny':True,'noUncheckedIndexedAccess':True,'exactOptionalPropertyTypes':True,'allowImportingTsExtensions':True,'noEmit':True,'lib':['ES2022','DOM'],'types':['bun'],'typeRoots':[str(build/'typescript-tools/node_modules/@types')],'paths':{'@smoothie-control/contracts':[str(root/'packages/contracts/src/index.ts')]}},'include':[str(root/'packages/machine/src/**/*.ts')]}
(build/'tsconfig.json').write_text(json.dumps(config))
PY
  "$bun" "$build/typescript-tools/node_modules/typescript/bin/tsc" --version
  "$bun" "$build/typescript-tools/node_modules/typescript/bin/tsc" --project "$build/tsconfig.json"
  "$bun" --version
  "$bun" test packages/machine/src/test
fi
if [[ "$suite" == all || "$suite" == native ]]; then
  g++ --version
  includes=(-Icontracts/native/include -Inative/machine/include -Inative/machine/src)
  core_sources=(native/core/src/json_text.cpp native/core/src/content_encode.cpp native/core/src/typed_validation.cpp native/core/src/content.cpp native/core/src/content_decode.cpp)
  # Compile the actual core consumer units under the embedded strict boundary too.
  g++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fsyntax-only "${includes[@]}" -Inative/core/include -Inative/core/src "${core_sources[@]}"
  # Exercise the embedded public boundary without requiring RTTI or exceptions.
  g++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fsyntax-only "${includes[@]}" native/machine/src/*.cpp native/machine/src/protocol/*.cpp
  g++ -std=c++17 -O1 -g -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer "${includes[@]}" native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/machine/tests/machine_tests.cpp native/machine/tests/intent_parity.cpp native/machine/tests/telemetry_parity.cpp -o "$build/machine-tests"
  "$build/machine-tests"
  "$bun" packages/machine/src/test/compare_trace.ts "$build/machine-tests"
  g++ -std=c++17 -O1 -g -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer "${includes[@]}" -Inative/core/include -Inative/core/src native/machine/src/*.cpp native/machine/src/protocol/*.cpp "${core_sources[@]}" native/machine/tests/parity_trace.cpp -ffunction-sections -fdata-sections -Wl,--gc-sections -o "$build/parity-trace"
  "$bun" packages/machine/src/test/shared_parity_trace.ts "$build/parity-trace"
  cp "$build/parity-trace" qualification-output/parity-trace
  cp "$build/machine-tests" qualification-output/machine-tests
fi
if [[ "$suite" == cmake ]]; then
  python3 native/machine/tests/tools/install_cmake.py "$build/cmake-tools"
  cmake="$build/cmake-tools/cmake/data/bin/cmake"
  "$cmake" --version
  "$cmake" -S native/machine/tests -B "$build/cmake-build" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS=-fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer'
  "$cmake" --build "$build/cmake-build" --parallel 2
  "$build/cmake-tools/cmake/data/bin/ctest" --test-dir "$build/cmake-build" --output-on-failure
  cp "$build/cmake-build/machine/sc_machine_tests" qualification-output/machine-tests
fi
if [[ "$suite" == probing ]]; then
  g++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Icontracts/native/include -Inative/machine/include -Inative/machine/src \
    native/machine/src/{probe_measurement,probe_scan,probe_bore,probe_touch,probe_write,probe_path,probe_run,probe_history,probe_session,protocol/numeric_fields,diagnostics}.cpp \
    native/machine/tests/probe_geometry.cpp -o qualification-output/probe-geometry
  qualification-output/probe-geometry
fi
