#pragma once

#include "pi_record_write.hpp"
#include <fstream>
#include <map>
#include <string>

namespace smoothie_control::linux_host {

// Keep ALSA device strings host-owned. A screen selects a key observed on
// this machine. Card numbers can change across USB removal and reboot.
class PiAudioOutput {
    std::string state_, proc_;
    static constexpr auto filename = "audio-output";
    using Object = JsonValue::Object;
    using Devices = std::map<std::string, std::string>;

    static bool number(const std::string& value) {
        return !value.empty() && value.size() <= 3 &&
               value.find_first_not_of("0123456789") == std::string::npos;
    }

    static bool valid_key(const std::string& key) {
        if (key == "default") return true;
        const auto colon = key.find(':');
        return colon > 0 && colon <= 15 && number(key.substr(colon + 1)) &&
            key.substr(0, colon).find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") ==
                std::string::npos;
    }

    Devices devices() const {
        Devices found{{"default", "System default"}};
        std::ifstream pcm(proc_ + "/pcm");
        std::string line;
        while (found.size() < 32 && std::getline(pcm, line)) {
            const auto dash = line.find('-'), colon = line.find(':');
            if (dash == std::string::npos || colon == std::string::npos || colon <= dash ||
                line.find(": playback ") == std::string::npos) continue;
            const auto card = line.substr(0, dash), device = line.substr(dash + 1, colon - dash - 1);
            if (!number(card) || !number(device)) continue;
            std::ifstream id(proc_ + "/card" + std::to_string(std::stoi(card)) + "/id");
            std::string name;
            if (!std::getline(id, name)) continue;
            const auto index = std::to_string(std::stoi(device));
            const auto key = name + ":" + index;
            if (valid_key(key)) found.emplace(key, name + " · device " + index);
        }
        return found;
    }

    static std::string read(const PiRecordDirectory& directory) {
        std::optional<Bytes> data;
        if (!directory.read(filename, data)) return {};
        if (!data) return "default";
        const std::string record(data->begin(), data->end());
        if (record.size() < 5 || record.compare(0, 3, "v1 ") || record.back() != '\n') return {};
        const auto key = record.substr(3, record.size() - 4);
        return valid_key(key) ? key : std::string{};
    }

public:
    explicit PiAudioOutput(std::string state, std::string proc = "/proc/asound")
        : state_(std::move(state)), proc_(std::move(proc)) {}

    // Called on the playback worker. Missing explicit selections never
    // redirect sound to another output.
    std::string playback_device() const {
        const auto key = read(PiRecordDirectory(state_));
        if (key == "default") return key;
        if (key.empty() || !devices().count(key)) return {};
        const auto split = key.find(':');
        return "plughw:CARD=" + key.substr(0, split) + ",DEV=" + key.substr(split + 1);
    }

    Object inspect(std::optional<std::string> requested = {}) const {
        PiRecordDirectory directory(state_);
        const auto outputs = devices();
        JsonValue::Array choices;
        for (const auto& [key, label] : outputs)
            choices.emplace_back(Object{{"key", key}, {"text", label}});
        Object report{{"choices", std::move(choices)}};
        auto finish = [&](const std::string& status) {
            report["status"] = status;
            return std::move(report);
        };
        if (requested && !directory.lock()) return finish("Settings busy. Refresh and retry.");
        auto key = read(directory);
        if (key.empty()) return finish("Audio setting unreadable. File preserved.");
        if (requested) {
            if (!outputs.count(*requested)) return finish("Output no longer listed. Refresh and retry.");
            const std::string document = "v1 " + *requested + "\n";
            const auto result = publish_pi_record(directory.fd(), filename, Bytes(document.begin(), document.end()));
            if (result == Publication::failed) return finish("Could not save audio output.");
            key = read(directory);
            if (result != Publication::durable || key != *requested)
                return finish("Save unconfirmed. Refresh and check the output.");
        }
        const auto selected = outputs.find(key);
        return finish(selected == outputs.end() ? "Saved output unavailable: " + key : "Saved: " + selected->second);
    }
};

} // namespace smoothie_control::linux_host
