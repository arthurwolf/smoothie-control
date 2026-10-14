#!/bin/bash
# Whole-job remote route only. Dependencies are task-owned and never installed globally.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
mkdir -p "$HOME/tools" .qualification/guests
curl --fail --location --retry 2 --silent --show-error https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-27/wasi-sdk-27.0-x86_64-linux.tar.gz -o "$HOME/tools/wasi.tar.gz"
sha256sum "$HOME/tools/wasi.tar.gz"
tar -xzf "$HOME/tools/wasi.tar.gz" -C "$HOME/tools"
clang="$HOME/tools/wasi-sdk-27.0-x86_64-linux/bin/clang"
clangxx="$HOME/tools/wasi-sdk-27.0-x86_64-linux/bin/clang++"
"$clang" --version | head -1
flags=(--target=wasm32-unknown-unknown -Os -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden -Isdk/c/include)
link=(-Wl,--no-entry -Wl,--export-memory -Wl,--max-memory=2097152 -Wl,-z,stack-size=32768)
"$clang" "${flags[@]}" "${link[@]}" sdk/c/src/*.c sdk/c/test/guest.c -o .qualification/guests/c.wasm
for source in sdk/c/src/*.c; do "$clang" "${flags[@]}" -c "$source" -o ".qualification/guests/$(basename "$source").o"; done
"$clangxx" "${flags[@]}" "${link[@]}" -std=c++17 -fno-exceptions -fno-rtti sdk/cpp/test-guest.cpp .qualification/guests/*.o -o .qualification/guests/cpp.wasm
curl --fail --location --retry 2 --silent --show-error https://github.com/oven-sh/bun/releases/download/bun-v1.4.0/bun-linux-x64.zip -o "$HOME/tools/bun.zip"
python3 - "$HOME/tools" <<'PY'
import pathlib,sys,zipfile
p=pathlib.Path(sys.argv[1]);zipfile.ZipFile(p/'bun.zip').extractall(p)
(p/'bun-linux-x64/bun').chmod(0o755)
PY
export PATH="$HOME/tools/bun-linux-x64:$PATH"
# Install a copy so package source and lockfile remain immutable in the verified snapshot.
cp -a sdk/assemblyscript "$HOME/assemblyscript"
(cd "$HOME/assemblyscript" && bun install --ignore-scripts && bun ./node_modules/assemblyscript/bin/asc.js test/guest.ts --config asconfig.json --target release --outFile "$OLDPWD/.qualification/guests/assemblyscript-raw.wasm")
bun sdk/test/finalize-guest.ts .qualification/guests/assemblyscript-raw.wasm .qualification/guests/assemblyscript.wasm
printf '{"type":"summary","guests":"C/C++/AssemblyScript compiled"}\n'
