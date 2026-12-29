// Host tests for Volume (plan Task 1.3): mount generation, ContentFiles hooks, root files.
#include "sc_platform/storage.hpp"
#include "sc_platform/content_files.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unistd.h>

using namespace smoothie_control::platform;
namespace fs = std::filesystem;
static unsigned checks = 0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){ready_=false;return {};}
Status SdSelect::initialize(){return {};}
Status SdSelect::shutdown(){return {};}
esp_err_t SdSelect::transaction(int,sdmmc_command_t*){return ESP_OK;}
}
namespace {
fs::path fresh(const char* name) {
    auto path = fs::temp_directory_path() / (std::string("volume-test-") + name + "-" + std::to_string(::getpid()));
    fs::remove_all(path);
    fs::create_directories(path);
    return path;
}
BoardProfile sd_profile() { BoardProfile profile; profile.sd = Presence::present; profile.sd_cs = {7}; return profile; }

void mount_bumps_generation() {
    const auto directory = fresh("mount");
    Board board(sd_profile()); CHECK(board.initialize(true).ok());
    Volume volume(board, directory.string());
    auto files = make_content_files(volume);
    unsigned resets = 0;
    files->subscribe([&](const ChangeEvent& event) { if (event.kind == ChangeKind::volume_reset) ++resets; });
    const auto before = volume.identity();
    CHECK(volume.mount().ok());
    CHECK(volume.identity() > before);
    CHECK(resets == 1);
    CHECK(files->generation(ContentRoot::sd) == 1);
    CHECK(volume.mount_path() == directory.string());
    uint32_t serial = 0;
    CHECK(files->volume_serial(ContentRoot::sd, serial).ok());
    // Writes go through ContentFiles against the mounted root.
    CHECK(files->make_directories(ContentPath{ContentRoot::sd, "data/system"}, ChangeOrigin::config).ok());
    CHECK(files->write_atomic(ContentPath{ContentRoot::sd, "data/system/x.yaml"}, std::vector<uint8_t>{'a'}, ChangeOrigin::config).ok());
    CHECK(fs::exists(directory / "data/system/x.yaml"));
    // No interface-flash partition mounted on this host volume: the flash root is refused.
    CHECK(files->write_atomic(ContentPath{ContentRoot::flash, "x"}, std::vector<uint8_t>{'a'}, ChangeOrigin::config).code == "content_root_unavailable");
    CHECK(volume.unmount().ok());
    CHECK(resets == 2);
    // Unmounted: ContentFiles refuses instead of writing to the bare mount point.
    CHECK(files->write_atomic(ContentPath{ContentRoot::sd, "data/system/y.yaml"}, std::vector<uint8_t>{'b'}, ChangeOrigin::config).code == "storage_unavailable");
    CHECK(!fs::exists(directory / "data/system/y.yaml"));
    volume.removed();
    CHECK(resets == 3);
    fs::remove_all(directory);
}

void unmount_with_open_session_refuses() {
    const auto directory = fresh("busy");
    Board board(sd_profile()); CHECK(board.initialize(true).ok());
    Volume volume(board, directory.string());
    auto files = make_content_files(volume);
    CHECK(volume.mount().ok());
    {
        ContentWriteSession session;
        CHECK(files->begin_write(ContentPath{ContentRoot::sd, "a.bin"}, 1, ChangeOrigin::mtp, session).ok());
        CHECK(volume.unmount().code == "storage_busy");
        CHECK(volume.state() == StorageState::ready);
    }
    CHECK(volume.unmount().ok());
    fs::remove_all(directory);
}

void session_commits_through_volume_and_dies_on_remount() {
    const auto directory = fresh("session");
    Board board(sd_profile()); CHECK(board.initialize(true).ok());
    Volume volume(board, directory.string());
    auto files = make_content_files(volume);
    CHECK(volume.mount().ok());
    {
        // Streaming write through the volume guard (no nested lock on commit).
        ContentWriteSession session;
        CHECK(files->begin_write(ContentPath{ContentRoot::sd, "w.bin"}, 3, ChangeOrigin::mtp, session).ok());
        const uint8_t data[] = {'x', 'y', 'z'};
        CHECK(session.append(data, 3).ok());
        CHECK(session.commit().ok());
        std::vector<uint8_t> back;
        CHECK(files->read(ContentPath{ContentRoot::sd, "w.bin"}, 16, back).ok() && back.size() == 3);
    }
    {
        ContentWriteSession session;
        CHECK(files->begin_write(ContentPath{ContentRoot::sd, "late.bin"}, ContentWriteSession::kUnknownSize, ChangeOrigin::mtp, session).ok());
        // Removal alone invalidates the session (generation bump); a remount needs an explicit unmount
        // first, which an open session refuses (storage_busy), so the session dies before any remount.
        volume.removed();
        const uint8_t data[] = {'q'};
        // Refused by the access guard (card gone) or the generation check (card replaced).
        const auto appended = session.append(data, 1);
        CHECK(appended.code == "content_volume_changed" || appended.code == "storage_unavailable");
        CHECK(!session.commit().ok());
        CHECK(!fs::exists(directory / "late.bin"));
    }
    CHECK(volume.unmount().ok());
    fs::remove_all(directory);
}

void root_file_read_falls_back_to_tmp() {
    const auto directory = fresh("root");
    Board board(sd_profile()); CHECK(board.initialize(true).ok());
    Volume volume(board, directory.string());
    CHECK(volume.mount().ok());
    std::ofstream(directory / "settings.yaml.tmp") << "pending";
    std::vector<uint8_t> out;
    bool fallback = false;
    CHECK(volume.read_root_file("settings.yaml", 100, out, &fallback).ok());
    CHECK(fallback && std::string(out.begin(), out.end()) == "pending");
    std::ofstream(directory / "settings.yaml") << "main";
    CHECK(volume.read_root_file("settings.yaml", 100, out, &fallback).ok());
    CHECK(!fallback && std::string(out.begin(), out.end()) == "main");
    CHECK(volume.read_root_file("../x", 100, out).code == "storage_path_invalid");
    CHECK(volume.unmount().ok());
    fs::remove_all(directory);
}
} // namespace

int main() {
    mount_bumps_generation();
    unmount_with_open_session_refuses();
    session_commits_through_volume_and_dies_on_remount();
    root_file_read_falls_back_to_tmp();
    std::cout << "volume: " << checks << " checks passed\n";
}
