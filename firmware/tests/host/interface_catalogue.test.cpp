// Host tests for InterfaceCatalogue and the v2 interface selection (plan Task 1.4).
#include "sc_platform/interface_catalogue.hpp"
#include "sc_platform/screen_edit.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_ai_edit.hpp>
#include <smoothie_control/screen_pack.hpp>
#include <sys/stat.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace smoothie_control::platform;
namespace fs = std::filesystem;
namespace {
int failures = 0;
#define CHECK(condition)                                                                  \
    do {                                                                                  \
        if (!(condition)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #condition "\n"; \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

fs::path make_root() {
    auto pattern = (fs::temp_directory_path() / "interface-catalogueXXXXXX").string();
    const char* made = mkdtemp(pattern.data());
    if (!made) std::abort();
    return made;
}
void put(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}
const std::string kPackage = "schema_version: \"0.1\"\npackage_id: p\npackage_version: \"1\"\nentry_screen: home.yaml\n";
void interface_folder(const fs::path& root, const std::string& folder, const std::string& package = kPackage, bool entry = true) {
    const auto dir = root / "data/screens/src" / folder;
    put(dir / "package.yaml", package);
    put(dir / "interface.yaml", "schema_version: \"0.1\"\nid: " + folder + "\ntitle: " + folder + " title\ndescription: About " + folder + "\n");
    if (entry) put(dir / "home.yaml", "id: home\n");
}
std::vector<std::string> ids(const std::vector<InterfaceEntry>& entries, bool valid_only) {
    std::vector<std::string> out;
    for (const auto& e : entries)
        if (!valid_only || e.valid()) out.push_back(e.interface_id);
    return out;
}

void lists_valid_folders_sorted() {
    const auto sd = make_root();
    interface_folder(sd, "laser");
    interface_folder(sd, "cnc");
    interface_folder(sd, "shared");
    interface_folder(sd, ".incoming-x");
    interface_folder(sd, ".trash-y-1");
    put(sd / "data/screens/src/readme.txt", "not a folder\n");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK((ids(entries, false) == std::vector<std::string>{"sd:cnc", "sd:laser"}));
    CHECK(entries.size() == 2 && entries[0].info.title == "cnc title" && entries[0].metadata.entry_screen == "home.yaml");
    fs::remove_all(sd);
}
void legacy_files_list_is_ignored_with_warning() {
    const auto sd = make_root();
    interface_folder(sd, "cnc", kPackage + "files:\n  - path: home.yaml\n    byte_length: 3\n    sha256: \"" + std::string(64, 'a') +
                                    "\"\n    media_type: application/yaml\n");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 1 && entries[0].valid() && entries[0].metadata.warnings.size() == 1);
    fs::remove_all(sd);
}
void missing_entry_screen_is_listed_with_error_not_selected() {
    const auto sd = make_root();
    interface_folder(sd, "broken", kPackage, false);
    interface_folder(sd, "cnc");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 2 && !entries[0].valid() && entries[0].error.code == "entry_screen_missing");
    CHECK(choose_interface(entries, std::string("sd:broken")) == "sd:cnc");
    fs::remove_all(sd);
}
void selection_v1_value_is_treated_as_unset() {
    CHECK(!decode_interface_selection("v1:sc-abc:" + std::string(64, '0')));
    CHECK(!decode_interface_selection("interface-cnc"));
    CHECK(!decode_interface_selection("v2:nowhere:cnc"));
    CHECK(!decode_interface_selection("v2:sd:../x"));
    CHECK(decode_interface_selection(encode_interface_selection("flash:cnc")) == std::optional<std::string>("flash:cnc"));
    const auto sd = make_root();
    interface_folder(sd, "cnc");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(choose_interface(entries, decode_interface_selection("v1:sc-abc:" + std::string(64, '0'))) == "sd:cnc");
    fs::remove_all(sd);
}
void selection_falls_back_sd_then_flash_then_builtin() {
    const auto sd = make_root();
    const auto flash = make_root();
    interface_folder(flash, "panel");
    ContentFiles flash_only(sd.string(), flash.string());
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(flash_only, entries).ok());
    CHECK(choose_interface(entries, std::nullopt) == "flash:panel");
    interface_folder(sd, "zeta");
    CHECK(InterfaceCatalogue().scan(flash_only, entries).ok());
    CHECK((ids(entries, true) == std::vector<std::string>{"sd:zeta", "flash:panel"}));
    CHECK(choose_interface(entries, std::nullopt) == "sd:zeta");
    CHECK(choose_interface(entries, std::string("flash:panel")) == "flash:panel");
    CHECK(choose_interface({}, std::nullopt) == kBuiltinInterfaceId);
    CHECK(choose_interface({}, std::string(kBuiltinInterfaceId)) == kBuiltinInterfaceId);
    fs::remove_all(sd);
    fs::remove_all(flash);
}
void invalid_metadata_and_names_are_reported() {
    const auto sd = make_root();
    interface_folder(sd, "bad.name");
    interface_folder(sd, "nopkg");
    fs::remove(sd / "data/screens/src/nopkg/package.yaml");
    interface_folder(sd, "wrongid");
    put(sd / "data/screens/src/wrongid/interface.yaml", "schema_version: \"0.1\"\nid: other\ntitle: t\ndescription: d\n");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 3);
    for (const auto& e : entries) CHECK(!e.valid());
    CHECK(entries[0].error.code == "interface_folder_invalid");
    CHECK(entries[1].error.code == "package_metadata_missing");
    CHECK(entries[2].error.code == "interface_metadata_invalid");
    CHECK(choose_interface(entries, std::nullopt) == kBuiltinInterfaceId);
    fs::remove_all(sd);
}
void missing_tree_and_limit() {
    const auto sd = make_root();
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok() && entries.empty());
    for (int i = 0; i < 65; ++i) fs::create_directories(sd / "data/screens/src" / ("f" + std::to_string(100 + i)));
    CHECK(InterfaceCatalogue().scan(files, entries).code == "interface_limit");
    CHECK(entries.size() == 64);
    fs::remove_all(sd);
}
void paths_resolve_to_folder_or_shared_library() {
    auto sd = interface_content_path("sd:cnc", "screens/home.yaml");
    CHECK(sd && sd->root == ContentRoot::sd && sd->relative == "data/screens/src/cnc/screens/home.yaml");
    auto shared = interface_content_path("flash:panel", "shared/device-v1/round/a.yaml");
    CHECK(shared && shared->root == ContentRoot::flash && shared->relative == "data/screens/src/shared/device-v1/round/a.yaml");
    CHECK(!interface_content_path("builtin:demo", "home.yaml"));
    CHECK(!interface_content_path("sd:cnc", "../laser/home.yaml"));
    CHECK(!interface_content_path("sd:cnc", "shared/"));
    CHECK(!interface_content_path("interface-cnc", "home.yaml"));
}
void shared_entry_screen_is_found_in_the_library() {
    const auto sd = make_root();
    interface_folder(sd, "cnc", "schema_version: \"0.1\"\npackage_id: p\npackage_version: \"1\"\nentry_screen: shared/device-v1/home.yaml\n", false);
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 1 && !entries[0].valid());
    put(sd / "data/screens/src/shared/device-v1/home.yaml", "id: home\n");
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 1 && entries[0].valid());
    fs::remove_all(sd);
}
void missing_local_callback_leaves_standalone_selectable() {
    const auto sd = make_root();
    interface_folder(sd, "cnc");
    interface_folder(sd, "laser", kPackage +
        "required_content: [shared/machine-v1/jobs/file-browser.yaml, job-review.yaml]\n");
    put(sd / "data/screens/src/shared/machine-v1/jobs/file-browser.yaml", "id: browser\n");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(ids(entries, true) == std::vector<std::string>{"sd:cnc"});
    CHECK(entries.size() == 2 && entries[1].error.code == "required_content_missing");
    CHECK(choose_interface(entries, std::string("sd:laser")) == "sd:cnc");
    put(sd / "data/screens/src/laser/job-review.yaml", "id: review\n");
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(choose_interface(entries, std::string("sd:laser")) == "sd:laser");
    fs::remove_all(sd);
}
void grouped_requirements_observe_directories_and_changes() {
    const auto sd = make_root();
    const auto src = sd / "data/screens/src";
    interface_folder(sd, "laser", kPackage +
        "required_content: [shared/z.yaml, shared/a.yaml, shared/c.yaml, shared/b.yaml, x.yaml, z.yaml, a.yaml, b.yaml]\n");
    for (const auto* name : {"shared/z.yaml", "shared/a.yaml", "shared/c.yaml", "shared/b.yaml",
                             "laser/x.yaml", "laser/z.yaml", "laser/a.yaml", "laser/b.yaml"})
        put(src / name, "id: screen\n");
    ContentFiles files(sd.string(), "");
    const auto inspect = [&] { return InterfaceCatalogue().inspect(files, ContentRoot::sd, "laser"); };
    CHECK(inspect().valid());
    CHECK(inspect().metadata.required_content.size() == 8);
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 1 && entries.front().valid() && entries.front().metadata.required_content.capacity() == 0);
    fs::remove(src / "shared/z.yaml");
    fs::create_directory(src / "shared/z.yaml");
    fs::remove(src / "shared/a.yaml");
    CHECK(inspect().error.message == "Required content shared/z.yaml not found");
    fs::remove(src / "shared/z.yaml");
    put(src / "shared/z.yaml", "id: z\n");
    CHECK(inspect().error.message == "Required content shared/a.yaml not found");
    put(src / "shared/a.yaml", "id: a\n");
    fs::remove(src / "laser/z.yaml");
    CHECK(inspect().error.message == "Required content z.yaml not found");
    put(src / "laser/z.yaml", "id: z\n");
    CHECK(inspect().valid());
    fs::remove(src / "laser/home.yaml");
    fs::create_directory(src / "laser/home.yaml");
    CHECK(inspect().error.code == "entry_screen_missing");
    fs::remove_all(sd);
}

void boot_candidates_order_and_pending_switch() {
    const auto sd = make_root();
    const auto flash = make_root();
    interface_folder(sd, "cnc");
    interface_folder(sd, "laser");
    interface_folder(sd, "broken", kPackage, false);
    interface_folder(flash, "panel");
    ContentFiles files(sd.string(), flash.string());
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    using V = std::vector<std::string>;
    CHECK((boot_candidates(entries, std::string("sd:laser"), false, true) == V{"sd:laser", "sd:cnc", "flash:panel", "builtin:demo"}));
    CHECK((boot_candidates(entries, std::nullopt, false, false) == V{"sd:cnc", "sd:laser", "flash:panel"}));
    CHECK((boot_candidates(entries, std::string("sd:broken"), false, false) == V{"sd:cnc", "sd:laser", "flash:panel"}));
    CHECK((boot_candidates(entries, std::string("flash:panel"), true, true) == V{"flash:panel"}));
    CHECK(boot_candidates(entries, std::string("sd:broken"), true, true).empty());
    CHECK((boot_candidates(entries, std::string("builtin:demo"), false, true) == V{"builtin:demo", "sd:cnc", "sd:laser", "flash:panel"}));
    CHECK(boot_candidates({}, std::string("builtin:demo"), false, false).empty());
    fs::remove_all(sd);
    fs::remove_all(flash);
}
}  // namespace

// Plan Task 1.5: an edited screen is read by plain path. package.yaml carries no hashes, so a hand
// edit of home.yaml needs no manifest update. (The plan placed this in interactions.test.cpp, which
// only exercises renderer dialogs; the firmware's read path is catalogue + resolver + ContentFiles.)
void edited_screen_without_manifest_update_loads() {
    const auto sd = make_root();
    interface_folder(sd, "cnc", kPackage + "files:\n  - {path: home.yaml, byte_length: 9, sha256: \"0000000000000000000000000000000000000000000000000000000000000000\"}\n", false);
    put(sd / "data/screens/src/cnc/home.yaml",
        "schema_version: \"0.1\"\nid: \"home\"\ntitle: \"Home\"\nroot:\n  kind: \"container\"\n  id: \"root\"\n  children:\n"
        "    - {kind: \"text\", text: \"Edited by hand\", id: \"edited\"}\n");
    ContentFiles files(sd.string(), "");
    std::vector<InterfaceEntry> entries;
    CHECK(InterfaceCatalogue().scan(files, entries).ok());
    CHECK(entries.size() == 1 && entries[0].valid());
    const auto path = interface_content_path("sd:cnc", entries.empty() ? "" : entries[0].metadata.entry_screen);
    CHECK(path.has_value());
    std::vector<uint8_t> bytes;
    CHECK(path && files.read(*path, 262144, bytes).ok());
    const auto screen = smoothie_control::decode_screen(bytes, smoothie_control::Limits{}, "home.yaml",
                                                        &smoothie_control::generated_component_registry());
    CHECK(screen.ok);
    if (!screen.ok) std::cerr << "decode_screen: " << screen.error.code << ": " << screen.error.message << "\n";
    if (screen.ok) {
        CHECK(screen.value.id == "home");
        const auto& children = screen.value.root.children;
        CHECK(children.size() == 1 && children[0].text == std::optional<std::string>{"Edited by hand"});
    }
    fs::remove_all(sd);
}

// ContentEditService (plan Task 1.6): in-place edits with a one-level .bak backup.
const std::string kEditScreen = "schema_version: \"0.1\"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  step: 1 # keep\n  value: 10\n";
std::string text_of(const fs::path& path) { std::ifstream in(path, std::ios::binary); return {std::istreambuf_iterator<char>(in), {}}; }
smoothie_control::ScreenCustomization increment(double step) {
    smoothie_control::ScreenCustomization edit;
    edit.screen_id = "home";
    edit.node_id = "amount";
    edit.change.kind = smoothie_control::ScreenCustomization::Kind::increment;
    edit.change.step = step;
    return edit;
}
void customize_writes_backup_then_source() {
    const auto root = make_root();
    put(root / "data/screens/src/cnc/home.yaml", kEditScreen);
    ContentFiles files(root.string(), "");
    std::vector<std::string> order;
    files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::written) order.push_back(event.path.relative + "/" + change_origin_name(event.origin));
    });
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    Operation operation({41, 1}, 10000);
    const auto result = editor.customize({ContentRoot::sd, "data/screens/src/cnc/home.yaml"}, increment(0.25), operation);
    CHECK(result.ok);
    if (!result.ok) std::cerr << result.error.code << ": " << result.error.message << "\n";
    CHECK(result.ok && result.value.changed && !result.value.compile);
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml.bak") == kEditScreen);
    const auto edited = text_of(root / "data/screens/src/cnc/home.yaml");
    CHECK(edited.find("step: 0.25 # keep") != std::string::npos);
    CHECK(result.ok && std::string(result.value.bytes.begin(), result.value.bytes.end()) == edited);
    CHECK(order.size() == 2);
    CHECK(order.size() == 2 && order[0] == "data/screens/src/cnc/home.yaml.bak/editor");
    CHECK(order.size() == 2 && order[1] == "data/screens/src/cnc/home.yaml/editor");
    // Metadata and non-source paths are refused.
    Operation refused({41, 2}, 10000);
    CHECK(editor.customize({ContentRoot::sd, "data/screens/src/cnc/package.yaml"}, increment(1), refused).error.code == "edit_invalid");
    CHECK(editor.customize({ContentRoot::sd, "data/system/config.yaml"}, increment(1), refused).error.code == "edit_unavailable");
    fs::remove_all(root);
}
// Plan Task 6.5: with the compiler module active, the customization runs through the hook (the module); its result is
// written exactly like the native one and its failure is returned unchanged.
void customize_uses_the_customizer_hook() {
    const auto root = make_root();
    put(root / "data/screens/src/cnc/home.yaml", kEditScreen);
    ContentFiles files(root.string(), "");
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    unsigned calls = 0;
    editor.set_customizer([&](const smoothie_control::Bytes& base, const smoothie_control::Bytes& current, const smoothie_control::ScreenCustomization& c, const smoothie_control::Limits&) {
        ++calls;
        CHECK(base == current && c.node_id == "amount");
        smoothie_control::ScreenCustomizationResult r;
        const std::string text = "schema_version: \"0.1\"\nid: home\n# from the module\n";
        r.bytes.assign(text.begin(), text.end());
        r.changed = true;
        return smoothie_control::Result<smoothie_control::ScreenCustomizationResult>::success(std::move(r));
    });
    Operation operation({41, 3}, 10000);
    const auto result = editor.customize({ContentRoot::sd, "data/screens/src/cnc/home.yaml"}, increment(0.25), operation);
    CHECK(calls == 1 && result.ok && result.value.changed);
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml").find("# from the module") != std::string::npos);
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml.bak") == kEditScreen);
    editor.set_customizer([](const smoothie_control::Bytes&, const smoothie_control::Bytes&, const smoothie_control::ScreenCustomization&, const smoothie_control::Limits&) {
        return smoothie_control::Result<smoothie_control::ScreenCustomizationResult>::failure(smoothie_control::sc_error("compiler_missing", "no module"));
    });
    Operation missing({41, 4}, 10000);
    CHECK(editor.customize({ContentRoot::sd, "data/screens/src/cnc/home.yaml"}, increment(1), missing).error.code == "compiler_missing");
    fs::remove_all(root);
}
void replace_source_restores_backup_on_failure_when_requested() {
    const auto root = make_root();
    put(root / "data/screens/src/cnc/home.yaml", kEditScreen);
    ContentFiles files(root.string(), "");
    int compiles = 0;
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr, [&](const ContentPath&, Operation&) {
        ++compiles;
        return Status::failure("compile_failed", "stubbed compiler failure");
    });
    const std::string replacement = "schema_version: \"0.1\"\nid: home\nroot: {id: other, kind: text}\n";
    Operation operation({42, 1}, 10000);
    const auto restored = editor.replace_source({ContentRoot::sd, "data/screens/src/cnc/home.yaml"},
                                                smoothie_control::Bytes(replacement.begin(), replacement.end()), ChangeOrigin::llm, true, operation);
    CHECK(!restored.ok && restored.error.code == "compile_failed" && compiles == 1);
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml") == kEditScreen);
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml.bak") == kEditScreen);
    Operation kept_operation({42, 2}, 10000);
    const auto kept = editor.replace_source({ContentRoot::sd, "data/screens/src/cnc/home.yaml"},
                                            smoothie_control::Bytes(replacement.begin(), replacement.end()), ChangeOrigin::llm, false, kept_operation);
    CHECK(kept.ok && kept.value.changed && kept.value.compile && !kept.value.compile->ok());
    CHECK(text_of(root / "data/screens/src/cnc/home.yaml") == replacement);
    fs::remove_all(root);
}
void concurrent_edits_win_during_backup_and_rollback() {
    using smoothie_control::Bytes;
    const auto root = make_root();
    ContentFiles files(root.string(), "");
    const ContentPath target{ContentRoot::sd, "data/screens/src/cnc/home.yaml"};
    const auto source = root / target.relative;
    put(source, kEditScreen);
    const Bytes previous(kEditScreen.begin(), kEditScreen.end());
    const Bytes candidate{'n', 'e', 'w'};
    Operation save({44, 1}, UINT64_MAX);
    const auto during = files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::written && event.path.relative == target.relative + ".bak")
            put(source, "external edit");
    });
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    const auto result = editor.publish_customization(target, previous, candidate, save);
    CHECK(!result.ok && result.error.code == "edit_conflict");
    CHECK(text_of(source) == "external edit");
    CHECK(text_of(source.string() + ".bak") == kEditScreen);
    files.unsubscribe(during);

    Operation stale({44, 2}, UINT64_MAX);
    put(source.string() + ".bak", "keep backup");
    const auto conflict = editor.publish_customization(target, previous, candidate, stale);
    CHECK(!conflict.ok && conflict.error.code == "edit_conflict");
    CHECK(text_of(source.string() + ".bak") == "keep backup");

    ContentEditService failing(files, smoothie_control::Limits{}, nullptr, [&](const ContentPath&, Operation&) {
        put(source, "newer edit");
        return Status::failure("compile_failed", "injected");
    });
    Operation rollback({44, 3}, UINT64_MAX);
    const auto restored = failing.replace_source(target, candidate, ChangeOrigin::llm, true, rollback);
    CHECK(!restored.ok && restored.error.code == "edit_conflict");
    CHECK(text_of(source) == "newer edit" && text_of(source.string() + ".bak") == "external edit");
    fs::remove_all(root);
}

void cancelled_after_backup_does_not_publish() {
    const auto root = make_root();
    const ContentPath target{ContentRoot::sd, "data/screens/src/cnc/home.yaml"};
    put(root / target.relative, kEditScreen);
    ContentFiles files(root.string(), "");
    Operation save({44, 4}, UINT64_MAX);
    files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::written && event.path.relative == target.relative + ".bak") CHECK(save.cancel());
    });
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    const auto result = editor.customize(target, increment(0.25), save);
    CHECK(!result.ok && result.error.code == "cancelled");
    CHECK(text_of(root / target.relative) == kEditScreen);
    fs::remove_all(root);
}

void unchanged_customization_writes_nothing() {
    const auto root = make_root();
    put(root / "data/screens/src/cnc/home.yaml", kEditScreen);
    ContentFiles files(root.string(), "");
    size_t events = 0;
    files.subscribe([&](const ChangeEvent&) { ++events; });
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    Operation operation({43, 1}, 10000);
    const auto result = editor.customize({ContentRoot::sd, "data/screens/src/cnc/home.yaml"}, increment(1), operation);
    CHECK(result.ok && !result.value.changed);
    CHECK(events == 0);
    CHECK(!fs::exists(root / "data/screens/src/cnc/home.yaml.bak"));
    fs::remove_all(root);
}

void parameter_override_round_trip() {
    const auto root = make_root();
    const ContentPath path{ContentRoot::sd, "data/screens/src/cnc/axis.yaml"};
    const std::string header = "schema_version: \"0.1\"\nid: axis\nparameters:\n  axis: {values: [X, Y, Z], default: Z}\n"
                               "  mode: {values: [fine, coarse], default: fine}\n"
                               "root: {id: readout, kind: text, text: ";
    const auto source = header + "Base}\n";
    const auto candidate = header + "Position}\n";
    put(root / path.relative, source);
    ContentFiles files(root.string(), "");
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    Operation operation({44, 1}, UINT64_MAX);
    const smoothie_control::Bytes base(source.begin(), source.end()), variant(candidate.begin(), candidate.end());
    CHECK(editor.create_override(path, base, variant, {{"axis","Z"}}, {}, operation).ok());
    CHECK(editor.create_override(path, base, variant, {{"axis","Z"}}, {}, operation).code == "edit_conflict");
    ContentFiles reopened(root.string(), "");
    ContentEditService reader(reopened, smoothie_control::Limits{}, nullptr);
    auto z = reader.read_override(path, base, {});
    CHECK(z.ok && z.value.source && *z.value.source == variant && !z.value.stale);
    const auto explicit_defaults = reader.read_override(path, base, {{"axis", "Z"}, {"mode", "fine"}});
    CHECK(explicit_defaults.ok && explicit_defaults.value.source == variant && !explicit_defaults.value.stale);
    const auto reordered = reader.read_override(path, base, {{"mode", "fine"}, {"axis", "Z"}});
    CHECK(reordered.ok && reordered.value.source == variant && !reordered.value.stale);
    const auto coarse = reader.read_override(path, base, {{"mode", "coarse"}, {"axis", "Z"}});
    CHECK(coarse.ok && !coarse.value.source && !coarse.value.stale);
    auto changed_schema = source;
    changed_schema.replace(changed_schema.find("[X, Y, Z]"), sizeof("[X, Y, Z]") - 1, "[X, Z]");
    const smoothie_control::Bytes different_schema(changed_schema.begin(), changed_schema.end());
    const auto schema_stale = reader.read_override(path, different_schema, {});
    CHECK(schema_stale.ok && !schema_stale.value.source && schema_stale.value.stale);
    smoothie_control::OpenScreenAiEditor target{1, 2, "fixture", "axis.yaml", smoothie_control::screen_source_sha256(variant), {{"axis","Z"}}};
    auto captured = reader.capture(path, target);
    CHECK(captured.ok && captured.value.base == base && captured.value.effective_override.source == variant);
    target.content_sha256 = smoothie_control::screen_source_sha256(base);
    captured = reader.capture(path, target);
    CHECK(!captured.ok && captured.error.code == "edit_stale");
    for (const auto* axis : {"X", "Y"}) {
        auto other = reader.read_override(path, base, {{"axis",axis}});
        CHECK(other.ok && !other.value.source && !other.value.stale);
    }
    const auto changed = header + "New base}\n";
    const smoothie_control::Bytes current(changed.begin(), changed.end());
    CHECK(reader.replace_override(path, base, variant, current, {{"axis","Z"}}, {}, operation).ok());
    const auto replaced = editor.read_override(path, base, {{"axis","Z"}});
    CHECK(replaced.ok && replaced.value.source && *replaced.value.source == current);
    CHECK(reader.replace_override(path, base, variant, current, {{"axis","Z"}}, {}, operation).code == "edit_conflict");
    CHECK(reader.undo_created_override(path, base, variant, {{"axis","Z"}}, operation).code == "edit_conflict");
    CHECK(reader.replace_override(path, base, current, variant, {{"axis","Z"}}, {}, operation).ok());
    CHECK(reopened.write_atomic(path, current, ChangeOrigin::llm).ok());
    auto stale = reader.read_override(path, current, {{"axis","Z"}});
    CHECK(stale.ok && !stale.value.source && stale.value.stale);
    target.content_sha256 = smoothie_control::screen_source_sha256(current);
    captured = reader.capture(path, target);
    CHECK(captured.ok && captured.value.base == current && captured.value.effective_override.stale);
    CHECK(captured.ok && captured.value.effective_override.stale_record.has_value());
    if (captured.ok && captured.value.effective_override.stale_record) {
        const auto& stale_record = *captured.value.effective_override.stale_record;
        Operation rebase({44, 2}, UINT64_MAX);
        CHECK(reader.swap_stale_override(path, current, stale_record, variant, {{"axis","Z"}}, false, {}, rebase).ok());
        auto updated = reader.read_override(path, current, {{"axis","Z"}});
        CHECK(updated.ok && updated.value.source == variant && !updated.value.stale);
        Operation conflicting({44, 3}, UINT64_MAX);
        CHECK(reader.swap_stale_override(path, current, stale_record, variant, {{"axis","Z"}}, false, {}, conflicting).code == "edit_conflict");
        Operation undo_rebase({44, 4}, UINT64_MAX);
        CHECK(reader.swap_stale_override(path, current, stale_record, variant, {{"axis","Z"}}, true, {}, undo_rebase).ok());
        auto restored = reader.read_override(path, current, {{"axis","Z"}}, true);
        CHECK(restored.ok && restored.value.stale && restored.value.stale_record == stale_record);
    }
    CHECK(reader.undo_created_override(path, base, variant, {{"axis","Z"}}, operation).code == "edit_conflict");
    CHECK(reopened.write_atomic(path, base, ChangeOrigin::llm).ok());
    CHECK(reader.undo_created_override(path, base, current, {{"axis","Z"}}, operation).code == "edit_conflict");
    CHECK(reader.undo_created_override(path, base, variant, {{"axis","Z"}}, operation).ok());
    auto undone = reader.read_override(path, base, {{"axis","Z"}});
    CHECK(undone.ok && !undone.value.source && !undone.value.stale);

    fs::remove_all(root);
}

void screen_ai_service_envelope() {
    using namespace smoothie_control;
    OpenScreenAiEditor origin{1, 2, "local-interface", "private/path.yaml", "local-digest", {{"axis", "Z"}}};
    ScreenAiEditSession session(origin, Bytes{'i','d',':',' ','a'});
    auto attempt = session.generate("Show \"position\".\nKeep controls.");
    CHECK(attempt.ok);
    Viewport viewport;
    viewport.width = viewport.height = 360;
    viewport.shape = Viewport::Shape::round;
    auto request = encode_screen_ai_request("test-request", origin, attempt.value, 1024, viewport);
    CHECK(request.ok && request.value.find(R"("viewport":{"width":360,"height":360,"shape":"round"})") != std::string::npos);
    CHECK(request.ok && request.value.find("local-interface") == std::string::npos);
    CHECK(request.value.find("private/path.yaml") == std::string::npos && request.value.find("local-digest") == std::string::npos);
    CHECK(request.value.find("\\\"position\\\".\\u000a") != std::string::npos);
    CHECK(request.value.find("\"parameters\":{\"axis\":\"Z\"}") != std::string::npos);
    const auto candidate = decode_screen_ai_reply(R"({"version":1,"request_id":"test-request","yaml":"id: updated"})", "test-request", 1024);
    CHECK(candidate.ok && std::string(candidate.value.begin(), candidate.value.end()) == "id: updated");
    const auto late = decode_screen_ai_reply(R"({"version":1,"request_id":"other","yaml":"id: updated"})", "test-request", 1024);
    CHECK(!late.ok && late.error.code == "generation_invalid");
    const auto busy = decode_screen_ai_reply(R"({"version":1,"request_id":"test-request","error":{"code":"capacity"}})", "test-request", 1024);
    CHECK(!busy.ok && busy.error.code == "generation_unavailable");
    const auto ambiguous = decode_screen_ai_reply(
        R"({"version":1,"request_id":"test-request","yaml":"id: updated","error":{"code":"capacity"}})", "test-request", 1024);
    CHECK(!ambiguous.ok && ambiguous.error.code == "generation_invalid");
    class Registry final : public ComponentRegistry {
    public:
        bool contains(std::string_view kind) const override { return kind == "readout" || kind == "other"; }
        std::size_t count() const override { return 2; }
        ComponentLookup lookup(std::string_view kind) const override {
            return {std::make_shared<const ComponentDefinition>(JsonValue::Object{
                {"kind", std::string(kind)}, {"description", "A <value> & label"},
                {"expand", "internal-only"}, {"count", 2},
            }), {}};
        }
    } registry;
    attempt.value.instruction = "Show the <Z> value & keep the readout.";
    const auto prompt = build_kilo_screen_edit_prompt(origin, attempt.value, 1024, viewport, &registry);
    CHECK(prompt.ok && prompt.value.find("<scope>current_version</scope>") != std::string::npos);
    CHECK(prompt.value.find("<viewport><width>360</width><height>360</height><shape>round</shape></viewport>") != std::string::npos);
    CHECK(prompt.value.find("<instruction>Show the &lt;Z&gt; value &amp; keep the readout.</instruction>") != std::string::npos);
    CHECK(prompt.value.find(R"({"count":2,"description":"A &lt;value&gt; &amp; label","kind":"readout"})") != std::string::npos);
    CHECK(prompt.value.find("internal-only") == std::string::npos);
    CHECK(prompt.value.find(R"("kind":"other")") == std::string::npos);
    CHECK(prompt.value.find("private/path.yaml") == std::string::npos);
    const auto kilo = encode_kilo_screen_edit(prompt.value);
    CHECK(kilo.ok && kilo.value.find(R"("model":"kilo-auto/free","stream":false)") != std::string::npos);
    const auto generated = decode_kilo_screen_edit(R"({"choices":[{"finish_reason":"stop","message":{"content":"id: updated"}}]})", 1024);
    CHECK(generated.ok && std::string(generated.value.begin(), generated.value.end()) == "id: updated");
    const auto truncated = decode_kilo_screen_edit(R"({"choices":[{"finish_reason":"length","message":{"content":"id: updated"}}]})", 1024);
    CHECK(!truncated.ok && truncated.error.code == "generation_invalid");
    const auto kilo_busy = decode_kilo_screen_edit(R"({"error":{"code":"429"}})", 1024);
    CHECK(!kilo_busy.ok && kilo_busy.error.code == "generation_unavailable");
}

void preview_keeps_the_source_read_only() {
    using namespace smoothie_control;
    const auto root = make_root();
    interface_folder(root, "cnc");
    const smoothie_control::platform::ContentPath path{ContentRoot::sd, "data/screens/src/cnc/home.yaml"};
    const std::string definitions = "schema_version: \"0.1\"\nid: home\nroot:\n  id: root\n  kind: container\n  children:\n    - {id: label, kind: text, text: ";
    const auto source = definitions + "Original}\ntitle: Original\n";
    const auto replacement = definitions + "Updated}\ntitle: Updated\n";
    put(root / path.relative, source);
    ContentFiles files(root.string(), "");
    int writes = 0;
    files.subscribe([&](const ChangeEvent&) { ++writes; });
    ContentEditService editor(files, Limits{}, &generated_component_registry());
    Operation operation({46, 1}, UINT64_MAX);
    Viewport viewport;
    viewport.width = 320;
    viewport.height = 240;
    auto preview = editor.preview(path, Bytes(source.begin(), source.end()), Bytes(replacement.begin(), replacement.end()), viewport, operation, true);
    if (!preview.ok) std::cerr << preview.error.code << ": " << preview.error.message << '\n';
    CHECK(preview.ok && !preview.value.pack.empty());
    if (preview.ok) {
        const auto& candidate = preview.value.pack;
        const auto& baseline = preview.value.baseline_pack;
        const auto decoded_candidate = decode_screen_pack(candidate.data(), candidate.size(), Limits{});
        const auto decoded_baseline = decode_screen_pack(baseline.data(), baseline.size(), Limits{});
        CHECK(decoded_candidate.ok && decoded_candidate.value->title == "Updated");
        CHECK(decoded_baseline.ok && decoded_baseline.value->title == "Original");
    }
    CHECK(preview.ok && preview.value.dependencies.size() == 1 &&
        preview.value.dependencies.front().first.relative == "data/screens/src/cnc/package.yaml");
    CHECK(writes == 0 && text_of(root / path.relative) == source);
    fs::remove_all(root);
}

void base_edit_round_trip() {
    const auto root = make_root();
    const ContentPath path{ContentRoot::sd, "data/screens/src/cnc/axis.yaml"};
    const ContentPath dependency{ContentRoot::sd, "data/screens/src/cnc/theme.yaml"};
    put(root / path.relative, "base");
    put(root / dependency.relative, "theme");
    const smoothie_control::Bytes base{'b','a','s','e'}, candidate{'n','e','w'}, expected_theme{'t','h','e','m','e'}, stale_theme{'o','l','d'};
    constexpr std::string_view edit_id = "0123456789abcdef0123456789abcdef";
    ContentFiles files(root.string(), "");
    ContentEditService editor(files, smoothie_control::Limits{}, nullptr);
    Operation operation({45, 1}, UINT64_MAX);
    Operation interrupted({45, 2}, UINT64_MAX);
    const auto listener = files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::written && event.path.relative.find("data/screens/edit-undo/") == 0)
            interrupted.cancel();
    });
    CHECK(editor.publish_base(path, base, candidate, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", {}, interrupted).code == "cancelled");
    files.unsubscribe(listener);
    smoothie_control::Bytes bytes;
    CHECK(files.read(path, 16, bytes).ok() && bytes == base);
    Operation raced({45, 6}, UINT64_MAX);
    bool external_write = false;
    const auto competing_writer = files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::written && event.path.relative.find("data/screens/edit-undo/") == 0)
            external_write = files.write_atomic(path, stale_theme, ChangeOrigin::editor).ok();
    });
    CHECK(editor.publish_base(path, base, candidate, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", {}, raced).code == "edit_conflict");
    files.unsubscribe(competing_writer);
    CHECK(external_write && files.read(path, 16, bytes).ok() && bytes == stale_theme);
    CHECK(files.write_atomic(path, base, ChangeOrigin::editor).ok());
    CHECK(editor.publish_base(path, base, candidate, edit_id, {{dependency, &stale_theme}}, operation).code == "edit_conflict");
    CHECK(editor.publish_base(path, base, candidate, edit_id, {{dependency, &expected_theme}}, operation).ok());
    ContentFiles reopened(root.string(), "");
    ContentEditService reader(reopened, smoothie_control::Limits{}, nullptr);
    CHECK(reopened.read(path, 16, bytes).ok() && bytes == candidate);
    CHECK(reopened.write_atomic(path, stale_theme, ChangeOrigin::llm).ok());
    Operation stale_undo({45, 3}, UINT64_MAX);
    CHECK(reader.undo_base(path, edit_id, stale_undo).code == "edit_conflict");
    CHECK(reopened.write_atomic(path, candidate, ChangeOrigin::editor).ok());
    Operation undo({45, 4}, UINT64_MAX);
    CHECK(reader.undo_base(path, edit_id, undo).ok());
    CHECK(reopened.read(path, 16, bytes).ok() && bytes == base);
    Operation repeat_undo({45, 5}, UINT64_MAX);
    CHECK(reader.undo_base(path, edit_id, repeat_undo).code == "edit_conflict");
    fs::remove_all(root);
}

int main() {
    preview_keeps_the_source_read_only();
    screen_ai_service_envelope();
    base_edit_round_trip();
    paths_resolve_to_folder_or_shared_library();
    shared_entry_screen_is_found_in_the_library();
    missing_local_callback_leaves_standalone_selectable();
    grouped_requirements_observe_directories_and_changes();
    boot_candidates_order_and_pending_switch();
    lists_valid_folders_sorted();
    legacy_files_list_is_ignored_with_warning();
    missing_entry_screen_is_listed_with_error_not_selected();
    selection_v1_value_is_treated_as_unset();
    selection_falls_back_sd_then_flash_then_builtin();
    invalid_metadata_and_names_are_reported();
    missing_tree_and_limit();
    edited_screen_without_manifest_update_loads();
    customize_writes_backup_then_source();
    customize_uses_the_customizer_hook();
    replace_source_restores_backup_on_failure_when_requested();
    concurrent_edits_win_during_backup_and_rollback();
    cancelled_after_backup_does_not_publish();
    unchanged_customization_writes_nothing();
    parameter_override_round_trip();
    if (failures) {
        std::cerr << "interface-catalogue: " << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "interface-catalogue: all checks passed\n";
    return 0;
}
