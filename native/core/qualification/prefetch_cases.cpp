// Qualification of the idle-time preparation surface of the core:
//   * navigation_graph.hpp  - which screens a screen can reach
//   * definition_cache.hpp  - decode-once memo of screens
//   * ScreenPreparation     - how the firmware primes the memo before the user navigates
//
// These behaviours are native-only. The TypeScript core has no decode cache (it
// is a host-side reference where a decode is not on the interaction path), so
// there is no parity trace; the observable behaviour of both cores is the same,
// which the "cache does not change behaviour" case pins down.
#include "compiled_document.hpp"
#include "definition_cache.hpp"
#include "internal.hpp"
#include "navigation_graph.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>

using namespace smoothie_control;
using namespace smoothie_control::detail;

namespace {

void check(bool condition, const std::string &message) {
    if (!condition)
        throw std::runtime_error(message);
}

Bytes encode(const std::string &text) { return {text.begin(), text.end()}; }

template <class T> T require(Result<T> value) {
    if (!value.ok)
        throw std::runtime_error(value.error.code + ": " + value.error.message);
    return std::move(value.value);
}

template <class E, class V> const E *find_effect(const V &effects) {
    for (const auto &effect : effects)
        if (auto found = std::get_if<E>(&effect))
            return found;
    return nullptr;
}

std::string file_text(const std::string &path) {
    std::ifstream input(path);
    check(bool(input), "Missing fixture " + path);
    return {std::istreambuf_iterator<char>(input), {}};
}

struct FixedWidthPort final : MeasurementPort {
    Result<TextMetrics> measure_text(const TextMeasureRequest &request) override {
        return Result<TextMetrics>::success({double(request.text.size() * 8), 16, 12});
    }
    Result<AssetMetrics> measure_asset(const AssetReference &) override { return Result<AssetMetrics>::success({32, 32}); }
};

// ---------------------------------------------------------------- screens

/** One button that navigates to `target` when activated. */
std::string screen_with_button_to(const std::string &id, const std::string &target) {
    return R"({"schema_version":"0.1","id":")" + id + R"(","root":{"id":"root","kind":"container","children":[)" +
           R"({"id":"go","kind":"button","text":"Go","events":{"activate":[{"kind":"navigate","target":")" + target +
           R"("}]}}]}})";
}

/** A screen exercising every action source the walker must cover. */
const std::string kRichScreen =
    R"({"schema_version":"0.1","id":"rich",)"
    R"("on_enter":[{"kind":"navigate","target":"entered.yaml","mode":"replace"}],)"
    R"("on_leave":[{"kind":"set_state","scope":"screen","key":"left","value":true}],)"
    R"("root":{"id":"root","kind":"container","children":[)"
    R"({"id":"a","kind":"button","text":"A","events":{"activate":[{"kind":"navigate","target":"a.yaml"}]}},)"
    R"({"id":"dup","kind":"button","text":"Dup","events":{"activate":[{"kind":"navigate","target":"a.yaml"}]}},)"
    R"({"id":"timer","kind":"button","text":"T","events":{"activate":[)"
    R"({"kind":"start_timer","key":"later","delay_ms":100,"then":[{"kind":"navigate","target":"timed.yaml"}]}]}},)"
    R"({"id":"back","kind":"button","text":"Back","events":{"activate":[{"kind":"back"}]}}]}})";

// ---------------------------------------------------------------- navigation graph

void reachable_targets_cover_every_action_source() {
    auto rich = require(decode_screen(encode(kRichScreen), Limits{}, "rich.yaml", nullptr));
    auto targets = reachable_targets(rich);
    // Order is part of the contract: lifecycle actions are walked after the tree.
    std::vector<ContentPath> expected{"a.yaml", "timed.yaml", "entered.yaml"};
    check(targets == expected, "Reachable targets differ from expected order/content");
}

void reachable_targets_of_a_leaf_screen_is_empty() {
    auto leaf = require(decode_screen(encode(R"({"schema_version":"0.1","id":"leaf","root":{"id":"root","kind":"container"}})"),
                                      Limits{}, "leaf.yaml", nullptr));
    check(reachable_targets(leaf).empty(), "Leaf screen reported targets");
}

void walker_visits_nested_actions_after_their_parent() {
    auto rich = require(decode_screen(encode(kRichScreen), Limits{}, "rich.yaml", nullptr));
    std::vector<Action::Kind> kinds;
    ScreenVisitor visitor;
    visitor.on_action = [&](const Action &action) { kinds.push_back(action.kind); };
    walk_screen(rich, visitor);
    auto timer = std::find(kinds.begin(), kinds.end(), Action::Kind::start_timer);
    check(timer != kinds.end() && std::next(timer) != kinds.end() && *std::next(timer) == Action::Kind::navigate,
          "Timer then-action not visited right after its parent");
}

} // namespace

// ---------------------------------------------------------------- definition cache

namespace {

DefinitionKey key_for(const std::string &revision, const std::string &path, const std::string &digest) {
    return DefinitionKey{revision, path, digest};
}

std::shared_ptr<const ScreenDefinition> decoded_leaf(const std::string &id) {
    auto text = R"({"schema_version":"0.1","id":")" + id + R"(","root":{"id":"root","kind":"container"}})";
    return std::make_shared<const ScreenDefinition>(require(decode_screen(encode(text), Limits{}, id + ".yaml", nullptr)));
}

void cache_reuses_equal_bytes_and_decodes_changed_bytes_again() {
    DefinitionCache cache;
    Bytes first = encode(screen_with_button_to("one", "two.yaml"));
    bool reused = true;
    auto decoded = require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(!reused, "First decode reported reuse");
    auto again = require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(reused && again == decoded, "Equal bytes were decoded again");
    Bytes changed = encode(screen_with_button_to("one", "three.yaml"));
    auto other = require(load_screen(&cache, "r1", "one.yaml", changed, Limits{}, nullptr, &reused));
    check(!reused && other != decoded, "Changed bytes returned a stale definition");
    check(reachable_targets(*other) == std::vector<ContentPath>{"three.yaml"}, "Changed bytes kept the old target");
    auto stats = cache.stats();
    check(stats.hits == 1 && stats.misses == 2 && stats.inserts == 2 && stats.entries == 2, "Unexpected cache counters");
}

void cache_without_a_cache_always_decodes() {
    Bytes bytes = encode(screen_with_button_to("one", "two.yaml"));
    bool reused = true;
    auto first = require(load_screen(nullptr, "r1", "one.yaml", bytes, Limits{}, nullptr, &reused));
    auto second = require(load_screen(nullptr, "r1", "one.yaml", bytes, Limits{}, nullptr, &reused));
    check(!reused && first != second, "Null cache shared definitions");
}

void cache_evicts_least_recently_used_by_entry_count() {
    DefinitionCache cache(DefinitionCacheLimits{2, 1 << 20});
    cache.insert(key_for("r", "a.yaml", "1"), decoded_leaf("a"), 10);
    cache.insert(key_for("r", "b.yaml", "2"), decoded_leaf("b"), 10);
    check(cache.find(key_for("r", "a.yaml", "1")) != nullptr, "a.yaml missing before eviction");
    cache.insert(key_for("r", "c.yaml", "3"), decoded_leaf("c"), 10);
    check(cache.contains(key_for("r", "a.yaml", "1")), "Recently used entry was evicted");
    check(!cache.contains(key_for("r", "b.yaml", "2")), "Least recently used entry survived");
    check(cache.stats().evictions == 1 && cache.stats().entries == 2, "Eviction counters wrong");
}

void cache_honours_the_source_byte_budget() {
    DefinitionCache cache(DefinitionCacheLimits{8, 100});
    cache.insert(key_for("r", "big.yaml", "x"), decoded_leaf("big"), 101);
    check(cache.stats().entries == 0, "Oversized document was stored");
    cache.insert(key_for("r", "a.yaml", "1"), decoded_leaf("a"), 60);
    cache.insert(key_for("r", "b.yaml", "2"), decoded_leaf("b"), 60);
    check(cache.stats().entries == 1 && cache.stats().source_bytes == 60, "Byte budget not enforced");
    check(cache.contains(key_for("r", "b.yaml", "2")), "Newest entry lost to the budget");
}

void disabled_cache_stores_nothing() {
    DefinitionCache cache(DefinitionCacheLimits{0, 0});
    cache.insert(key_for("r", "a.yaml", "1"), decoded_leaf("a"), 10);
    check(cache.stats().entries == 0 && cache.stats().inserts == 0, "Disabled cache stored an entry");
}

void retaining_a_revision_drops_the_others() {
    DefinitionCache cache;
    cache.insert(key_for("old", "a.yaml", "1"), decoded_leaf("a"), 10);
    cache.insert(key_for("new", "a.yaml", "1"), decoded_leaf("a"), 10);
    cache.retain_revision("new");
    check(!cache.contains(key_for("old", "a.yaml", "1")) && cache.contains(key_for("new", "a.yaml", "1")),
          "retain_revision kept the wrong entries");
    check(cache.peek("old", "a.yaml") == nullptr && cache.peek("new", "a.yaml") != nullptr, "peek ignores revision");
}

// ---------------------------------------------------------------- compiled tier

bool same_location(const SourceLocation &a, const SourceLocation &b) {
    return a.path == b.path && a.byte_offset == b.byte_offset && a.source_line == b.source_line && a.source_column == b.source_column &&
           a.end_byte_offset == b.end_byte_offset && a.end_line == b.end_line && a.end_column == b.end_column;
}

bool same_locations(const std::map<std::string, SourceLocation> &a, const std::map<std::string, SourceLocation> &b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto &left, const auto &right) {
               return left.first == right.first && same_location(left.second, right.second);
           });
}

YamlDocument parsed_document(const std::string &text, const ContentPath &path = "doc.yaml") {
    return require(read_yaml_document(encode(text), Limits{}, path));
}

/** A multi-line document, so line and column differ per entry, with every scalar kind and a nested array. */
const std::string kCompiledSample =
    "schema_version: \"0.1\"\n"
    "id: sample\n"
    "flag: true\n"
    "off: false\n"
    "nothing: null\n"
    "ratio: -0.1\n"
    "big: 12345678901\n"
    "text: \"say \\\"hi\\\" twice\"\n"
    "list:\n"
    "  - 1\n"
    "  - {a: [x, y], b: {}}\n"
    "empty_list: []\n"
    "root:\n"
    "  id: root\n"
    "  kind: container\n";

void compiled_document_round_trips_value_and_locations() {
    YamlDocument original = parsed_document(kCompiledSample);
    check(original.locations.size() > 8, "Sample document produced too few locations");
    auto compiled = compile_document(original.value, original.locations);
    check(compiled.has_value(), "A parsed document was not compiled");
    auto restored = decompile_document(*compiled, Limits{});
    check(restored.has_value(), "A compiled document did not decompile");
    check(restored->value == original.value, "Value tree changed in the round trip");
    check(same_locations(restored->locations, original.locations), "Source locations changed in the round trip");
}

void compiled_document_keeps_exact_numbers() {
    const double values[] = {0.0, -0.0, 0.1, 1.0 / 3.0, 1e300, -1e-300, 4503599627370497.0};
    JsonValue::Array numbers;
    for (double value : values)
        numbers.emplace_back(value);
    JsonValue::Object root{{"numbers", JsonValue(numbers)}};
    auto compiled = compile_document(JsonValue(root), {});
    check(compiled.has_value(), "Document without locations was not compiled");
    auto restored = decompile_document(*compiled, Limits{});
    check(restored.has_value() && restored->locations.empty(), "Document without locations did not round trip");
    const auto &back = std::get<JsonValue::Array>(std::get<JsonValue::Object>(restored->value.data).at("numbers").data);
    for (std::size_t index = 0; index < back.size(); ++index) {
        double got = std::get<double>(back[index].data);
        check(std::memcmp(&got, &values[index], sizeof got) == 0, "A number lost bits in the round trip");
    }
}

void compiled_document_refuses_locations_of_several_files() {
    YamlDocument original = parsed_document(kCompiledSample);
    original.locations.begin()->second.path = "other.yaml";
    check(!compile_document(original.value, original.locations).has_value(), "Locations of two files were compiled");
}

void damaged_compiled_documents_are_rejected() {
    YamlDocument original = parsed_document(kCompiledSample);
    Bytes compiled = *compile_document(original.value, original.locations);
    for (std::size_t length = 0; length < compiled.size(); ++length)
        check(!decompile_document(Bytes(compiled.begin(), compiled.begin() + std::ptrdiff_t(length)), Limits{}).has_value(),
              "A truncated document decompiled at length " + std::to_string(length));
    Bytes trailing = compiled;
    trailing.push_back(0);
    check(!decompile_document(trailing, Limits{}).has_value(), "Trailing bytes were accepted");
    Bytes wrong_version = compiled;
    wrong_version[3] ^= 0xff;
    check(!decompile_document(wrong_version, Limits{}).has_value(), "A foreign version was accepted");
    Bytes wrong_magic = compiled;
    wrong_magic[0] ^= 0xff;
    check(!decompile_document(wrong_magic, Limits{}).has_value(), "A foreign header was accepted");
    // Single-byte damage must never read out of bounds or crash; whether a given flip still decodes is irrelevant.
    for (std::size_t index = 0; index < compiled.size(); ++index)
        for (std::uint8_t flip : {std::uint8_t(0x01), std::uint8_t(0x80), std::uint8_t(0xff)}) {
            Bytes damaged = compiled;
            damaged[index] ^= flip;
            (void)decompile_document(damaged, Limits{});
        }
}

void persistent_document_envelope_rejects_damage_and_stale_identity() {
    const auto document = parsed_document(kCompiledSample);
    const Bytes compiled = *compile_document(document.value, document.locations);
    const std::string identity(64, 'a'), engine(64, 'b');
    const auto envelope = seal_persistent_document(compiled, identity, engine, compiled.size());
    check(envelope.has_value(), "A valid bounded compiled document could not be sealed");
    const auto restored = open_persistent_document(*envelope, identity, engine, compiled.size());
    check(restored.has_value() && *restored == compiled, "A valid persistent document did not round-trip");
    check(!open_persistent_document(*envelope, std::string(64, 'c'), engine, compiled.size()), "Changed source identity was accepted");
    check(!open_persistent_document(*envelope, identity, std::string(64, 'c'), compiled.size()), "Changed engine identity was accepted");
    check(!open_persistent_document(*envelope, identity, engine, compiled.size() - 1), "Oversized document was accepted");
    check(!seal_persistent_document(compiled, identity, engine, compiled.size() - 1), "Oversized document was sealed");
    check(!seal_persistent_document(compiled, "bad", engine, compiled.size()), "Malformed identity was accepted");
    for (std::size_t length = 0; length < envelope->size(); ++length)
        check(!open_persistent_document(Bytes(envelope->begin(), envelope->begin() + std::ptrdiff_t(length)), identity, engine, compiled.size()),
              "A truncated persistent document was accepted");
    for (std::size_t index = 0; index < envelope->size(); ++index) {
        Bytes damaged = *envelope;
        damaged[index] ^= 0x01;
        check(!open_persistent_document(damaged, identity, engine, compiled.size()), "A damaged persistent document was accepted");
    }
    Bytes trailing = *envelope;
    trailing.push_back(0);
    check(!open_persistent_document(trailing, identity, engine, compiled.size()), "Trailing data was accepted");
}

void persistent_cache_roundtrip_requires_exact_key_and_engine() {
    const auto bytes = encode(screen_with_button_to("home", "next.yaml"));
    const DefinitionKey key{"revision", "home.yaml", sha256(bytes)};
    const std::string engine(64, 'a');
    DefinitionCache source;
    check(load_screen(&source, key.interface_id, key.path, bytes, Limits{}, nullptr).ok, "Source screen did not decode");
    const auto envelope = source.export_persistent(key, engine);
    check(envelope.has_value(), "Compiled screen was not exported");
    DefinitionCache restored;
    check(!restored.import_persistent({"other", key.path, key.sha256}, engine, *envelope), "Changed revision accepted");
    check(!restored.import_persistent({key.interface_id, "other.yaml", key.sha256}, engine, *envelope), "Changed path accepted");
    check(!restored.import_persistent({key.interface_id, key.path, std::string(64, 'b')}, engine, *envelope), "Changed source accepted");
    check(!restored.import_persistent(key, std::string(64, 'b'), *envelope), "Changed engine accepted");
    check(restored.import_persistent(key, engine, *envelope), "Matching envelope rejected");
    check(restored.import_persistent(key, engine, *envelope), "Repeated matching envelope was not reusable");
    check(!restored.import_persistent(key, std::string(64, 'b'), *envelope), "Changed engine accepted after import");
    check(load_screen(&restored, key.interface_id, key.path, bytes, Limits{}, nullptr).ok, "Restored screen failed validation");
    check(restored.stats().compiled_hits == 1, "Restored screen did not use compiled tier");
    DefinitionCache disabled({0, 0, 0});
    check(!disabled.import_persistent(key, engine, *envelope), "Disabled cache accepted an envelope");
}

void compiled_document_respects_the_depth_limit() {
    std::string nested;
    for (int level = 0; level < 12; ++level)
        nested += "[";
    for (int level = 0; level < 12; ++level)
        nested += "]";
    YamlDocument original = parsed_document("deep: " + nested + "\n");
    Bytes compiled = *compile_document(original.value, original.locations);
    check(decompile_document(compiled, Limits{}).has_value(), "A document within the depth limit did not decompile");
    Limits shallow;
    shallow.max_depth = 4;
    check(!decompile_document(compiled, shallow).has_value(), "A document beyond the depth limit decompiled");
}

void evicted_definition_is_restored_from_its_compiled_form() {
    DefinitionCache cache(DefinitionCacheLimits{1, 1 << 20, 1 << 20});
    Bytes first = encode(screen_with_button_to("one", "two.yaml"));
    Bytes second = encode(screen_with_button_to("two", "one.yaml"));
    bool reused = true;
    auto original = require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(cache.stats().compiled_entries == 1 && cache.stats().compiled_hits == 0, "A decode did not leave its compiled form");
    require(load_screen(&cache, "r1", "two.yaml", second, Limits{}, nullptr, &reused));
    check(!cache.contains(key_for("r1", "one.yaml", sha256(first))), "The one-entry cache kept both definitions");
    auto restored = require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(!reused && restored != original, "A restored definition claimed to be the retained one");
    check(cache.stats().compiled_hits == 1, "The evicted screen was parsed instead of restored");
    auto fresh = require(load_screen(nullptr, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(screen_json(*restored) == screen_json(*fresh), "A restored definition differs from a fresh decode");
    // Decoded definitions keep no source locations (an error is located by re-reading the source); restored ones neither.
    check(restored->source_locations.empty() && fresh->source_locations.empty(), "A decoded definition kept source locations");
}

void compiled_tier_is_not_used_for_changed_bytes() {
    DefinitionCache cache(DefinitionCacheLimits{1, 1 << 20, 1 << 20});
    bool reused = false;
    require(load_screen(&cache, "r1", "one.yaml", encode(screen_with_button_to("one", "two.yaml")), Limits{}, nullptr, &reused));
    auto changed = require(load_screen(&cache, "r1", "one.yaml", encode(screen_with_button_to("one", "three.yaml")), Limits{}, nullptr, &reused));
    check(cache.stats().compiled_hits == 0 && cache.stats().compiled_entries == 2, "Changed bytes shared a compiled form");
    check(reachable_targets(*changed) == std::vector<ContentPath>{"three.yaml"}, "Changed bytes kept the old target");
}

void invalid_screen_fails_alike_with_and_without_a_compiled_form() {
    // Parses as YAML but is not a valid screen, so there is nothing to keep and nothing to restore.
    const Bytes invalid = encode("schema_version: \"0.1\"\nid: broken\nroot:\n  id: root\n  kind: no_such_kind\n");
    DefinitionCache cache;
    auto cached = load_screen(&cache, "r1", "broken.yaml", invalid, Limits{}, nullptr);
    auto plain = load_screen(nullptr, "r1", "broken.yaml", invalid, Limits{}, nullptr);
    check(!cached.ok && !plain.ok, "An invalid screen was accepted");
    check(cached.error.code == plain.error.code && cached.error.source_line == plain.error.source_line &&
              cached.error.source_column == plain.error.source_column && cached.error.message == plain.error.message,
          "Errors differ with and without the cache");
    check(cache.stats().compiled_entries == 0, "An invalid screen left a compiled form");
}

void invalid_compiled_screen_falls_back_to_source() {
    const Bytes source = encode(screen_with_button_to("one", "two.yaml"));
    const auto bad = parsed_document("schema_version: \"0.1\"\nid: bad\nroot:\n  id: root\n  kind: no_such_kind\n", "one.yaml");
    DefinitionCache cache(DefinitionCacheLimits{1, 1 << 20, 1 << 20});
    cache.insert_compiled(key_for("r1", "one.yaml", sha256(source)), *compile_document(bad.value, bad.locations));
    auto actual = require(load_screen(&cache, "r1", "one.yaml", source, Limits{}, nullptr));
    auto expected = require(load_screen(nullptr, "r1", "one.yaml", source, Limits{}, nullptr));
    check(screen_json(*actual) == screen_json(*expected), "Invalid compiled screen did not fall back to the source");
}

void compiled_tier_honours_its_byte_budget() {
    DefinitionCache cache(DefinitionCacheLimits{8, 1 << 20, 100});
    cache.insert_compiled(key_for("r", "big.yaml", "x"), Bytes(101, 1));
    check(cache.stats().compiled_entries == 0, "An oversized compiled form was stored");
    cache.insert_compiled(key_for("r", "a.yaml", "1"), Bytes(60, 1));
    cache.insert_compiled(key_for("r", "b.yaml", "2"), Bytes(40, 2));
    check(cache.find_compiled(key_for("r", "a.yaml", "1")) != nullptr, "Compiled form a.yaml missing");
    cache.insert_compiled(key_for("r", "c.yaml", "3"), Bytes(30, 3));
    check(cache.find_compiled(key_for("r", "b.yaml", "2")) == nullptr, "Least recently used compiled form survived");
    check(cache.find_compiled(key_for("r", "a.yaml", "1")) != nullptr && cache.find_compiled(key_for("r", "c.yaml", "3")) != nullptr,
          "A recently used compiled form was evicted");
    check(cache.stats().compiled_entries == 2 && cache.stats().compiled_bytes == 90, "Compiled byte total wrong");
    cache.drop_compiled(key_for("r", "a.yaml", "1"));
    check(cache.stats().compiled_entries == 1 && cache.stats().compiled_bytes == 30, "drop_compiled left the form behind");
}

void disabled_compiled_tier_stores_nothing() {
    DefinitionCache cache(DefinitionCacheLimits{1, 1 << 20, 0});
    bool reused = false;
    Bytes first = encode(screen_with_button_to("one", "two.yaml"));
    require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    require(load_screen(&cache, "r1", "two.yaml", encode(screen_with_button_to("two", "one.yaml")), Limits{}, nullptr, &reused));
    require(load_screen(&cache, "r1", "one.yaml", first, Limits{}, nullptr, &reused));
    check(cache.stats().compiled_entries == 0 && cache.stats().compiled_hits == 0, "A disabled compiled tier kept a form");
}

void retaining_a_revision_drops_its_compiled_forms() {
    DefinitionCache cache;
    cache.insert_compiled(key_for("old", "a.yaml", "1"), Bytes(10, 1));
    cache.insert_compiled(key_for("new", "a.yaml", "1"), Bytes(20, 2));
    cache.retain_revision("new");
    check(cache.find_compiled(key_for("old", "a.yaml", "1")) == nullptr && cache.find_compiled(key_for("new", "a.yaml", "1")) != nullptr,
          "retain_revision kept the wrong compiled forms");
    check(cache.stats().compiled_entries == 1 && cache.stats().compiled_bytes == 20, "retain_revision left the byte total stale");
}

// ---------------------------------------------------------------- runtime preparation

/** A runtime plus the helpers every case needs. */
class RuntimeHarness {
  public:
    explicit RuntimeHarness(const std::string &root, DefinitionCacheLimits cache_limits = {}, double width = 320, double height = 240) {
        RuntimeConfig config;
        config.measurement_port = &port_;
        config.viewport.width = width;
        config.viewport.height = height;
        config.theme = require(decode_theme(encode(file_text(root + "/themes/light.yaml")), config.limits));
        config.definition_cache = cache_limits;
        runtime = require(create_runtime(config));
    }

    template <class E> std::vector<CoreEffect> send(E event) {
        return require(runtime->dispatch(CoreEvent{++now_, std::move(event)}));
    }

    /** Starts at, or navigates to, `path` and completes the read with `document`. */
    std::vector<CoreEffect> load(const std::string &document, const std::string &path) {
        auto effects = runtime->get_snapshot().stack_depth ? send(CoreNavigate{path, Action::NavigationMode::replace})
                                                            : send(CoreStart{"revision-1", path});
        const ReadContent *read = find_effect<ReadContent>(effects);
        check(read != nullptr, "Navigation produced no content read");
        return send(ContentLoaded{read->key, read->path, encode(document)});
    }

    std::unique_ptr<Runtime> runtime;

  private:
    FixedWidthPort port_;
    std::uint64_t now_ = 0;
};

void persistent_screen_can_be_imported_before_start(const std::string &root) {
    const std::string document = screen_with_button_to("home", "next.yaml");
    const Bytes bytes = encode(document);
    const std::string engine(64, 'c');
    RuntimeHarness source(root);
    source.load(document, "home.yaml");
    auto envelope = source.runtime->export_persistent_screen("revision-1", "home.yaml", bytes, engine);
    check(envelope.has_value(), "Started runtime did not export compiled screen");
    RuntimeHarness restored(root);
    check(!restored.runtime->import_persistent_screen("revision-1", "../home.yaml", bytes, engine, *envelope), "Unsafe path accepted");
    check(!restored.runtime->import_persistent_screen("revision-1", "home.yaml", encode(document + " "), engine, *envelope), "Changed source accepted");
    check(restored.runtime->import_persistent_screen("revision-1", "home.yaml", bytes, engine, *envelope), "Pre-start import failed");
    restored.load(document, "home.yaml");
    check(restored.runtime->definition_cache_stats().compiled_hits == 1, "Initial screen did not use the imported compiled form");
    check(restored.runtime->get_snapshot().screen_id == std::optional<std::string>{"home"}, "Imported screen changed behavior");
}

void screen_loaded_twice_with_equal_bytes_is_decoded_once(const std::string &root) {
    RuntimeHarness harness(root);
    const std::string document = screen_with_button_to("one", "two.yaml");
    harness.load(document, "one.yaml");
    harness.load(R"({"schema_version":"0.1","id":"two","root":{"id":"root","kind":"container"}})", "two.yaml");
    harness.load(document, "one.yaml");
    auto stats = harness.runtime->definition_cache_stats();
    check(stats.hits == 1, "Second load of equal bytes did not hit the cache");
    check(stats.misses == 2 && stats.inserts == 2, "Unexpected miss or insert count");
}

void prepared_screen_is_a_cache_hit_when_the_user_navigates(const std::string &root) {
    RuntimeHarness harness(root);
    harness.load(screen_with_button_to("home", "next.yaml"), "home.yaml");
    check(harness.runtime->reachable_screens() == std::vector<ContentPath>{"next.yaml"}, "Visible screen reachability wrong");
    check(!harness.runtime->is_screen_cached("next.yaml"), "Unprepared screen reported cached");
    const std::string next = screen_with_button_to("next", "home.yaml");
    check(harness.runtime->prepare_screen("next.yaml", encode(next)).ok, "Valid screen could not be prepared");
    check(harness.runtime->is_screen_cached("next.yaml"), "Prepared screen not cached");
    check(harness.runtime->reachable_screens_of_cached("next.yaml") == std::vector<ContentPath>{"home.yaml"},
          "Second-level reachability from the cache wrong");
    auto before = harness.runtime->definition_cache_stats();
    harness.load(next, "next.yaml");
    auto after = harness.runtime->definition_cache_stats();
    check(after.hits == before.hits + 1 && after.misses == before.misses, "Navigation did not reuse the prepared decode");
}

void preparing_invalid_bytes_fails_and_caches_nothing(const std::string &root) {
    RuntimeHarness harness(root);
    harness.load(screen_with_button_to("home", "next.yaml"), "home.yaml");
    auto prepared = harness.runtime->prepare_screen("next.yaml", encode("schema_version: wrong"));
    check(!prepared.ok, "Invalid bytes were prepared");
    check(!harness.runtime->is_screen_cached("next.yaml"), "Invalid bytes were cached");
}

void preparing_before_a_package_is_active_fails(const std::string &root) {
    RuntimeHarness harness(root);
    auto prepared = harness.runtime->prepare_screen("next.yaml", encode(screen_with_button_to("n", "x.yaml")));
    check(!prepared.ok, "Prepared a screen without an active package revision");
}

void cache_does_not_change_observable_behaviour(const std::string &root) {
    const std::string home = screen_with_button_to("home", "next.yaml");
    const std::string next = R"({"schema_version":"0.1","id":"next","root":{"id":"root","kind":"container"}})";
    auto rendered_ids = [&](DefinitionCacheLimits limits, bool prepare) {
        RuntimeHarness harness(root, limits);
        harness.load(home, "home.yaml");
        if (prepare)
            harness.runtime->prepare_screen("next.yaml", encode(next));
        auto effects = harness.load(next, "next.yaml");
        const Render *render = find_effect<Render>(effects);
        check(render != nullptr, "No render after navigation");
        std::vector<std::string> ids;
        for (const auto &node : render->frame.nodes)
            ids.push_back(node.id);
        return std::make_pair(ids, harness.runtime->get_snapshot().screen_id);
    };
    auto cached = rendered_ids(DefinitionCacheLimits{}, true);
    auto uncached = rendered_ids(DefinitionCacheLimits{0, 0}, false);
    check(cached == uncached, "Decode cache changed the rendered result");
}

void narrow_demo_home_buttons_remain_readable(const std::string &root) {
    RuntimeHarness harness(root, {}, 172, 640);
    auto effects = harness.load(file_text(root + "/demos/3d-printer/home.yaml"), "home.yaml");
    const auto *render = find_effect<Render>(effects);
    check(render != nullptr, "Narrow demo home did not render");
    for (const auto *label : {"Print", "Prepare", "Tune", "Settings"}) {
        const auto node = std::find_if(render->frame.nodes.begin(), render->frame.nodes.end(), [&](const RenderNode &item) {
            return item.kind == PrimitiveKind::button && item.text && *item.text == label;
        });
        check(node != render->frame.nodes.end(), std::string("Missing home action ") + label);
        check(node->bounds.width >= 120, std::string("Home action too narrow for icon and label: ") + label);
        check(node->clip.width >= node->bounds.width && node->clip.height >= node->bounds.height,
              std::string("Home action clipped: ") + label);
    }
}

} // namespace

int run_prefetch_cases(const std::string &root) {
    std::size_t passed = 0, failed = 0;
    auto test = [&](const char *name, const std::function<void()> &body) {
        try {
            body();
            ++passed;
        } catch (const std::exception &error) {
            ++failed;
            std::cerr << "FAIL native prefetch " << name << ": " << error.what() << "\n";
        }
    };
    test("reachable targets cover every action source", reachable_targets_cover_every_action_source);
    test("narrow demo home buttons remain readable", [&] { narrow_demo_home_buttons_remain_readable(root); });
    test("leaf screen has no reachable targets", reachable_targets_of_a_leaf_screen_is_empty);
    test("walker visits nested actions after their parent", walker_visits_nested_actions_after_their_parent);
    test("cache reuses equal bytes and re-decodes changed bytes", cache_reuses_equal_bytes_and_decodes_changed_bytes_again);
    test("null cache always decodes", cache_without_a_cache_always_decodes);
    test("cache evicts least recently used", cache_evicts_least_recently_used_by_entry_count);
    test("cache honours source byte budget", cache_honours_the_source_byte_budget);
    test("disabled cache stores nothing", disabled_cache_stores_nothing);
    test("retain_revision drops other revisions", retaining_a_revision_drops_the_others);
    test("compiled document round-trips value and locations", compiled_document_round_trips_value_and_locations);
    test("compiled document keeps exact numbers", compiled_document_keeps_exact_numbers);
    test("compiled document refuses locations of several files", compiled_document_refuses_locations_of_several_files);
    test("damaged compiled documents are rejected", damaged_compiled_documents_are_rejected);
    test("persistent document envelope rejects damage and stale identity", persistent_document_envelope_rejects_damage_and_stale_identity);
    test("persistent cache requires exact key and engine", persistent_cache_roundtrip_requires_exact_key_and_engine);
    test("compiled document respects the depth limit", compiled_document_respects_the_depth_limit);
    test("evicted definition restores from its compiled form", evicted_definition_is_restored_from_its_compiled_form);
    test("compiled tier ignores changed bytes", compiled_tier_is_not_used_for_changed_bytes);
    test("invalid screen fails alike with a compiled tier", invalid_screen_fails_alike_with_and_without_a_compiled_form);
    test("invalid compiled screen falls back to source", invalid_compiled_screen_falls_back_to_source);
    test("compiled tier honours its byte budget", compiled_tier_honours_its_byte_budget);
    test("disabled compiled tier stores nothing", disabled_compiled_tier_stores_nothing);
    test("retain_revision drops compiled forms", retaining_a_revision_drops_its_compiled_forms);
    test("persistent screen import before start", [&] { persistent_screen_can_be_imported_before_start(root); });
    test("equal bytes decode once across loads", [&] { screen_loaded_twice_with_equal_bytes_is_decoded_once(root); });
    test("prepared screen hits on navigation", [&] { prepared_screen_is_a_cache_hit_when_the_user_navigates(root); });
    test("invalid bytes are not prepared", [&] { preparing_invalid_bytes_fails_and_caches_nothing(root); });
    test("prepare without package fails", [&] { preparing_before_a_package_is_active_fails(root); });
    test("cache does not change behaviour", [&] { cache_does_not_change_observable_behaviour(root); });
    std::cout << "Native prefetch/definition cache cases: " << passed << " passed, " << failed << " failed\n";
    return int(failed);
}
