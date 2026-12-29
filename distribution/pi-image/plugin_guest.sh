# Sourced only for the scene-only reference guest.
prepare_plugin_guest() {
    local work=$1 root=$PWD
    local cache=/data/smoothie-control-esp32-validation-deps-20261013/dependencies/wamr-2.4.4.tar.gz
    local digest=03ad51037f06235577b765ee042a462326d8919300107af4546719c35525b298
    test -n "${NI_BUILD_REMOTE_JOB:-}" && test -f "$work/.scratch-reaper" || return 64
    # Use the same checksum-pinned CMake tool as machine qualification.
    (cd "$work" && python3 -B "$root/native/machine/tests/tools/install_cmake.py" cmake-tools)
    # Leave the shared cache untouched and validate the job's private bytes.
    if ! { test -f "$cache" && test ! -L "$cache" &&
           cp --reflink=auto "$cache" "$work/wamr.tar.gz" &&
           printf '%s  %s\n' "$digest" "$work/wamr.tar.gz" | sha256sum --quiet -c -; }; then
        curl -fsSL --retry 3 --retry-all-errors -m 300 \
            https://codeload.github.com/bytecodealliance/wasm-micro-runtime/tar.gz/refs/tags/WAMR-2.4.4 \
            -o "$work/wamr.tar.gz"
    fi
    printf '%s  %s\n' "$digest" "$work/wamr.tar.gz" | sha256sum -c -
}

build_plugin_guest() {
    local work=$1 tree=$2 tc="$SC_AARCH64_TOOLCHAIN/bin/aarch64-none-linux-gnu"
    local cmake="$work/cmake-tools/cmake/data/bin/cmake" target=smoothie-plugin-guest
    local flags="-ffile-prefix-map=$tree=/usr/src/smoothie-control-pi -ffile-prefix-map=$SC_AARCH64_TOOLCHAIN=/opt/arm-toolchain"
    if [ -n "${SC_PI_COMPILER_EMULATOR:-}" ]; then
        flags+=" -wrapper $SC_PI_COMPILER_EMULATOR,-cpu,max"
    fi
    mkdir "$tree/wamr"
    tar -xzf "$work/wamr.tar.gz" --strip-components=1 -C "$tree/wamr"
    export SOURCE_DATE_EPOCH=1791244800
    "$cmake" -S native/plugins/test -B "$tree/guest-build" \
        -DCMAKE_BUILD_TYPE=MinSizeRel -DWAMR_ROOT="$tree/wamr" -DSC_PI_GUEST_RUNNER=ON \
        -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
        -DCMAKE_C_COMPILER="$tc-gcc" -DCMAKE_CXX_COMPILER="$tc-g++" -DCMAKE_ASM_COMPILER="$tc-gcc" \
        -DCMAKE_C_FLAGS="$flags" -DCMAKE_CXX_FLAGS="$flags" -DCMAKE_ASM_FLAGS="$flags" \
        -DCMAKE_SKIP_RPATH=ON
    "$cmake" --build "$tree/guest-build" --target "$target" --parallel 4
    install -m 0755 "$tree/guest-build/$target" "host-output/$target"
    install -m 0644 "$tree/wamr/LICENSE" host-output/wamr-license
}

stage_plugin_guest() {
    python3 -B - "$1/data/screens/src/plugin-hello" <<'PY'
import hashlib
from pathlib import Path
import sys
sys.path.insert(0, "firmware/tools")
from build_sd_content import read_metadata, stage_package

target = Path(sys.argv[1])
package, _, _ = stage_package(Path("demos/plugin-hello"), target)
metadata = read_metadata(target, "package.yaml")
expected = [{"id": "hello", "wasm_path": "plugins/hello.wasm", "permissions": ["scene"]}]
if package != "hello" or metadata.get("entry_screen") != "home.yaml" or metadata.get("plugins") != expected:
    raise SystemExit("Unexpected plugin reference declaration")
module = target / "plugins/hello.wasm"
if [path for path in target.rglob("*") if path.suffix.lower() == ".wasm"] != [module]:
    raise SystemExit("Expected one reference module")
with module.open("rb") as stream:
    digest = hashlib.file_digest(stream, "sha256").hexdigest()
if digest != "14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442":
    raise SystemExit("Unexpected reference module digest")
PY
}
