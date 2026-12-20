// "fs ota PATH SHA256" over the debug console: stage a firmware image stored on the SD card into the inactive
// OTA slot (through the same FirmwareUpdate pipeline as network updates), select it for the next boot, and
// reboot on request. The copy runs on the storage worker so the scheduler and the console keep responding;
// "fs ota-status" reports progress. The new image still has to confirm itself (SDK rollback) after boot.
#include "composition.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/local_firmware_trust.hpp"
#include "sc_platform/system_files.hpp"
#include <esp_log.h>
#include <esp_system.h>
#include <sys/stat.h>

namespace smoothie_control::platform {
namespace {
constexpr size_t ota_block = 4096;
constexpr int64_t ota_deadline_ms = 300000;
}

void Application::sd_ota_status(const std::string &text) {
    std::lock_guard<std::mutex> lock(sd_ota_mutex_);
    sd_ota_status_ = text;
}

#if CONFIG_SC_SCREEN_COMPILER_WASM
// Plan Task 6.7: before the staged image is selected, the SD card must hold the screen compiler module it pins
// (marker in the image, system_files.hpp). Only firmware built with the Wasm compiler installs it (flash budget). The update bundle carries it beside the image: IMAGE_DIR/screen-compiler-v1.wasm.
Status Application::install_update_system_files(const std::string &image_path, const Operation *operation) {
    CompilerMarkerScanner scanner;
    if (auto s = firmware_.read_staged([&](const uint8_t *bytes, size_t size) { scanner.feed(bytes, size); }, operation); !s.ok())
        return s;
    if (!scanner.found()) return {};  // the new image compiles screens natively
    if (!files_) return Status::failure("storage_unavailable", "Content files are not available");
    const auto requirement = *scanner.found();
    sd_ota_status("installing " + requirement.relative());
    std::optional<ContentPath> bundle;
    const auto slash = image_path.rfind('/');
    const auto folder = slash == std::string::npos ? std::string() : image_path.substr(0, slash);
    const auto relative = (folder.empty() || folder == "/" ? std::string() : folder.substr(folder[0] == '/' ? 1 : 0) + "/") +
                          "screen-compiler-v" + std::to_string(requirement.abi) + ".wasm";
    if (check_content_relative(relative).ok()) bundle = ContentPath{ContentRoot::sd, relative};
    const auto installed = install_system_files(*files_, requirement, bundle);
    if (!installed.ok) return Status::failure(installed.error.code, installed.error.message);
    ESP_LOGI("sc_ota", "Screen compiler %s %s", requirement.relative().c_str(), installed.value.installed ? "installed" : "already present");
    return {};
}

#endif
std::string Application::sd_ota_command(const std::vector<std::string> &request) {
    if (request.size() < 3) return {};
    const std::vector<std::string> args(request.begin() + 1, request.end());
    if (args.size() < 2 || args[0] != "fs" || (args[1].compare(0, 3, "ota") != 0 && args[1] != "reboot"))
        return {};
    if (args[1] == "ota-status") {
        std::lock_guard<std::mutex> lock(sd_ota_mutex_);
        const auto state = firmware_.state();
        return "OK " + sd_ota_status_ + " fw_state=" + std::to_string(int(state)) +
               (state == FirmwareState::reboot_pending ? " can_reboot=1" : " can_reboot=0");
    }
    if ((args[1] == "reboot" && args.size() == 2) || args[1] == "ota-reboot") {
        if (args[1] == "ota-reboot" && firmware_.state() != FirmwareState::reboot_pending)
            return "ERR firmware_not_selected";
#if CONFIG_SC_USB_COMPOSITE
        if (!debug_command_from_web())
            return debug_schedule_normal_restart() ? "OK rebooting" : "ERR restart_busy";
#endif
        if (xTaskCreate([](void *) { vTaskDelay(pdMS_TO_TICKS(500)); esp_restart(); }, "sd_reboot", 2048, nullptr, 5, nullptr) != pdPASS)
            return "ERR restart_unavailable";
        return "OK rebooting";
    }
    if (args[1] != "ota" || args.size() != 4 || !SdShell::valid_path(args[2]) || args[3].size() != 64 ||
        args[3].find_first_not_of("0123456789abcdef") != std::string::npos)
        return "ERR syntax";
    if (sd_ota_running_.exchange(true))
        return "ERR busy";
    const auto path = args[2], digest = args[3];
    auto op = std::make_shared<Operation>(OperationId{}, now_ms() + ota_deadline_ms);
    sd_ota_status("starting");
    const auto fail = [this](const std::string &why) {
        firmware_.abort();
        sd_ota_status("failed " + why);
        sd_ota_running_.store(false);
    };
    if (!storage_work(op, [this, op, path, digest, fail] {
            if (!sd_ota_trust_) sd_ota_trust_ = std::make_unique<LocalDigestTrust>();
            firmware_.trust(sd_ota_trust_.get());
            auto status = store_.with_writable_sd([&](const std::string &root, uint64_t) -> Status {
                const auto full = root + path;
                struct stat st {};
                if (stat(full.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return {"storage_path_missing", "image missing"};
                auto begin = firmware_.begin(uint64_t(st.st_size), digest, true);
                if (!begin.ok()) return begin;
                FILE *f = fopen(full.c_str(), "rb");
                if (!f) { firmware_.abort(); return {"storage_read_failed", "open"}; }
                std::vector<uint8_t> block(ota_block);
                uint64_t done = 0, last_report = 0;
                while (done < uint64_t(st.st_size)) {
                    const auto n = fread(block.data(), 1, block.size(), f);
                    if (n == 0) { fclose(f); firmware_.abort(); return {"storage_read_failed", "short read"}; }
                    const auto w = firmware_.write(block.data(), n);
                    if (!w.ok()) { fclose(f); return w; }
                    done += n;
                    if (done - last_report >= 262144) { last_report = done; sd_ota_status("copying " + std::to_string(done) + "/" + std::to_string(uint64_t(st.st_size))); }
                    if (op->cancelled() || op->expired()) { fclose(f); firmware_.abort(); return {"cancelled", "deadline"}; }
                }
                fclose(f);
                sd_ota_status("verifying");
                return firmware_.finish(op.get());
            });
#if CONFIG_SC_SCREEN_COMPILER_WASM
            if (status.ok()) status = install_update_system_files(path, op.get());
#endif
            if (status.ok()) {
                sd_ota_status("selecting");
                status = firmware_.activate(true, op.get());
            }
            if (!status.ok()) { ESP_LOGW("sc_ota", "SD firmware update failed: %s", status.code.c_str()); fail(status.code + ": " + status.message); return; }
            sd_ota_status("ready reboot_pending");
            sd_ota_running_.store(false);
        }, [this] { sd_ota_status("failed resource_limit"); sd_ota_running_.store(false); })) {
        sd_ota_running_.store(false);
        return "ERR busy";
    }
    return "OK started";
}
}
