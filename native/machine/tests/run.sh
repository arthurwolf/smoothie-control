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
  # Exercise the embedded public boundary without requiring RTTI or exceptions.
  g++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fsyntax-only "${includes[@]}" native/machine/src/*.cpp native/machine/src/protocol/*.cpp
  g++ -std=c++17 -O1 -g -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer "${includes[@]}" native/machine/src/*.cpp native/machine/src/protocol/*.cpp native/machine/tests/machine_tests.cpp -o "$build/machine-tests"
  "$build/machine-tests"
  "$bun" packages/machine/src/test/compare_trace.ts "$build/machine-tests"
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
