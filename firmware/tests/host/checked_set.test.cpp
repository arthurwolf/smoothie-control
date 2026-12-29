// Host tests for CheckedSet (plan Task 4.1, §3.5): the RAM-efficient "already verified" set.
#include "sc_platform/checked_set.hpp"
#include <iostream>

using namespace smoothie_control::platform;
namespace {
int failures = 0;
#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition "\n"; \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

constexpr auto SD = ContentRoot::sd;
constexpr auto FLASH = ContentRoot::flash;
uint64_t k(const char* below_src, ContentRoot root = SD) { return CheckedSet::key(root, below_src); }
ChangeEvent event(ChangeKind kind, std::string relative, ContentRoot root = SD, ChangeOrigin origin = ChangeOrigin::mtp,
                  uint64_t generation = 1) {
    return ChangeEvent{ContentPath{root, std::move(relative)}, kind, origin, generation};
}
ChangeEvent written(std::string relative, ContentRoot root = SD) { return event(ChangeKind::written, std::move(relative), root); }

void pack_paths_and_format_events() {
    using content_layout::pack_relative;
    CHECK(pack_relative("round", "long/directory/name.yml") == "data/screens/compiled/round/long/directory/name.scpk");
    CHECK(pack_relative("round", "a.yaml.yaml") == "data/screens/compiled/round/a.yaml.scpk");
    CHECK(pack_relative("round", "a.yaml/sub") == "data/screens/compiled/round/a.yaml/sub");
    CHECK(CheckedSet::classify(written("data/screens/compiled/FORMAT")).kind == CheckedSet::Effect::Kind::clear_root);
    CHECK(CheckedSet::classify(written("data/screens/compiled/FORMAT.old")).kind == CheckedSet::Effect::Kind::none);
}
void format_cache_drops_inflight_and_failed_checks() {
    CheckedSet checks;
    unsigned reads = 0;
    auto read = [&] { ++reads; return true; };
    CHECK(!checks.verify_format(SD, 1, "expected", [&] {
        checks.invalidate(written("data/screens/compiled/FORMAT"));
        return true;
    }));
    CHECK(!checks.verify_format(SD, 1, "expected", [] { return false; }));
    CHECK(checks.verify_format(SD, 1, "expected", read));
    CHECK(checks.verify_format(SD, 1, "expected", read));
    CHECK(reads == 1);
    checks.invalidate(written("data/screens/compiled/FORMAT", FLASH));
    CHECK(checks.verify_format(SD, 1, "expected", read) && reads == 1);
    CHECK(checks.verify_format(SD, 2, "expected", read) && reads == 2);
    CHECK(checks.verify_format(SD, 2, "different", read) && reads == 3);
}
void mark_then_contains() {
    CheckedSet set;
    CHECK(!set.contains(SD, 1, k("cnc/home.yaml")));
    CHECK(set.mark(SD, 1, k("cnc/home.yaml"), {}));
    CHECK(set.contains(SD, 1, k("cnc/home.yaml")));
    CHECK(!set.contains(SD, 1, k("cnc/other.yaml")));
    CHECK(!set.contains(FLASH, 1, k("cnc/home.yaml", FLASH)));
    CHECK(set.size() == 1);
    // The key ignores the YAML extension (a pack event cannot tell .yaml from .yml) and differs per root.
    CHECK(k("cnc/home.yaml") == k("cnc/home.yml"));
    CHECK(k("cnc/home.yaml") == k("cnc/home"));
    CHECK(k("cnc/home.yaml") != k("cnc/home.yaml", FLASH));
    CHECK(k("cnc/home.yaml") != k("cnc/home2.yaml"));
}
void different_generation_is_not_contained() {
    CheckedSet set;
    CHECK(set.mark(SD, 3, k("a/x.yaml"), {}));
    CHECK(set.mark(SD, 3, k("a/y.yaml"), {}));
    CHECK(!set.contains(SD, 4, k("a/x.yaml")));
    CHECK(set.size() == 0);                     // the root was cleared, not only the query refused
    CHECK(!set.contains(SD, 3, k("a/y.yaml")));  // and the old generation does not come back
}
void written_event_erases_only_that_key() {
    CheckedSet set;
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.mark(SD, 1, k("cnc/b.yaml"), {});
    set.invalidate(written("data/screens/src/cnc/a.yaml"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    CHECK(set.contains(SD, 1, k("cnc/b.yaml")));
    // A .yml spelling and a removal erase the same way; unrelated files change nothing.
    set.invalidate(event(ChangeKind::removed, "data/screens/src/cnc/b.yml"));
    CHECK(!set.contains(SD, 1, k("cnc/b.yaml")));
    set.mark(SD, 1, k("cnc/c.yaml"), {});
    set.invalidate(written("config.yaml"));
    set.invalidate(written("data/fonts/montserrat-14.bin"));
    set.invalidate(written("data/screens/src/cnc/icon.png"));
    CHECK(set.contains(SD, 1, k("cnc/c.yaml")));
    // A renamed YAML file erases both names only.
    set.mark(SD, 1, k("cnc/d.yaml"), {});
    set.invalidate(event(ChangeKind::renamed_from, "data/screens/src/cnc/c.yaml"));
    set.invalidate(event(ChangeKind::renamed_to, "data/screens/src/cnc/e.yaml"));
    CHECK(!set.contains(SD, 1, k("cnc/c.yaml")));
    CHECK(set.contains(SD, 1, k("cnc/d.yaml")));
}
void dependency_change_clears_root() {
    CheckedSet set;
    set.mark(SD, 1, k("cnc/a.yaml"), {k("shared/x.yaml")});
    set.mark(SD, 1, k("cnc/b.yaml"), {});
    set.mark(FLASH, 1, k("cnc/a.yaml", FLASH), {k("shared/x.yaml", FLASH)});
    set.invalidate(written("data/screens/src/shared/x.yaml"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    CHECK(!set.contains(SD, 1, k("cnc/b.yaml")));  // whole root
    CHECK(set.contains(FLASH, 1, k("cnc/a.yaml", FLASH)));
    // package.yaml and a theme are dependencies like any other.
    set.mark(SD, 1, k("cnc/a.yaml"), {k("cnc/package.yaml"), k("cnc/theme.yaml")});
    set.invalidate(written("data/screens/src/cnc/package.yaml"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    // The compiler's own pack of a dependency (a compile or restamp) does not change the dependency's source; a pack
    // copied in by anyone else does.
    set.mark(SD, 1, k("cnc/a.yaml"), {k("cnc/frame.yaml")});
    set.mark(SD, 1, k("cnc/frame.yaml"), {});
    auto own = written("data/screens/compiled/round-360/cnc/frame.scpk");
    own.origin = ChangeOrigin::compiler;
    set.invalidate(own);
    CHECK(set.contains(SD, 1, k("cnc/a.yaml")));
    CHECK(!set.contains(SD, 1, k("cnc/frame.yaml")));
    set.invalidate(written("data/screens/compiled/round-360/cnc/frame.scpk"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    // A non-YAML asset recorded as a dependency also clears.
    set.mark(SD, 1, k("cnc/a.yaml"), {k("cnc/logo.png")});
    set.invalidate(written("data/screens/src/cnc/logo.png"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
}
void pack_path_event_erases_source_key() {
    CheckedSet set;
    set.mark(SD, 1, k("cnc/home.yaml"), {});
    set.mark(SD, 1, k("cnc/other.yaml"), {});
    set.invalidate(event(ChangeKind::removed, "data/screens/compiled/round-360/cnc/home.scpk", SD, ChangeOrigin::sweeper));
    CHECK(!set.contains(SD, 1, k("cnc/home.yaml")));
    CHECK(set.contains(SD, 1, k("cnc/other.yaml")));
    // Rewriting compiled/FORMAT changes the freshness of every pack in the root.
    set.invalidate(written("data/screens/compiled/FORMAT"));
    CHECK(!set.contains(SD, 1, k("cnc/other.yaml")));
}
void directory_removed_clears_root() {
    CheckedSet set;
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.invalidate(event(ChangeKind::directory_created, "data/screens/src/new"));
    CHECK(set.contains(SD, 1, k("cnc/a.yaml")));
    set.invalidate(event(ChangeKind::directory_removed, "data/fonts"));  // outside the screens tree
    CHECK(set.contains(SD, 1, k("cnc/a.yaml")));
    // Sweeping a trash folder (a hidden name) leaves verified screens alone.
    set.invalidate(event(ChangeKind::directory_removed, "data/screens/src/.trash-cnc-1"));
    CHECK(set.contains(SD, 1, k("cnc/a.yaml")));
    set.invalidate(event(ChangeKind::directory_removed, "data/screens/src/cnc"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.invalidate(event(ChangeKind::directory_removed, "data/screens/compiled/round-360/cnc"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    // A renamed interface folder (renamed_* without a YAML name) and a renamed ancestor clear too.
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.invalidate(event(ChangeKind::renamed_from, "data/screens/src/cnc"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.invalidate(event(ChangeKind::renamed_to, "data"));
    CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
}
void volume_reset_clears_root_only() {
    CheckedSet set;
    set.mark(SD, 1, k("cnc/a.yaml"), {});
    set.mark(FLASH, 1, k("cnc/a.yaml", FLASH), {});
    set.invalidate(event(ChangeKind::volume_reset, "", SD, ChangeOrigin::unknown, 2));
    CHECK(!set.contains(SD, 2, k("cnc/a.yaml")));
    CHECK(set.contains(FLASH, 1, k("cnc/a.yaml", FLASH)));
    CHECK(set.mark(SD, 2, k("cnc/a.yaml"), {}));
    CHECK(set.contains(SD, 2, k("cnc/a.yaml")));
    set.clear(FLASH);
    CHECK(!set.contains(FLASH, 1, k("cnc/a.yaml", FLASH)));
    CHECK(set.contains(SD, 2, k("cnc/a.yaml")));
}
void capacity_overflow_clears_root() {
    CheckedSet set;
    set.mark(FLASH, 1, k("keep.yaml", FLASH), {});
    for (uint64_t i = 0; i < CheckedSet::kMaxChecked; ++i) CHECK(set.mark(SD, 1, 1000 + i, {}));
    CHECK(set.size() == CheckedSet::kMaxChecked + 1);
    CHECK(set.mark(SD, 1, 999999, {}));
    CHECK(set.size() == 2);  // the overflowing sd root holds only the newest key; flash untouched
    CHECK(set.contains(SD, 1, 999999));
    CHECK(!set.contains(SD, 1, 1000));
    CHECK(set.contains(FLASH, 1, k("keep.yaml", FLASH)));
    // Re-marking a key already present never clears.
    CHECK(set.mark(SD, 1, 999999, {}));
    CHECK(set.size() == 2);
}
void memory_is_8_bytes_per_entry() {
    static_assert(sizeof(uint64_t) == 8, "one key is 8 bytes");
    CheckedSet set;
    for (uint64_t i = 0; i < CheckedSet::kMaxChecked; ++i) set.mark(SD, 1, i * 7919, {});
    CHECK(set.capacity(SD) * sizeof(uint64_t) <= CheckedSet::kMaxChecked * 8);
    CHECK(set.capacity(SD) >= CheckedSet::kMaxChecked);
    CHECK(set.capacity(FLASH) == 0);
}
void builtin_root_never_marked() {
    CheckedSet set;
    CHECK(!set.mark(ContentRoot::builtin, 0, k("demo/home.yaml", ContentRoot::builtin), {}));
    CHECK(!set.contains(ContentRoot::builtin, 0, k("demo/home.yaml", ContentRoot::builtin)));
}
void ticket_refuses_mark_after_concurrent_change() {
    CheckedSet set;
    {
        // A dependency written between the check's stats and its mark spoils the mark.
        auto ticket = set.open_ticket(SD);
        set.invalidate(written("data/screens/src/shared/x.yaml"));
        CHECK(!set.mark(SD, 1, k("cnc/a.yaml"), {k("shared/x.yaml")}, &ticket));
        CHECK(!set.contains(SD, 1, k("cnc/a.yaml")));
    }
    {
        // The source itself written.
        auto ticket = set.open_ticket(SD);
        set.invalidate(written("data/screens/src/cnc/a.yaml"));
        CHECK(!set.mark(SD, 1, k("cnc/a.yaml"), {}, &ticket));
    }
    {
        // Unrelated changes and the compiler's own pack write do not spoil it.
        auto ticket = set.open_ticket(SD);
        set.invalidate(written("data/screens/src/cnc/b.yaml"));
        set.invalidate(event(ChangeKind::written, "data/screens/compiled/round-360/cnc/a.scpk", SD, ChangeOrigin::compiler));
        set.invalidate(written("data/screens/src/cnc/a.yaml", FLASH));
        CHECK(set.mark(SD, 1, k("cnc/a.yaml"), {k("shared/x.yaml")}, &ticket));
        CHECK(set.contains(SD, 1, k("cnc/a.yaml")));
    }
    {
        // Somebody else removing the pack (sweeper, MTP) does spoil it.
        auto ticket = set.open_ticket(SD);
        set.invalidate(event(ChangeKind::removed, "data/screens/compiled/round-360/cnc/z.scpk", SD, ChangeOrigin::sweeper));
        CHECK(!set.mark(SD, 1, k("cnc/z.yaml"), {}, &ticket));
    }
    {
        // A whole-root event or a clear spoils every open ticket of that root.
        auto ticket = set.open_ticket(SD);
        set.clear(SD);
        CHECK(!set.mark(SD, 1, k("cnc/q.yaml"), {}, &ticket));
    }
    CHECK(set.open_tickets() == 0);
    // A moved ticket stays one ticket.
    auto first = set.open_ticket(SD);
    auto second = std::move(first);
    CHECK(set.open_tickets() == 1);
    CHECK(set.mark(SD, 1, k("cnc/r.yaml"), {}, &second));
}
void affected_by_matches_invalidate_rules() {
    const auto home = k("cnc/home.yaml");
    const std::vector<uint64_t> deps{k("cnc/theme.yaml")};
    CHECK(CheckedSet::affected_by(written("data/screens/src/cnc/home.yaml"), home, deps));
    CHECK(CheckedSet::affected_by(written("data/screens/src/cnc/theme.yaml"), home, deps));
    CHECK(CheckedSet::affected_by(event(ChangeKind::removed, "data/screens/compiled/round-360/cnc/home.scpk"), home, deps));
    CHECK(CheckedSet::affected_by(event(ChangeKind::volume_reset, ""), home, deps));
    CHECK(!CheckedSet::affected_by(written("data/screens/src/cnc/other.yaml"), home, deps));
    CHECK(!CheckedSet::affected_by(written("config.yaml"), home, deps));
}
}  // namespace

int main() {
    pack_paths_and_format_events();
    format_cache_drops_inflight_and_failed_checks();
    mark_then_contains();
    different_generation_is_not_contained();
    written_event_erases_only_that_key();
    dependency_change_clears_root();
    pack_path_event_erases_source_key();
    directory_removed_clears_root();
    volume_reset_clears_root_only();
    capacity_overflow_clears_root();
    memory_is_8_bytes_per_entry();
    builtin_root_never_marked();
    ticket_refuses_mark_after_concurrent_change();
    affected_by_matches_invalidate_rules();
    if (failures) {
        std::cerr << failures << " checked-set check(s) failed\n";
        return 1;
    }
    std::cout << "{\"type\":\"result\",\"suite\":\"checked-set\",\"status\":\"passed\"}\n";
    return 0;
}
