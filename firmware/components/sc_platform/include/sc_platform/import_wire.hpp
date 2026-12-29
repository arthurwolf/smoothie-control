#pragma once
#include "sd_font_descriptor.hpp"
#include "transfer_base64.hpp"
#include <charconv>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>
#include <utility>

namespace smoothie_control::platform {
// Pure decoding only: accepting a request here never authorizes storage writes.
struct ImportWireRequest {
    std::string operation, folder, payload;  // folder: begin only (interface folder name or "shared")
    uint64_t transfer = 0, sequence = 0, offset = 0, length = 0;
    FontImportDescriptor font;
    bool last = false;
};
inline bool import_wire_number(const std::string& text, uint64_t& value, bool nonzero = false) {
    if (text.empty()) return false;
    auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size() && (!nonzero || value);
}
inline bool import_wire_payload(const std::string& text, std::string& result) {
    if (text.empty() || text.size() > 144 || text.size() % 2) return false;
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    result.clear();
    result.reserve(text.size() / 2);
    for (size_t i = 0; i < text.size(); i += 2) {
        int high = nibble(text[i]), low = nibble(text[i + 1]);
        if (high < 0 || low < 0) return false;
        result.push_back(static_cast<char>((high << 4) | low));
    }
    return true;
}
// Only folder and path fragments negotiate the denser encoding. A 144-character
// payload carries 108 bytes and leaves room for the marker and all request IDs.
inline bool import_folder_payload(const std::string& text, std::string& result) {
    if (text.empty() || text.front() != '@') return import_wire_payload(text, result);
    return text.size() > 1 && text.size() <= 145 &&
           decode_transfer_base64(std::string_view(text).substr(1), result);
}
inline bool parse_import_wire(const std::vector<std::string>& args, ImportWireRequest& output) {
    ImportWireRequest request;
    if (args.size() < 3 || args[1] != "sd-import") return false;
    request.operation = args[2];
    if ((request.operation == "enable" || request.operation == "state") && args.size() == 3) { output = request; return true; }
    if (args.size() < 5 || !import_wire_number(args[3], request.transfer, true) ||
        !import_wire_number(args[4], request.sequence, true)) return false;
    if ((request.operation == "publish" || request.operation == "abort" || request.operation == "status" || request.operation == "ack") && args.size() == 5) {
        output = request; return true;
    }
    if (request.operation == "font-begin" && args.size() == 9) {
        uint64_t size=0;
        if (!import_wire_number(args[5],size,true) || size>std::numeric_limits<unsigned>::max() ||
            !import_wire_number(args[6],request.font.length,true)) return false;
        request.font.size=static_cast<unsigned>(size);
        request.font.sha256=args[7];
        request.font.staging_id=args[8];
        if (!valid_font_import_descriptor(request.font)) return false;
    } else if (request.operation == "font-chunk" && args.size() == 7) {
        if (!import_wire_number(args[5],request.offset) || !import_wire_payload(args[6],request.payload)) return false;
    } else if (request.operation == "begin" && args.size() == 7) {
        // Folder grammar = interface id grammar ([a-z][a-z0-9_-]{0,47}); "shared" is the shared library.
        request.folder = args[5];
        if (request.folder.empty() || request.folder.size() > 48 || request.folder[0] < 'a' || request.folder[0] > 'z' ||
            !import_wire_number(args[6], request.length, true)) return false;
        for (char c : request.folder)
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return false;
    } else if (request.operation == "path-begin" && args.size() == 6) {
        if (!import_wire_number(args[5], request.length, true) || request.length > 512) return false;
    } else if (request.operation == "path-fragment" && args.size() == 7) {
        if (!import_wire_number(args[5], request.offset) || !import_folder_payload(args[6], request.payload)) return false;
    } else if (request.operation == "chunk" && args.size() == 8) {
        if (!import_wire_number(args[5], request.offset) || (args[6] != "0" && args[6] != "1")) return false;
        request.last = args[6] == "1";
        if (args[7] == "-") { if (!request.last) return false; }
        else if (!import_folder_payload(args[7], request.payload)) return false;
    } else return false;
    output = std::move(request);
    return true;
}
}
