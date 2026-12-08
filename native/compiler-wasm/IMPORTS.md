# Screen compiler module imports

Audit of `data/system/screen-compiler-v1.wasm` (plan `docs/plan/2026-11-20-compiled-screens-plain-folders.md`, Task 6.1
Step 2), produced by `native/compiler-wasm/imports.py` on every `build.sh` run. The `system_tool` admission profile
(`native/plugins/src/module_inspector.cpp`) accepts exactly these imports with exactly these signatures; the host
implementations are in `native/plugins/src/compiler_imports.cpp`. Any new import fails the build until it is audited
here and implemented there.

| module | name | signature | host behaviour |
|---|---|---|---|
| smoothie_compiler_v1 | source_size | (i32 path, i32 len) -> i64 | size of the source file (one read through the job's `SourceReader`, cached for the following calls); -1 not found; -2 after the job deadline (traps the job) |
| smoothie_compiler_v1 | source_mtime | (i32 path, i32 len) -> i64 | modification time of that file (the reader's stamp, seconds) |
| smoothie_compiler_v1 | source_read | (i32 path, i32 len, i64 offset, i32 dst, i32 len) -> i32 | copies bytes of the cached file; bytes copied, -1 not found |
| smoothie_compiler_v1 | output_write | (i32 ptr, i32 len) -> i32 | appends to the job output; -1 above the output limit |
| smoothie_compiler_v1 | log | (i32 level, i32 ptr, i32 len) -> i32 | device log line (at most 512 bytes kept) |
| wasi_snapshot_preview1 | fd_write | (i32 fd, i32 iovs, i32 iovs_len, i32 nwritten) -> i32 | fd 1 and 2 go to `log`; other descriptors EBADF |
| wasi_snapshot_preview1 | fd_seek | (i32 fd, i64 offset, i32 whence, i32 newoffset) -> i32 | EBADF (the module opens no files) |
| wasi_snapshot_preview1 | fd_close | (i32 fd) -> i32 | EBADF |

All pointer arguments are checked against the instance's linear memory by WAMR before the host function runs (native
signatures with `*~`), so an out-of-range pointer traps the job instead of reaching host memory.

Exports: `memory`, `_initialize` (WASI reactor start, called once after instantiation), `scc_abi_version`, `scc_alloc`,
`scc_free`, `scc_compile`, `scc_customize`. Records: `native/compiler-wasm/include/smoothie_control/compiler_job.hpp`.

Build (wasi-sdk 27.0, `-O2 -fno-exceptions -fno-rtti -ffp-contract=off`, MVP plus bulk memory, sign extension,
non-trapping float-to-int and mutable globals; no reference types, so the firmware's WAMR configuration loads it):
1,498,832 bytes, 914 functions, memory 13 initial / 128 maximum pages, 256 KiB shadow stack.
