#!/bin/bash
# Install the exact compiler and Wasm standard library in this remote job only.
set -euo pipefail
[[ -n "${NI_BUILD_REMOTE_JOB:-}" ]] || { echo 'Remote whole-job execution required' >&2; exit 2; }
export RUSTUP_HOME="$HOME/tools/rustup" CARGO_HOME="$HOME/tools/cargo" CARGO_BUILD_JOBS=16
mkdir -p "$HOME/tools" .qualification/guests .qualification/metadata
curl --fail --location --retry 2 --silent --show-error https://static.rust-lang.org/rustup/dist/x86_64-unknown-linux-gnu/rustup-init -o "$HOME/tools/rustup-init"
sha256sum "$HOME/tools/rustup-init"
chmod +x "$HOME/tools/rustup-init"
"$HOME/tools/rustup-init" -y --no-modify-path --profile minimal --default-toolchain 1.96.1 --target wasm32-unknown-unknown
export PATH="$CARGO_HOME/bin:$PATH"
rustc --version
cargo --version
cp -a sdk/rust "$HOME/rust-workspace"
(cd "$HOME/rust-workspace" && cargo build --release --manifest-path qualification/Cargo.toml)
cp "$HOME/rust-workspace/qualification/target/wasm32-unknown-unknown/release/smoothie_plugin_qualification_guest.wasm" .qualification/guests/rust.wasm
cp "$HOME/rust-workspace/qualification/Cargo.lock" .qualification/metadata/rust-Cargo.lock
printf '{"type":"summary","language":"Rust","fixture":"compiled","target":"wasm32-unknown-unknown"}\n'
