// Exercise the decoded-screen cache with one failed allocation at a time.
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
        DefinitionCache cache(DefinitionCacheLimits{2, 128});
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
    // A failed insertion at capacity must preserve the previously usable entry,
    // including when a later successful insert needs to evict it.
    unsigned populated_failures = 0;
    for (long fail_at = 0; fail_at < 32; ++fail_at) {
        DefinitionCache cache(DefinitionCacheLimits{1, 8});
        const DefinitionKey existing{"revision", "existing.yaml", "digest"};
        const DefinitionKey incoming{"revision", "incoming.yaml", "digest"};
        auto original = std::make_shared<ScreenDefinition>();
        auto replacement = std::make_shared<ScreenDefinition>();
        cache.insert(existing, original, 8);
        bool failed = false;
        allocations_before_failure = fail_at;
        try { cache.insert(incoming, replacement, 8); }
        catch (const std::bad_alloc &) { failed = true; }
        allocations_before_failure = -1;
        if (!failed) continue;
        ++populated_failures;
        if (cache.find(existing) != original || cache.find(incoming)) return 1;
        cache.insert(incoming, replacement, 8);
        if (cache.find(existing) || cache.find(incoming) != replacement) return 1;
    }
    if (!populated_failures) return 1;
    std::cout << "{\"type\":\"result\",\"suite\":\"cache_allocation_failure\",\"decoded_injected\":" << decoded_failures
              << ",\"populated_injected\":" << populated_failures << ",\"status\":\"passed\"}\n";
}
