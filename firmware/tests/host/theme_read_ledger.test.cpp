// The ledger decides which content reads the scheduler decodes as a theme.
// Only reads that the core itself requested while loading a screen can be
// themes; every other read must skip the theme decoder entirely.
#include "sc_platform/theme_read_ledger.hpp"
#include <iostream>
#include <vector>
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

RequestKey key_of(U32 request) { return RequestKey{7, request}; }

void a_read_that_was_never_expected_is_not_a_theme() {
    ThemeReadLedger ledger;
    CHECK(!ledger.consume(key_of(1)));
}

void an_expected_read_is_a_theme_exactly_once() {
    ThemeReadLedger ledger;
    ledger.expect(key_of(2));
    CHECK(ledger.contains(key_of(2)));
    CHECK(ledger.consume(key_of(2)));
    CHECK(!ledger.contains(key_of(2)));
    CHECK(!ledger.consume(key_of(2)));
}

void expecting_one_key_leaves_other_keys_untouched() {
    ThemeReadLedger ledger;
    ledger.expect(key_of(3));
    CHECK(!ledger.consume(key_of(4)));
    CHECK(ledger.consume(key_of(3)));
}

void expecting_the_same_key_twice_does_not_grow_the_ledger() {
    ThemeReadLedger ledger;
    ledger.expect(key_of(5));
    ledger.expect(key_of(5));
    CHECK(ledger.size() == 1);
}

void the_ledger_forgets_the_oldest_expectation_when_full() {
    ThemeReadLedger ledger;
    for (U32 request = 1; request <= ThemeReadLedger::capacity + 1; ++request)
        ledger.expect(key_of(request));
    CHECK(ledger.size() == ThemeReadLedger::capacity);
    CHECK(!ledger.consume(key_of(1)));
    CHECK(ledger.consume(key_of(2)));
    CHECK(ledger.consume(key_of(ThemeReadLedger::capacity + 1)));
}

void only_read_effects_of_a_loading_dispatch_are_recorded() {
    std::vector<CoreEffect> effects;
    effects.emplace_back(ReadContent{key_of(10), "themes/dark.yaml", 4096, "pkg"});
    effects.emplace_back(Render{});
    effects.emplace_back(ReadContent{key_of(11), "themes/base.yaml", 4096, "pkg"});
    ThemeReadLedger ledger;
    ledger.expect_all_reads(effects);
    CHECK(ledger.size() == 2);
    CHECK(ledger.consume(key_of(10)));
    CHECK(ledger.consume(key_of(11)));
}

} // namespace

int main() {
    a_read_that_was_never_expected_is_not_a_theme();
    an_expected_read_is_a_theme_exactly_once();
    expecting_one_key_leaves_other_keys_untouched();
    expecting_the_same_key_twice_does_not_grow_the_ledger();
    the_ledger_forgets_the_oldest_expectation_when_full();
    only_read_effects_of_a_loading_dispatch_are_recorded();
    std::cout << "theme read ledger: " << checks << " checks passed\n";
    return 0;
}
