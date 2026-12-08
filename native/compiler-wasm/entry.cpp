// The screen compiler as a WASI reactor module for the device (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md
// §3.8, Tasks 6.1 and 6.5): the `sc_compiler` sources and the embedded binary component registry behind the
// `smoothie_compiler_v1` contract. The host (native/plugins/src/screen_compiler_module.cpp) calls `_initialize` once,
// then one export per job. Records are defined in compiler_job.hpp.
//
// Imports (module `smoothie_compiler_v1`):
//   source_size(path, path_len) -> i64     file size; -1 no such file, -2 read failure / deadline (the job then fails)
//   source_mtime(path, path_len) -> i64    modification time in seconds of the file source_size just answered
//   source_read(path, path_len, offset i64, dst, len) -> i32   bytes copied (< len only at the end), < 0 failure
//   output_write(ptr, len) -> i32          appends to the job's output; < 0 when the output limit is reached
//   log(level, ptr, len) -> i32            diagnostics for the device log (never required for a result)
// Exports: memory, _initialize, scc_abi_version, scc_alloc, scc_free, scc_compile, scc_customize.
// The component registry and its digest are compiled in, so the module digest the firmware pins covers both.
#include <smoothie_control/compiler_job.hpp>
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_compiler.hpp>
#include <cstdint>
#include <cstdlib>
#include <string>

#define SCC_IMPORT(name) __attribute__((import_module("smoothie_compiler_v1"), import_name(name)))
#define SCC_EXPORT(name) __attribute__((export_name(name)))

extern "C" {
SCC_IMPORT("source_size") std::int64_t host_source_size(const char* path, std::uint32_t length);
SCC_IMPORT("source_mtime") std::int64_t host_source_mtime(const char* path, std::uint32_t length);
SCC_IMPORT("source_read") std::int32_t host_source_read(const char* path, std::uint32_t length, std::int64_t offset, std::uint8_t* dst,
                                                       std::uint32_t capacity);
SCC_IMPORT("output_write") std::int32_t host_output_write(const std::uint8_t* data, std::uint32_t length);
SCC_IMPORT("log") std::int32_t host_log(std::int32_t level, const char* text, std::uint32_t length);
}

using namespace smoothie_control;
namespace job = smoothie_control::compiler_job;

namespace {
constexpr std::uint32_t kReadChunk = 65536;
bool output_failed = false;

void output(const Bytes& bytes) {
    if (host_output_write(bytes.data(), std::uint32_t(bytes.size())) < 0) output_failed = true;
}

std::optional<SourceFile> read_source(std::string_view path) {
    const auto size = host_source_size(path.data(), std::uint32_t(path.size()));
    if (size < 0) return std::nullopt;
    const auto mtime = host_source_mtime(path.data(), std::uint32_t(path.size()));
    SourceFile file{std::string(path), Bytes(std::size_t(size)), SourceStamp{std::uint64_t(size), mtime}};
    std::size_t done = 0;
    while (done < file.bytes.size()) {
        const auto want = std::uint32_t(std::min<std::size_t>(kReadChunk, file.bytes.size() - done));
        const auto got = host_source_read(path.data(), std::uint32_t(path.size()), std::int64_t(done), file.bytes.data() + done, want);
        if (got <= 0) return std::nullopt;   // the file shrank or the host refused: the compile reports it missing
        done += std::size_t(got);
    }
    return file;
}

std::int32_t internal(const char* message) {
    host_log(3, message, std::uint32_t(std::char_traits<char>::length(message)));
    output(job::encode_error("compiler_internal", message));
    return job::internal_error;
}
}  // namespace

extern "C" {
SCC_EXPORT("scc_abi_version") std::int32_t scc_abi_version() { return job::kAbi; }
SCC_EXPORT("scc_alloc") void* scc_alloc(std::uint32_t size) { return std::malloc(size ? size : 1); }
SCC_EXPORT("scc_free") void scc_free(void* pointer) { std::free(pointer); }

/** 0: output = SCPK pack. 1: output = SCD1 diagnostics. 2: output = SCE1 (malformed job or output overflow). */
SCC_EXPORT("scc_compile") std::int32_t scc_compile(const std::uint8_t* data, std::uint32_t length) {
    output_failed = false;
    const auto decoded = job::decode_compile_job(data, length);
    if (!decoded) return internal("Malformed compile job (firmware and screen compiler module out of step?)");
    CompileInput input;
    input.source_path = decoded->source_path;
    input.target = decoded->target;
    input.limits = decoded->limits;
    input.pc_stamps = decoded->pc_stamps;
    input.retain_adaptive_variants = decoded->retain_adaptive_variants;
    input.read = read_source;
    input.registry = &generated_component_registry();
    input.registry_sha256 = generated_registry_sha256_bytes();
    const auto result = compile_source(input);
    if (result.ok) output(result.pack);
    else output(job::encode_diagnostics(result.diagnostics));
    if (output_failed) return internal("Compile output exceeds the host output limit");
    return result.ok ? job::ok : job::diagnostics;
}

/** 0: output = SCC1 customization result. 1: output = SCE1 error of customize_screen_yaml. 2: malformed job. */
SCC_EXPORT("scc_customize") std::int32_t scc_customize(const std::uint8_t* data, std::uint32_t length) {
    output_failed = false;
    const auto decoded = job::decode_customize_job(data, length);
    if (!decoded) return internal("Malformed customize job (firmware and screen compiler module out of step?)");
    auto result = customize_screen_yaml(decoded->base, decoded->current, decoded->customization, decoded->limits,
                                        &generated_component_registry());
    if (result.ok) output(job::encode_customization(result.value));
    else output(job::encode_error(result.error.code, result.error.message));
    if (output_failed) return internal("Customize output exceeds the host output limit");
    return result.ok ? job::ok : job::diagnostics;
}
}
