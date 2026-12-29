#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <initializer_list>
#include <vector>

namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes, size_t count);

// Fingerprints are computed by the device, never accepted from the sender.
// Framed lengths distinguish arbitrary binary field boundaries, including NUL.
template<class Fields>
inline std::string import_mutation_fingerprint(std::string_view operation, const Fields& fields) {
    if (operation.empty() || operation.size()>32 || fields.size()>8) return {};
    size_t total=operation.size();
    for (const auto& field:fields) {
        if (field.size()>2048-total) return {};
        total+=field.size();
    }
    std::vector<uint8_t> encoded;
    encoded.reserve(20+total+4*fields.size());  // two length words and the 12-byte domain tag
    const auto append=[&encoded](std::string_view value) {
        const auto n=static_cast<uint32_t>(value.size());
        encoded.push_back(uint8_t(n>>24)); encoded.push_back(uint8_t(n>>16));
        encoded.push_back(uint8_t(n>>8)); encoded.push_back(uint8_t(n));
        if (!value.empty()) encoded.insert(encoded.end(),value.begin(),value.end());
    };
    append("sc-import-v1"); append(operation);
    for (const auto& field:fields) append(field);
    return sha256_hex(encoded.data(),encoded.size());
}

// Temporary strings from to_string live until the call returns. No payload or
// descriptor copies are needed to build an owning vector of fields.
inline std::string import_mutation_fingerprint(std::string_view operation,
                                               std::initializer_list<std::string_view> fields) {
    return import_mutation_fingerprint<std::initializer_list<std::string_view>>(operation, fields);
}
}
