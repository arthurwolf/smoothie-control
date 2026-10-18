// Budget, recency and revision rules of the RAM cache of verified documents.
#include "sc_platform/content_bytes_cache.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;

static unsigned checks = 0;
#define CHECK(condition)                                                                \
    do {                                                                                \
        ++checks;                                                                       \
        if (!(condition)) {                                                             \
            std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #condition "\n"; \
            std::exit(1);                                                               \
        }                                                                               \
    } while (false)

namespace {

std::shared_ptr<const Bytes> document(size_t size, uint8_t fill = 1) {
    return std::make_shared<const Bytes>(size, fill);
}

void a_stored_document_is_found_with_its_digest() {
    ContentBytesCache cache(100);
    cache.insert("rev", "a.yaml", "digest-a", document(10, 7));
    auto found = cache.find("rev", "a.yaml");
    CHECK(found && found->sha256 == "digest-a" && found->bytes->size() == 10 && (*found->bytes)[0] == 7);
    CHECK(!cache.find("rev", "b.yaml"));
    CHECK(!cache.find("other", "a.yaml"));
}

void the_least_recently_used_document_is_evicted_first() {
    ContentBytesCache cache(30);
    cache.insert("rev", "a.yaml", "a", document(10));
    cache.insert("rev", "b.yaml", "b", document(10));
    cache.insert("rev", "c.yaml", "c", document(10));
    CHECK(cache.find("rev", "a.yaml")); // a becomes newest, b is now oldest
    cache.insert("rev", "d.yaml", "d", document(10));
    CHECK(!cache.contains("rev", "b.yaml"));
    CHECK(cache.contains("rev", "a.yaml") && cache.contains("rev", "c.yaml") && cache.contains("rev", "d.yaml"));
    CHECK(cache.used_bytes() == 30);
}

void a_document_larger_than_the_budget_is_not_stored() {
    ContentBytesCache cache(30);
    cache.insert("rev", "huge.yaml", "h", document(31));
    CHECK(cache.entry_count() == 0 && cache.used_bytes() == 0);
}

void one_large_document_evicts_several_small_ones() {
    ContentBytesCache cache(30);
    for (const char *name : {"a.yaml", "b.yaml", "c.yaml"})
        cache.insert("rev", name, name, document(10));
    cache.insert("rev", "big.yaml", "big", document(25));
    CHECK(cache.entry_count() == 1 && cache.contains("rev", "big.yaml") && cache.used_bytes() == 25);
}

void inserting_the_same_identity_replaces_the_entry_without_double_counting() {
    ContentBytesCache cache(100);
    cache.insert("rev", "a.yaml", "old", document(40));
    cache.insert("rev", "a.yaml", "new", document(20));
    CHECK(cache.entry_count() == 1 && cache.used_bytes() == 20);
    CHECK(cache.find("rev", "a.yaml")->sha256 == "new");
}

void a_zero_budget_disables_the_cache() {
    ContentBytesCache cache(0);
    cache.insert("rev", "a.yaml", "a", document(1));
    CHECK(cache.entry_count() == 0);
}

void retaining_a_revision_drops_every_other_revision() {
    ContentBytesCache cache(100);
    cache.insert("old", "a.yaml", "a", document(10));
    cache.insert("new", "a.yaml", "a2", document(10));
    cache.insert("old", "b.yaml", "b", document(10));
    cache.retain_revision("new");
    CHECK(cache.entry_count() == 1 && cache.contains("new", "a.yaml") && cache.used_bytes() == 10);
}

void a_hit_shares_the_bytes_instead_of_copying_them() {
    ContentBytesCache cache(100);
    auto stored = document(10);
    cache.insert("rev", "a.yaml", "a", stored);
    CHECK(cache.find("rev", "a.yaml")->bytes.get() == stored.get());
}

} // namespace

int main() {
    a_stored_document_is_found_with_its_digest();
    the_least_recently_used_document_is_evicted_first();
    a_document_larger_than_the_budget_is_not_stored();
    one_large_document_evicts_several_small_ones();
    inserting_the_same_identity_replaces_the_entry_without_double_counting();
    a_zero_budget_disables_the_cache();
    retaining_a_revision_drops_every_other_revision();
    a_hit_shares_the_bytes_instead_of_copying_them();
    std::cout << "content bytes cache: " << checks << " checks passed\n";
    return 0;
}
