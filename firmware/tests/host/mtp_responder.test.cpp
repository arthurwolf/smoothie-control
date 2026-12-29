// Host tests for the MTP responder (plan Task 7.2): USB file access through ContentFiles with origin mtp.
// The tests play the host: they send commands, feed or collect data-phase payloads, and read responses.
#include "sc_platform/mtp_responder.hpp"
#include "sc_platform/mtp_out_transfer.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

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

std::string make_root() {
    auto pattern = (std::filesystem::temp_directory_path() / "mtp-responderXXXXXX").string();
    const char* made = mkdtemp(pattern.data());
    if (!made) std::abort();
    return made;
}
void put(const std::string& path, const std::string& text) { std::ofstream(path, std::ios::binary) << text; }
std::string get(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    return s.str();
}
bool present(const std::string& path) {
    struct stat st{};
    return ::stat(path.c_str(), &st) == 0;
}
void mkdirs(const std::string& path) {
    std::string partial;
    std::stringstream parts(path);
    std::string part;
    while (std::getline(parts, part, '/')) {
        partial += part + "/";
        ::mkdir(partial.c_str(), 0755);
    }
}
uint16_t rd16(const std::vector<uint8_t>& b, size_t at) { return uint16_t(b[at] | (b[at + 1] << 8)); }
uint32_t rd32(const std::vector<uint8_t>& b, size_t at) {
    return uint32_t(b[at]) | uint32_t(b[at + 1]) << 8 | uint32_t(b[at + 2]) << 16 | uint32_t(b[at + 3]) << 24;
}
std::vector<uint32_t> array32(const std::vector<uint8_t>& b) {
    std::vector<uint32_t> out;
    if (b.size() < 4) return out;
    const uint32_t count = rd32(b, 0);
    for (uint32_t i = 0; i < count && 4 + 4 * i + 4 <= b.size(); ++i) out.push_back(rd32(b, 4 + 4 * i));
    return out;
}
// ObjectInfo dataset with only the fields the tests need.
struct Info { uint32_t storage = 0; uint16_t format = 0; uint32_t size = 0; uint32_t parent = 0; std::string name; };
Info object_info(const std::vector<uint8_t>& b) {
    Info info;
    info.storage = rd32(b, 0);
    info.format = rd16(b, 4);
    info.size = rd32(b, 8);
    info.parent = rd32(b, 38);
    size_t offset = 52;
    mtp_codec::get_string(b, offset, info.name);
    return info;
}
std::vector<uint8_t> object_info_dataset(uint32_t storage, uint16_t format, uint32_t size, uint32_t parent,
                                         const std::string& name) {
    std::vector<uint8_t> out;
    mtp_codec::put32(out, storage);
    mtp_codec::put16(out, format);
    mtp_codec::put16(out, 0);
    mtp_codec::put32(out, size);
    mtp_codec::put16(out, 0);
    for (int i = 0; i < 6; ++i) mtp_codec::put32(out, 0);  // thumb size/w/h, image w/h/depth
    mtp_codec::put32(out, parent);
    mtp_codec::put16(out, format == mtp::format_association ? 1 : 0);
    mtp_codec::put32(out, 0);
    mtp_codec::put32(out, 0);
    mtp_codec::put_string(out, name);
    mtp_codec::put_string(out, "");
    mtp_codec::put_string(out, "20261120T120000");
    mtp_codec::put_string(out, "");
    return out;
}

struct Result { MtpResponse response; std::vector<uint8_t> data; };
struct Host {
    MtpResponder& responder;
    uint32_t transaction = 1;
    Result run(uint16_t code, std::initializer_list<uint32_t> params = {}, const std::vector<uint8_t>* send = nullptr,
               size_t chunk = 4096) {
        MtpCommand command;
        command.code = code;
        command.transaction_id = transaction++;
        for (const auto value : params) command.params[command.param_count++] = value;
        Result result;
        const auto reply = responder.handle(command);
        if (reply.phase == MtpPhase::response) {
            result.response = reply.response;
            return result;
        }
        if (reply.phase == MtpPhase::data_to_host) {
            std::vector<uint8_t> buffer(chunk);
            while (result.data.size() < reply.data_length) {
                const auto n = responder.data_out(buffer.data(), std::min<size_t>(chunk, reply.data_length - result.data.size()));
                if (!n) break;
                result.data.insert(result.data.end(), buffer.begin(), buffer.begin() + n);
            }
            CHECK(result.data.size() == reply.data_length);
            result.response = responder.finish_data_out();
            return result;
        }
        if (send)
            for (size_t at = 0; at < send->size(); at += chunk)
                responder.data_in(send->data() + at, std::min(chunk, send->size() - at));
        result.response = responder.finish_data_in();
        return result;
    }
};

struct Fixture {
    std::string sd_root = make_root();
    std::string flash_root = make_root();
    ContentFiles files{sd_root, flash_root};
    std::vector<ChangeEvent> events;
    MtpResponder responder{files, MtpVolumes{[](ContentRoot) { return true; },
                                             [](ContentRoot, uint64_t& total, uint64_t& free) {
                                                 total = 8ull << 30;
                                                 free = 4ull << 30;
                                                 return true;
                                             }},
                           MtpIdentity{"Smoothieware", "Smoothie Control", "test", "80B54ED7B8E8"}};
    Host host{responder};
    Fixture() {
        files.subscribe([this](const ChangeEvent& event) { events.push_back(event); });
        CHECK(host.run(mtp::op_open_session, {1}).response.code == mtp::ok);
    }
    ~Fixture() {
        const std::string command = "rm -rf '" + sd_root + "' '" + flash_root + "'";
        if (std::system(command.c_str()) != 0) std::cerr << "cleanup failed\n";
    }
    // Handle of a child named `name` below parent (0xFFFFFFFF = storage root).
    uint32_t child(uint32_t parent, const std::string& name, uint32_t storage = mtp::storage_sd) {
        for (const auto handle : array32(host.run(mtp::op_get_object_handles, {storage, 0, parent}).data))
            if (object_info(host.run(mtp::op_get_object_info, {handle}).data).name == name) return handle;
        return 0;
    }
    uint32_t walk(const std::string& path, uint32_t storage = mtp::storage_sd) {
        uint32_t parent = mtp::all;
        std::stringstream parts(path);
        std::string part;
        while (std::getline(parts, part, '/')) {
            parent = child(parent, part, storage);
            if (!parent) return 0;
        }
        return parent;
    }
    size_t count(ChangeKind kind, const std::string& relative) const {
        size_t n = 0;
        for (const auto& event : events)
            if (event.kind == kind && event.path.relative == relative) ++n;
        return n;
    }
};

void device_info_and_storages() {
    Fixture f;
    CHECK(f.responder.session_id() == 1);  // events carry the session id the host opened
    const auto info = f.host.run(mtp::op_get_device_info);
    CHECK(info.response.code == mtp::ok);
    CHECK(rd16(info.data, 0) == 100 && rd32(info.data, 2) == 6);  // libmtp requires vendor extension id 6
    const auto ids = array32(f.host.run(mtp::op_get_storage_ids).data);
    CHECK(ids.size() == 2 && ids[0] == mtp::storage_sd && ids[1] == mtp::storage_flash);
    const auto storage = f.host.run(mtp::op_get_storage_info, {mtp::storage_sd});
    CHECK(storage.response.code == mtp::ok && rd16(storage.data, 0) == 0x0004 && rd16(storage.data, 2) == 0x0002);
    CHECK(f.host.run(mtp::op_get_storage_info, {0x00030001}).response.code == mtp::invalid_storage_id);
    // Every operation except GetDeviceInfo/OpenSession needs a session.
    CHECK(f.host.run(mtp::op_close_session).response.code == mtp::ok);
    CHECK(f.host.run(mtp::op_get_storage_ids).response.code == mtp::session_not_open);
    CHECK(f.host.run(mtp::op_get_device_info).response.code == mtp::ok);
}

void listing_and_reading() {
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/src/cnc");
    mkdirs(f.sd_root + "/data/screens/compiled/round-360/cnc");
    put(f.sd_root + "/data/screens/src/cnc/home.yaml", "screen: home\n");
    put(f.sd_root + "/data/screens/src/.trash-old-1", "x");                 // dot names stay visible under src/
    put(f.sd_root + "/data/screens/compiled/round-360/cnc/home.scpk", "PACK");
    put(f.sd_root + "/data/screens/compiled/round-360/.hidden", "x");       // ... and are hidden under compiled/
    put(f.sd_root + "/data/screens/src/cnc/.home.yaml.sc-tmp-3", "partial");  // temporaries are never listed
    put(f.flash_root + "/flash.txt", "on flash");
    const auto home = f.walk("data/screens/src/cnc/home.yaml");
    CHECK(home != 0);
    const auto info = object_info(f.host.run(mtp::op_get_object_info, {home}).data);
    CHECK(info.size == 13 && info.format == mtp::format_undefined && info.storage == mtp::storage_sd);
    CHECK(info.parent == f.walk("data/screens/src/cnc"));
    CHECK(f.walk("data/screens/src/.trash-old-1") != 0);
    CHECK(f.walk("data/screens/compiled/round-360/.hidden") == 0);
    CHECK(f.walk("data/screens/src/cnc/.home.yaml.sc-tmp-3") == 0);
    const auto object = f.host.run(mtp::op_get_object, {home}, nullptr, 5);  // several data_out() calls
    CHECK(object.response.code == mtp::ok && std::string(object.data.begin(), object.data.end()) == "screen: home\n");
    const auto partial = f.host.run(mtp::op_get_partial_object, {home, 8, 100});
    CHECK(partial.response.code == mtp::ok && std::string(partial.data.begin(), partial.data.end()) == "home\n");
    CHECK(partial.response.param_count == 1 && partial.response.params[0] == 5);
    CHECK(f.walk("flash.txt", mtp::storage_flash) != 0);
    // Root objects report parent 0; directories are associations.
    const auto data = f.walk("data");
    const auto data_info = object_info(f.host.run(mtp::op_get_object_info, {data}).data);
    CHECK(data_info.parent == 0 && data_info.format == mtp::format_association);
    CHECK(f.host.run(mtp::op_get_object_info, {999999}).response.code == mtp::invalid_object_handle);
    // A handle is stable across listings.
    CHECK(f.walk("data/screens/src/cnc/home.yaml") == home);
    // Reading never emits a change event.
    CHECK(f.events.empty());
}

void send_object_publishes_atomically_and_emits_one_written_event_origin_mtp() {
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/src/cnc");
    const auto folder = f.walk("data/screens/src/cnc");
    const std::string text = "screen: new\nchildren: []\n";
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, uint32_t(text.size()), folder, "new.yaml");
    const auto info = f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &dataset);
    CHECK(info.response.code == mtp::ok && info.response.param_count == 3);
    CHECK(info.response.params[0] == mtp::storage_sd && info.response.params[1] == folder);
    const auto handle = info.response.params[2];
    CHECK(!present(f.sd_root + "/data/screens/src/cnc/new.yaml"));  // nothing before SendObject
    std::vector<uint8_t> body(text.begin(), text.end());
    // Feed in small pieces: still exactly one published file and one event.
    CHECK(f.host.run(mtp::op_send_object, {}, &body, 7).response.code == mtp::ok);
    CHECK(get(f.sd_root + "/data/screens/src/cnc/new.yaml") == text);
    CHECK(f.count(ChangeKind::written, "data/screens/src/cnc/new.yaml") == 1);
    for (const auto& event : f.events) CHECK(event.origin == ChangeOrigin::mtp);
    CHECK(object_info(f.host.run(mtp::op_get_object_info, {handle}).data).size == text.size());
    // Replacing an existing file goes through the same atomic path.
    const std::string replacement = "screen: replaced\n";
    const auto again = object_info_dataset(mtp::storage_sd, mtp::format_undefined, uint32_t(replacement.size()), folder, "new.yaml");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &again).response.code == mtp::ok);
    std::vector<uint8_t> second(replacement.begin(), replacement.end());
    CHECK(f.host.run(mtp::op_send_object, {}, &second).response.code == mtp::ok);
    CHECK(get(f.sd_root + "/data/screens/src/cnc/new.yaml") == replacement);
    // Empty files work (data phase with no payload).
    const auto empty = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 0, mtp::all, "empty.txt");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, mtp::all}, &empty).response.code == mtp::ok);
    std::vector<uint8_t> nothing;
    CHECK(f.host.run(mtp::op_send_object, {}, &nothing).response.code == mtp::ok);
    CHECK(present(f.sd_root + "/empty.txt") && get(f.sd_root + "/empty.txt").empty());
    // SendObject without a preceding SendObjectInfo is refused.
    CHECK(f.host.run(mtp::op_send_object, {}, &nothing).response.code == mtp::no_valid_object_info);
}

void cancelled_send_object_publishes_nothing() {
    Fixture f;
    const std::string text(10000, 'x');
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, uint32_t(text.size()), mtp::all, "big.bin");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, mtp::all}, &dataset).response.code == mtp::ok);
    MtpCommand command;
    command.code = mtp::op_send_object;
    const auto upload = f.responder.handle(command);
    CHECK(upload.phase == MtpPhase::data_from_host);
    // The transport ends a host-to-device phase at the announced size: SendObject reports it.
    CHECK(upload.data_length == text.size());
    f.responder.data_in(reinterpret_cast<const uint8_t*>(text.data()), 4000);
    f.responder.cancel();
    CHECK(!present(f.sd_root + "/big.bin"));
    CHECK(f.events.empty());
    std::vector<DirectoryEntry> entries;
    CHECK(f.files.list(ContentPath{ContentRoot::sd, ""}, 100, entries).ok());
    for (const auto& entry : entries) CHECK(entry.name.find(".sc-tmp-") == std::string::npos);
    // A short transfer (host stopped early without cancel) is not published either.
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, mtp::all}, &dataset).response.code == mtp::ok);
    std::vector<uint8_t> short_body(text.begin(), text.begin() + 100);
    CHECK(f.host.run(mtp::op_send_object, {}, &short_body).response.code == mtp::incomplete_transfer);
    CHECK(!present(f.sd_root + "/big.bin"));
    // The responder accepts the next transaction normally.
    CHECK(f.host.run(mtp::op_get_storage_ids).response.code == mtp::ok);
    // An unknown size (0xFFFFFFFF: objects of 4 GiB or more) cannot end a USB data phase and cannot fit FAT.
    const auto huge = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 0xFFFFFFFFu, mtp::all, "huge.bin");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, mtp::all}, &huge).response.code == mtp::object_too_large);
    // Without a valid ObjectInfo the payload length is unknown: the phase is one dataset transfer (0).
    MtpCommand orphan;
    orphan.code = mtp::op_send_object;
    const auto refused = f.responder.handle(orphan);
    CHECK(refused.phase == MtpPhase::data_from_host && refused.data_length == 0);
    CHECK(f.responder.finish_data_in().code == mtp::no_valid_object_info);
}

void folders_create_and_delete_folder_emits_directory_removed() {
    Fixture f;
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_association, 0, mtp::all, "laser");
    const auto created = f.host.run(mtp::op_send_object_info, {mtp::storage_sd, mtp::all}, &dataset);
    CHECK(created.response.code == mtp::ok && created.response.param_count == 3);
    CHECK(present(f.sd_root + "/laser"));
    CHECK(f.count(ChangeKind::directory_created, "laser") == 1);
    put(f.sd_root + "/laser/a.yaml", "a");
    mkdirs(f.sd_root + "/laser/sub");
    put(f.sd_root + "/laser/sub/b.yaml", "b");
    f.events.clear();
    CHECK(f.host.run(mtp::op_delete_object, {created.response.params[2]}).response.code == mtp::ok);
    CHECK(!present(f.sd_root + "/laser"));
    CHECK(f.count(ChangeKind::directory_removed, "laser") == 1);
    for (const auto& event : f.events) CHECK(event.origin == ChangeOrigin::mtp);
    // The deleted handle is gone.
    CHECK(f.host.run(mtp::op_get_object_info, {created.response.params[2]}).response.code == mtp::invalid_object_handle);
    // Single file delete.
    put(f.sd_root + "/x.txt", "x");
    const auto x = f.walk("x.txt");
    CHECK(f.host.run(mtp::op_delete_object, {x}).response.code == mtp::ok && !present(f.sd_root + "/x.txt"));
    CHECK(f.count(ChangeKind::removed, "x.txt") == 1);
    // Deleting everything at once is refused.
    CHECK(f.host.run(mtp::op_delete_object, {mtp::all}).response.code != mtp::ok);
}

void rename_via_object_filename_emits_rename_pair() {
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/src/cnc");
    put(f.sd_root + "/data/screens/src/cnc/old.yaml", "x");
    const auto handle = f.walk("data/screens/src/cnc/old.yaml");
    std::vector<uint8_t> name;
    mtp_codec::put_string(name, "new.yaml");
    CHECK(f.host.run(mtp::op_set_object_prop_value, {handle, mtp::prop_object_file_name}, &name).response.code == mtp::ok);
    CHECK(!present(f.sd_root + "/data/screens/src/cnc/old.yaml") && get(f.sd_root + "/data/screens/src/cnc/new.yaml") == "x");
    CHECK(f.count(ChangeKind::renamed_from, "data/screens/src/cnc/old.yaml") == 1);
    CHECK(f.count(ChangeKind::renamed_to, "data/screens/src/cnc/new.yaml") == 1);
    // Same handle, new name.
    CHECK(object_info(f.host.run(mtp::op_get_object_info, {handle}).data).name == "new.yaml");
    const auto value = f.host.run(mtp::op_get_object_prop_value, {handle, mtp::prop_object_file_name});
    size_t offset = 0;
    std::string read_back;
    CHECK(mtp_codec::get_string(value.data, offset, read_back) && read_back == "new.yaml");
    // Names with a path separator are refused.
    std::vector<uint8_t> bad;
    mtp_codec::put_string(bad, "../escape.yaml");
    CHECK(f.host.run(mtp::op_set_object_prop_value, {handle, mtp::prop_object_file_name}, &bad).response.code != mtp::ok);
    // MoveObject into another folder.
    mkdirs(f.sd_root + "/data/screens/src/laser");
    const auto laser = f.walk("data/screens/src/laser");
    CHECK(f.host.run(mtp::op_move_object, {handle, mtp::storage_sd, laser}).response.code == mtp::ok);
    CHECK(get(f.sd_root + "/data/screens/src/laser/new.yaml") == "x");
    CHECK(f.count(ChangeKind::renamed_to, "data/screens/src/laser/new.yaml") == 1);
    // Property support and descriptions the hosts query before renaming.
    const auto props = f.host.run(mtp::op_get_object_props_supported, {mtp::format_undefined});
    CHECK(props.response.code == mtp::ok && rd32(props.data, 0) >= 6);
    const auto desc = f.host.run(mtp::op_get_object_prop_desc, {mtp::prop_object_file_name, mtp::format_undefined});
    CHECK(desc.response.code == mtp::ok && rd16(desc.data, 0) == mtp::prop_object_file_name && rd16(desc.data, 2) == 0xFFFF &&
          desc.data[4] == 1);  // settable
}

void source_write_removes_packs_through_the_hook() {
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/src/cnc");
    mkdirs(f.sd_root + "/data/screens/compiled/round-360/cnc");
    put(f.sd_root + "/data/screens/src/cnc/home.yaml", "old");
    put(f.sd_root + "/data/screens/compiled/round-360/cnc/home.scpk", "PACK");
    const auto folder = f.walk("data/screens/src/cnc");
    const std::string text = "new";
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 3, folder, "home.yaml");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &dataset).response.code == mtp::ok);
    std::vector<uint8_t> body(text.begin(), text.end());
    CHECK(f.host.run(mtp::op_send_object, {}, &body).response.code == mtp::ok);
    CHECK(!present(f.sd_root + "/data/screens/compiled/round-360/cnc/home.scpk"));
    CHECK(f.count(ChangeKind::removed, "data/screens/compiled/round-360/cnc/home.scpk") == 1);
}

void send_object_into_compiled_is_allowed_and_invalidates_source_key() {
    // Substitute for the CheckedSet integration (CheckedSet does not exist before Task 4.1): the host may write a
    // pack under compiled/, and the write reaches every ContentFiles listener as an mtp-origin event whose pack path
    // maps back to the source key a checked set would clear.
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/compiled/round-360/cnc");
    const auto folder = f.walk("data/screens/compiled/round-360/cnc");
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 4, folder, "home.scpk");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &dataset).response.code == mtp::ok);
    std::vector<uint8_t> body{'P', 'A', 'C', 'K'};
    CHECK(f.host.run(mtp::op_send_object, {}, &body).response.code == mtp::ok);
    CHECK(get(f.sd_root + "/data/screens/compiled/round-360/cnc/home.scpk") == "PACK");
    CHECK(f.count(ChangeKind::written, "data/screens/compiled/round-360/cnc/home.scpk") == 1);
    const auto key = content_layout::source_stem_for_pack("data/screens/compiled/round-360/cnc/home.scpk");
    CHECK(key && *key == "cnc/home");
}

void checked_set_survives_session_except_touched_files() {
    // Substitute for the CheckedSet test: a listener that keeps a "checked" set and drops exactly the paths named by
    // events. Three files marked, one written over MTP: the other two stay; MTP never emits volume_reset.
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/src/cnc");
    for (const char* name : {"a.yaml", "b.yaml", "c.yaml"}) put(f.sd_root + "/data/screens/src/cnc/" + name, "x");
    std::set<std::string> checked{"data/screens/src/cnc/a.yaml", "data/screens/src/cnc/b.yaml", "data/screens/src/cnc/c.yaml"};
    bool reset = false;
    f.files.subscribe([&](const ChangeEvent& event) {
        if (event.kind == ChangeKind::volume_reset) reset = true;
        checked.erase(event.path.relative);
    });
    const auto folder = f.walk("data/screens/src/cnc");
    CHECK(f.host.run(mtp::op_get_object, {f.walk("data/screens/src/cnc/a.yaml")}).response.code == mtp::ok);
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 2, folder, "b.yaml");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &dataset).response.code == mtp::ok);
    std::vector<uint8_t> body{'y', 'y'};
    CHECK(f.host.run(mtp::op_send_object, {}, &body).response.code == mtp::ok);
    CHECK(f.host.run(mtp::op_close_session).response.code == mtp::ok);
    CHECK(!reset);
    CHECK(checked.size() == 2 && checked.count("data/screens/src/cnc/a.yaml") && checked.count("data/screens/src/cnc/c.yaml"));
}

void listings_filter_without_losing_children_or_neighbors() {
    Fixture f;
    const std::string folder = "directory-with-long-owned-path";
    mkdirs(f.sd_root + "/" + folder + "/nested");
    put(f.sd_root + "/" + folder + "/nested/file", "file");
    put(f.sd_root + "/" + folder + "-other", "neighbor");
    put(f.flash_root + "/" + folder, "flash");
    const auto count = f.host.run(mtp::op_get_num_objects, {mtp::all, mtp::format_undefined, 0});
    CHECK(count.response.code == mtp::ok && count.response.params[0] == 3);
    const auto all = array32(f.host.run(mtp::op_get_object_handles, {mtp::storage_sd, 0, 0}).data);
    CHECK(all.size() == 4);
    if (all.size() != 4) return;
    const auto files = array32(f.host.run(mtp::op_get_object_handles, {mtp::storage_sd, mtp::format_undefined, 0}).data);
    CHECK(files.size() == 2 && files[0] == all[2] && files[1] == all[3]);
    const auto other = f.walk(folder, mtp::storage_flash);
    CHECK(::rename((f.sd_root + "/" + folder).c_str(), (f.sd_root + "/moved").c_str()) == 0);
    for (unsigned i = 0; i < 3; ++i)
        CHECK(f.host.run(mtp::op_get_object_info, {all[i]}).response.code == mtp::invalid_object_handle);
    CHECK(f.host.run(mtp::op_get_object_info, {all[3]}).response.code == mtp::ok);
    CHECK(f.host.run(mtp::op_get_object_info, {other}).response.code == mtp::ok);
}

void download_stops_at_card_change() {
    Fixture f;
    put(f.sd_root + "/large", std::string(32000, 'a'));
    MtpCommand command;
    command.code = mtp::op_get_object;
    command.params[0] = f.walk("large");
    command.param_count = 1;
    CHECK(f.responder.handle(command).phase == MtpPhase::data_to_host);
    uint8_t sample[32];
    CHECK(f.responder.data_out(sample, sizeof sample) == sizeof sample);
    f.files.notify_volume_reset(ContentRoot::sd);
    CHECK(f.responder.data_out(sample, sizeof sample) == 0);
    CHECK(f.responder.finish_data_out().code == mtp::general_error);
}

void overflow_never_reuses_handles_after_lost_changes() {
    Fixture f;
    put(f.sd_root + "/file", "before");
    const auto handle = f.walk("file");
    for (unsigned i = 0; i < 260; ++i) f.files.notify_volume_reset(ContentRoot::flash);
    f.files.notify_volume_reset(ContentRoot::sd);
    CHECK(f.host.run(mtp::op_get_object_info, {handle}).response.code == mtp::invalid_object_handle);
    const auto next = f.walk("file");
    CHECK(next && next != handle);
}

void handles_reset_on_volume_reset() {
    Fixture f;
    put(f.sd_root + "/a.txt", "a");
    const auto a = f.walk("a.txt");
    CHECK(a != 0 && f.responder.handle_count() > 0);
    f.files.notify_volume_reset(ContentRoot::sd);
    const auto events = f.responder.drain_events();
    CHECK(f.responder.handle_count() == 0);
    CHECK(f.host.run(mtp::op_get_object_info, {a}).response.code == mtp::invalid_object_handle);
    bool storage_changed = false;
    for (const auto& event : events)
        if (event.code == mtp::event_storage_info_changed && event.params[0] == mtp::storage_sd) storage_changed = true;
    CHECK(storage_changed);
    // New handles never reuse an old number.
    const auto again = f.walk("a.txt");
    CHECK(again != 0 && again != a);
    // A new session also forgets handles.
    CHECK(f.host.run(mtp::op_close_session).response.code == mtp::ok);
    CHECK(f.host.run(mtp::op_open_session, {2}).response.code == mtp::ok);
    CHECK(f.responder.handle_count() == 0);
}

void device_write_queues_object_added_event_when_session_open() {
    Fixture f;
    mkdirs(f.sd_root + "/data/screens/compiled/round-360/cnc");
    mkdirs(f.sd_root + "/other");
    const auto folder = f.walk("data/screens/compiled/round-360/cnc");
    CHECK(folder != 0);
    f.child(folder, "nothing");  // the host lists the folder
    f.responder.drain_events();
    // The compiler writes a pack into a folder the host has listed: ObjectAdded with a fresh handle.
    CHECK(f.files.write_atomic(ContentPath{ContentRoot::sd, "data/screens/compiled/round-360/cnc/home.scpk"},
                               std::vector<uint8_t>{'P'}, ChangeOrigin::compiler).ok());
    auto events = f.responder.drain_events();
    CHECK(events.size() == 1 && events[0].code == mtp::event_object_added);
    const auto added = events.empty() ? 0 : events[0].params[0];
    CHECK(object_info(f.host.run(mtp::op_get_object_info, {added}).data).name == "home.scpk");
    // Rewriting it: ObjectInfoChanged for the same handle; removing it: ObjectRemoved.
    CHECK(f.files.write_atomic(ContentPath{ContentRoot::sd, "data/screens/compiled/round-360/cnc/home.scpk"},
                               std::vector<uint8_t>{'P', 'P'}, ChangeOrigin::compiler).ok());
    events = f.responder.drain_events();
    CHECK(events.size() == 1 && events[0].code == mtp::event_object_info_changed && events[0].params[0] == added);
    CHECK(f.files.remove(ContentPath{ContentRoot::sd, "data/screens/compiled/round-360/cnc/home.scpk"}, ChangeOrigin::sweeper).ok());
    events = f.responder.drain_events();
    CHECK(events.size() == 1 && events[0].code == mtp::event_object_removed && events[0].params[0] == added);
    // A folder the host never listed produces no event.
    CHECK(f.files.write_atomic(ContentPath{ContentRoot::sd, "other/x.txt"}, std::vector<uint8_t>{'x'}, ChangeOrigin::editor).ok());
    CHECK(f.responder.drain_events().empty());
    // MTP's own writes are not echoed back to the host.
    const auto dataset = object_info_dataset(mtp::storage_sd, mtp::format_undefined, 1, folder, "mine.scpk");
    CHECK(f.host.run(mtp::op_send_object_info, {mtp::storage_sd, folder}, &dataset).response.code == mtp::ok);
    std::vector<uint8_t> body{'M'};
    CHECK(f.host.run(mtp::op_send_object, {}, &body).response.code == mtp::ok);
    CHECK(f.responder.drain_events().empty());
    // No session: no events.
    CHECK(f.host.run(mtp::op_close_session).response.code == mtp::ok);
    CHECK(f.files.write_atomic(ContentPath{ContentRoot::sd, "data/screens/compiled/round-360/cnc/late.scpk"},
                               std::vector<uint8_t>{'L'}, ChangeOrigin::compiler).ok());
    CHECK(f.responder.drain_events().empty());
}

void event_delivery_retries_without_truncating_the_batch() {
    Fixture f;
    for (unsigned i = 0; i < 80; ++i)
        f.files.notify_volume_reset(i % 2 ? ContentRoot::flash : ContentRoot::sd);
    unsigned delivered = 0;
    auto send = [&](const MtpEvent& event) {
        CHECK(event.code == mtp::event_storage_info_changed);
        CHECK(event.params[0] == (delivered % 2 ? mtp::storage_flash : mtp::storage_sd));
        ++delivered;
        return true;
    };
    CHECK(!f.responder.send_next_event([](const MtpEvent&) { return false; }));
    for (unsigned i = 0; i < 80; ++i) CHECK(f.responder.send_next_event(send));
    CHECK(!f.responder.send_next_event(send));
    CHECK(delivered == 80);
    f.files.notify_volume_reset(ContentRoot::sd);
    CHECK(!f.responder.send_next_event([](const MtpEvent&) { return false; }));
    CHECK(f.host.run(mtp::op_close_session).response.code == mtp::ok);
    CHECK(!f.responder.send_next_event(send));
}

void codec_strings() {
    std::vector<uint8_t> out;
    mtp_codec::put_string(out, "");
    CHECK(out.size() == 1 && out[0] == 0);
    out.clear();
    mtp_codec::put_string(out, "h\xC3\xA9\xF0\x9F\x98\x80");  // h, e-acute, U+1F600 (surrogate pair)
    CHECK(out[0] == 5);  // 4 code units + terminator
    size_t offset = 0;
    std::string back;
    CHECK(mtp_codec::get_string(out, offset, back) && back == "h\xC3\xA9\xF0\x9F\x98\x80" && offset == out.size());
    std::vector<uint8_t> truncated{3, 'a', 0};
    offset = 0;
    CHECK(!mtp_codec::get_string(truncated, offset, back));
    CHECK(mtp_codec::date_text(0) == "19700101T000000");
}

// TinyUSB reports OUT data per endpoint transfer (up to 4096 bytes). A final transfer that fills the whole buffer
// is not reported on its own: the driver waits for the host's zero-length packet and reports both together,
// payload_bytes 0, the data still in the buffer and, when it was the first transfer, the header in front of it.
void put_header(std::vector<uint8_t>& buffer, uint32_t length) {
    for (int i = 0; i < 4; ++i) buffer[size_t(i)] = uint8_t(length >> (8 * i));
}
void out_transfer_bookkeeping() {
    std::vector<uint8_t> buffer(4096, 0xAB);
    // A short upload: one headered transfer, 12 + 10 bytes.
    {
        MtpOutTransfer t{10};
        put_header(buffer, 22);
        const auto chunk = t.next(22, buffer.data());
        CHECK(chunk.data == buffer.data() + 12 && chunk.bytes == 10 && chunk.complete && !t.header_mismatch);
    }
    // 4084 bytes: 12 + 4084 fills the buffer exactly; reported only with the zero-length packet (the observed bug).
    {
        MtpOutTransfer t{4084};
        put_header(buffer, 4096);
        const auto chunk = t.next(4096, buffer.data());
        CHECK(chunk.data == buffer.data() + 12 && chunk.bytes == 4084 && chunk.complete && !t.header_mismatch);
    }
    // 8180 bytes: a reported first buffer, then a full second buffer reported with the zero-length packet.
    {
        MtpOutTransfer t{8180};
        put_header(buffer, 8192);
        auto chunk = t.next(4096, buffer.data());
        CHECK(chunk.data == buffer.data() + 12 && chunk.bytes == 4084 && !chunk.complete);
        chunk = t.next(8192, buffer.data());
        CHECK(chunk.data == buffer.data() && chunk.bytes == 4096 && chunk.complete);
    }
    // 5000 bytes: a full first buffer, then a short second one.
    {
        MtpOutTransfer t{5000};
        put_header(buffer, 5012);
        auto chunk = t.next(4096, buffer.data());
        CHECK(chunk.bytes == 4084 && !chunk.complete);
        chunk = t.next(5012, buffer.data());
        CHECK(chunk.data == buffer.data() && chunk.bytes == 916 && chunk.complete);
    }
    // An early zero-length packet ends the phase with nothing new; the size check then fails the upload.
    {
        MtpOutTransfer t{8180};
        put_header(buffer, 8192);
        auto chunk = t.next(4096, buffer.data());
        chunk = t.next(4096, buffer.data());
        CHECK(chunk.bytes == 0 && chunk.complete && t.consumed() == 4084);
    }
    // The host announces another size than SendObjectInfo did.
    {
        MtpOutTransfer t{10};
        put_header(buffer, 112);
        const auto chunk = t.next(112, buffer.data());
        CHECK(t.header_mismatch && chunk.bytes == 10 && chunk.complete);
    }
    // A dataset (size 0: the container header gives it) is bounded by the header length.
    {
        MtpOutTransfer t{0};
        put_header(buffer, 40);
        const auto chunk = t.next(40, buffer.data());
        CHECK(chunk.data == buffer.data() + 12 && chunk.bytes == 28 && chunk.complete && !t.header_mismatch);
    }
    // A host that sends the header as its own short packet: the data follows headerless.
    {
        MtpOutTransfer t{10};
        put_header(buffer, 22);
        auto chunk = t.next(12, buffer.data());
        CHECK(chunk.bytes == 0 && !chunk.complete && t.started() && !t.header_mismatch);
        chunk = t.next(22, buffer.data());
        CHECK(chunk.data == buffer.data() && chunk.bytes == 10 && chunk.complete);
    }
    // A first transfer shorter than the header carries no data and is a mismatch.
    {
        MtpOutTransfer t{10};
        const auto chunk = t.next(8, buffer.data());
        CHECK(chunk.bytes == 0 && t.header_mismatch);
    }
}
} // namespace

int main() {
    out_transfer_bookkeeping();
    codec_strings();
    event_delivery_retries_without_truncating_the_batch();
    device_info_and_storages();
    listing_and_reading();
    send_object_publishes_atomically_and_emits_one_written_event_origin_mtp();
    cancelled_send_object_publishes_nothing();
    folders_create_and_delete_folder_emits_directory_removed();
    rename_via_object_filename_emits_rename_pair();
    source_write_removes_packs_through_the_hook();
    send_object_into_compiled_is_allowed_and_invalidates_source_key();
    checked_set_survives_session_except_touched_files();
    handles_reset_on_volume_reset();
    listings_filter_without_losing_children_or_neighbors();
    download_stops_at_card_change();
    overflow_never_reuses_handles_after_lost_changes();
    device_write_queues_object_added_event_when_session_open();
    if (failures) {
        std::cerr << failures << " mtp-responder check(s) failed\n";
        return 1;
    }
    std::cout << "mtp-responder: all checks passed\n";
    return 0;
}
