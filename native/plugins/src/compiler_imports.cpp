// Import implementations of the screen compiler module (plan Task 6.2). WAMR checks every `*~` pointer/length pair
// against the instance's linear memory before these run; the remaining pointers (WASI iovecs) are checked here.
#include "compiler_imports.hpp"
#include <algorithm>
#include <cstring>

namespace smoothie_control::plugins::compiler_imports {
namespace {
constexpr std::int32_t kWasiBadf = 8;
constexpr std::size_t kLogBytes = 512;

JobContext* context(wasm_exec_env_t env) {
    auto* inst = wasm_runtime_get_module_inst(env);
    auto* job = static_cast<JobContext*>(wasm_runtime_get_custom_data(inst));
    if (!job || job->magic != kMagic) {
        wasm_runtime_set_exception(inst, "compiler import outside a compile job");
        return nullptr;
    }
    if (job->now_ms && job->now_ms() > job->deadline_ms) {
        job->timed_out = true;
        wasm_runtime_set_exception(inst, "compile job deadline exceeded");
        return nullptr;
    }
    return job;
}
const std::optional<SourceFile>* lookup(JobContext& job, const char* path, std::uint32_t length) {
    const std::string_view wanted(path, length);
    if (!job.has_cache || job.cached_path != wanted) {
        job.cached_path.assign(wanted);
        job.cached = (job.read && *job.read) ? (*job.read)(wanted) : std::nullopt;
        job.has_cache = true;
    }
    return &job.cached;
}

std::int64_t source_size(wasm_exec_env_t env, const char* path, std::uint32_t length) {
    auto* job = context(env);
    if (!job) return -2;
    const auto& file = *lookup(*job, path, length);
    return file ? std::int64_t(file->bytes.size()) : -1;
}
std::int64_t source_mtime(wasm_exec_env_t env, const char* path, std::uint32_t length) {
    auto* job = context(env);
    if (!job) return -2;
    const auto& file = *lookup(*job, path, length);
    return file ? file->stamp.mtime : -1;
}
std::int32_t source_read(wasm_exec_env_t env, const char* path, std::uint32_t length, std::int64_t offset, std::uint8_t* dst,
                         std::uint32_t capacity) {
    auto* job = context(env);
    if (!job) return -2;
    const auto& file = *lookup(*job, path, length);
    if (!file) return -1;
    if (offset < 0 || std::uint64_t(offset) > file->bytes.size()) return -1;
    const auto count = std::min<std::size_t>(capacity, file->bytes.size() - std::size_t(offset));
    std::memcpy(dst, file->bytes.data() + offset, count);
    return std::int32_t(count);
}
std::int32_t output_write(wasm_exec_env_t env, const std::uint8_t* data, std::uint32_t length) {
    auto* job = context(env);
    if (!job) return -2;
    if (length > job->max_output - std::min(job->max_output, job->output.size())) return -1;
    job->output.insert(job->output.end(), data, data + length);
    return 0;
}
std::int32_t log(wasm_exec_env_t env, std::int32_t level, const char* text, std::uint32_t length) {
    auto* job = context(env);
    if (!job) return -2;
    if (job->log) job->log(int(std::clamp<std::int32_t>(level, 0, 3)), std::string(text, std::min<std::size_t>(length, kLogBytes)));
    return 0;
}

std::int32_t fd_write(wasm_exec_env_t env, std::int32_t fd, std::uint32_t iovs, std::uint32_t count, std::uint32_t written) {
    auto* inst = wasm_runtime_get_module_inst(env);
    if (fd != 1 && fd != 2) return kWasiBadf;
    if (count > 1024 || !wasm_runtime_validate_app_addr(inst, iovs, std::uint64_t(count) * 8) ||
        !wasm_runtime_validate_app_addr(inst, written, 4)) {
        wasm_runtime_set_exception(inst, "fd_write out of bounds");
        return kWasiBadf;
    }
    const auto* vector = static_cast<const std::uint32_t*>(wasm_runtime_addr_app_to_native(inst, iovs));
    std::string text;
    std::uint32_t total = 0;
    for (std::uint32_t k = 0; k < count; ++k) {
        const std::uint32_t base = vector[2 * k], size = vector[2 * k + 1];
        if (!wasm_runtime_validate_app_addr(inst, base, size)) { wasm_runtime_set_exception(inst, "fd_write out of bounds"); return kWasiBadf; }
        const auto* bytes = static_cast<const char*>(wasm_runtime_addr_app_to_native(inst, base));
        if (text.size() < kLogBytes) text.append(bytes, std::min<std::size_t>(size, kLogBytes - text.size()));
        total += size;
    }
    auto* job = static_cast<JobContext*>(wasm_runtime_get_custom_data(inst));
    if (job && job->magic == kMagic && job->log && !text.empty()) job->log(fd == 2 ? 2 : 1, text);
    std::memcpy(wasm_runtime_addr_app_to_native(inst, written), &total, 4);
    return 0;
}
std::int32_t fd_seek(wasm_exec_env_t, std::int32_t, std::int64_t, std::int32_t, std::uint32_t) { return kWasiBadf; }
std::int32_t fd_close(wasm_exec_env_t, std::int32_t) { return kWasiBadf; }

NativeSymbol compiler_table[] = {
    {"source_size", reinterpret_cast<void*>(&source_size), "(*~)I", nullptr},
    {"source_mtime", reinterpret_cast<void*>(&source_mtime), "(*~)I", nullptr},
    {"source_read", reinterpret_cast<void*>(&source_read), "(*~I*~)i", nullptr},
    {"output_write", reinterpret_cast<void*>(&output_write), "(*~)i", nullptr},
    {"log", reinterpret_cast<void*>(&log), "(i*~)i", nullptr},
};
NativeSymbol wasi_table[] = {
    {"fd_write", reinterpret_cast<void*>(&fd_write), "(iiii)i", nullptr},
    {"fd_seek", reinterpret_cast<void*>(&fd_seek), "(iIii)i", nullptr},
    {"fd_close", reinterpret_cast<void*>(&fd_close), "(i)i", nullptr},
};
}  // namespace

NativeSymbol* symbols() { return compiler_table; }
std::uint32_t symbol_count() { return std::uint32_t(sizeof compiler_table / sizeof compiler_table[0]); }
NativeSymbol* wasi_symbols() { return wasi_table; }
std::uint32_t wasi_symbol_count() { return std::uint32_t(sizeof wasi_table / sizeof wasi_table[0]); }
}  // namespace smoothie_control::plugins::compiler_imports
