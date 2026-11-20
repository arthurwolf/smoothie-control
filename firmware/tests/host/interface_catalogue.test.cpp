// Host tests for InterfaceCatalogue and the v2 interface selection (plan Task 1.4).
#include "sc_platform/interface_catalogue.hpp"
#include "sc_platform/screen_edit.hpp"
#include <smoothie_control/core.hpp>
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
    char pattern[] = "/tmp/interface-catalogueXXXXXX";
    const char* made = mkdtemp(pattern);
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

int main() {
    paths_resolve_to_folder_or_shared_library();
    shared_entry_screen_is_found_in_the_library();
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
    replace_source_restores_backup_on_failure_when_requested();
    unchanged_customization_writes_nothing();
    if (failures) {
        std::cerr << "interface-catalogue: " << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "interface-catalogue: all checks passed\n";
    return 0;
}
