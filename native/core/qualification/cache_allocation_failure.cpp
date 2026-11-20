// Exercise both real screen caches with one failed allocation at a time.
#include "definition_cache.hpp"
#include <cstdlib>
#include <iostream>
#include <new>

namespace {
long allocations_before_failure = -1;
}
void *operator new(std::size_t bytes) {
    if (allocations_before_failure == 0) {
        allocations_before_failure = -1;
        throw std::bad_alloc();
    }
    if (allocations_before_failure > 0) --allocations_before_failure;
    if (void *p = std::malloc(bytes ? bytes : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }

int main() {
    using namespace smoothie_control;
    using namespace smoothie_control::detail;
    unsigned decoded_failures = 0;
    for (long fail_at = 0; fail_at < 32; ++fail_at) {
        DefinitionCache cache(DefinitionCacheLimits{2, 128, 16});
        const DefinitionKey first{"revision", "first.yaml", "digest"};
        const DefinitionKey second{"revision", "second.yaml", "digest"};
        auto definition = std::make_shared<ScreenDefinition>();
        bool failed = false;
        allocations_before_failure = fail_at;
        try { cache.insert(first, definition, 8); }
        catch (const std::bad_alloc &) { failed = true; }
        allocations_before_failure = -1;
        if (!failed) continue;
        ++decoded_failures;
        auto stats = cache.stats();
        if (stats.entries != 0 || stats.source_bytes != 0) {
            std::cerr << "failed decoded insertion changed cache occupancy at allocation " << fail_at << '\n';
            return 1;
        }
        cache.insert(second, definition, 8);
        if (cache.find(second) != definition) {
            std::cerr << "decoded cache unusable after allocation failure at " << fail_at << '\n';
            return 1;
        }
        cache.retain_revision("different");
        stats = cache.stats();
        if (stats.entries || stats.source_bytes) {
            std::cerr << "decoded cache cleanup failed after allocation failure at " << fail_at << '\n';
            return 1;
        }
    }
    if (!decoded_failures) return 1;
    unsigned failed_allocations = 0;
    for (long fail_at = 0; fail_at < 32; ++fail_at) {
        DefinitionCache cache(DefinitionCacheLimits{2, 128, 16});
        const DefinitionKey first{"revision", "first.yaml", "digest"};
        const DefinitionKey second{"revision", "second.yaml", "digest"};
        bool failed = false;
        allocations_before_failure = fail_at;
        try { cache.insert_compiled(first, Bytes{1, 2, 3}); }
        catch (const std::bad_alloc &) { failed = true; }
        allocations_before_failure = -1;
        if (!failed) continue;
        ++failed_allocations;
        auto stats = cache.stats();
        if (stats.compiled_entries != 0 || stats.compiled_bytes != 0) {
            std::cerr << "failed insertion changed cache occupancy at allocation " << fail_at << '\n';
            return 1;
        }
        cache.insert_compiled(second, Bytes{4, 5});
        const auto *value = cache.find_compiled(second);
        if (!value || *value != Bytes({4, 5})) {
            std::cerr << "cache unusable after allocation failure at " << fail_at << '\n';
            return 1;
        }
        cache.retain_revision("different");
        stats = cache.stats();
        if (stats.compiled_entries || stats.compiled_bytes) {
            std::cerr << "cache cleanup failed after allocation failure at " << fail_at << '\n';
            return 1;
        }
    }
    if (!failed_allocations) return 1;
    // A failed insertion at capacity must preserve the previously usable entry,
    // including when a later successful insert needs to evict it.
    unsigned populated_failures = 0;
    for (bool compiled : {false, true}) {
        unsigned tier_failures = 0;
        for (long fail_at = 0; fail_at < 32; ++fail_at) {
            DefinitionCache cache(DefinitionCacheLimits{1, 8, 3});
            const DefinitionKey existing{"revision", "existing.yaml", "digest"};
            const DefinitionKey incoming{"revision", "incoming.yaml", "digest"};
            auto original = std::make_shared<ScreenDefinition>();
            auto replacement = std::make_shared<ScreenDefinition>();
            if (compiled) cache.insert_compiled(existing, Bytes{1, 2, 3});
            else cache.insert(existing, original, 8);
            Bytes value{4, 5, 6};
            bool failed = false;
            allocations_before_failure = fail_at;
            try {
                if (compiled) cache.insert_compiled(incoming, std::move(value));
                else cache.insert(incoming, replacement, 8);
            } catch (const std::bad_alloc &) { failed = true; }
            allocations_before_failure = -1;
            if (!failed) continue;
            ++tier_failures;
            if (compiled) {
                const auto *kept = cache.find_compiled(existing);
                if (!kept || *kept != Bytes({1, 2, 3}) || cache.find_compiled(incoming)) return 1;
                cache.insert_compiled(incoming, Bytes{4, 5, 6});
                if (cache.find_compiled(existing) || !cache.find_compiled(incoming)) return 1;
            } else {
                if (cache.find(existing) != original || cache.find(incoming)) return 1;
                cache.insert(incoming, replacement, 8);
                if (cache.find(existing) || cache.find(incoming) != replacement) return 1;
            }
        }
        if (!tier_failures) return 1;
        populated_failures += tier_failures;
    }
    std::cout << "{\"type\":\"result\",\"suite\":\"cache_allocation_failure\",\"compiled_injected\":"
              << failed_allocations << ",\"decoded_injected\":" << decoded_failures
              << ",\"populated_injected\":" << populated_failures << ",\"status\":\"passed\"}\n";
}
