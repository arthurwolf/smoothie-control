#pragma once

#include <smoothie_control/contracts.hpp>
#include <smoothie_control/plugin_abi.hpp>
#include <algorithm>
#include <cerrno>
#include <sys/socket.h>

namespace smoothie_control::linux_host::guest {

inline constexpr char reference_digest[] =
    "14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442";

// One connected SOCK_SEQPACKET pair per child. A packet starts with six
// big-endian u32 values in this order: protocol, kind, service session,
// wire call number, guest request number, payload bytes. No native structs
// or pointers cross the socket. The service call key stays in Process.
//
// The parent sends load(1), initialize(2), then events and a final shutdown.
// Only one call is outstanding. Each accepted scene request carries that
// call number plus a separate positive guest request number. Its eventual
// response arrives as an event on a later call. A completed or failed reply
// ends the call. Failed replies, lost framing and timeouts retire the child.
enum class Kind : U32 { load = 1, initialize, event, shutdown, request, completed, failed };
struct Message {
    Kind kind{};
    RequestKey call{};
    U32 operation = 0;
    Bytes payload;
};

constexpr std::size_t header = 24;
constexpr std::size_t limit = plugin_abi::max_json;
constexpr U32 protocol = 0x53435001; // SCP version 1

inline bool valid(const Message& m) {
    if (!m.call.session_id || !m.call.request_id || m.payload.size() > limit) return false;
    if ((m.kind == Kind::request) != (m.operation != 0)) return false;
    switch (m.kind) {
    case Kind::shutdown:
    case Kind::completed: return m.payload.empty();
    case Kind::failed:
        return !m.payload.empty() && m.payload.size() <= 128 &&
            std::all_of(m.payload.begin(), m.payload.end(), [](std::uint8_t c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
            });
    case Kind::load: return m.call.request_id == 1 && m.payload.size() >= 8;
    case Kind::initialize: return m.call.request_id == 2 && !m.payload.empty();
    case Kind::event: return m.call.request_id > 2 && !m.payload.empty();
    case Kind::request: return m.call.request_id >= 2 && m.operation <= 0x7fffffffu && !m.payload.empty();
    }
    return false;
}

inline bool write_message(int socket, const Message& m, int flags = 0) {
    if (!valid(m)) return false;
    Bytes packet;
    packet.reserve(header + m.payload.size());
    for (U32 value : {protocol, U32(m.kind), m.call.session_id, m.call.request_id,
                      m.operation, U32(m.payload.size())}) {
        for (unsigned shift : {24u, 16u, 8u, 0u}) packet.push_back(std::uint8_t(value >> shift));
    }
    packet.insert(packet.end(), m.payload.begin(), m.payload.end());
    ssize_t sent;
    do { sent = ::send(socket, packet.data(), packet.size(), MSG_NOSIGNAL | flags); } while (sent < 0 && errno == EINTR);
    return sent == static_cast<ssize_t>(packet.size());
}

inline std::optional<Message> read_message(int socket, int flags = 0) {
    Bytes packet(header + limit);
    ssize_t size;
    do { size = ::recv(socket, packet.data(), packet.size(), MSG_TRUNC | flags); } while (size < 0 && errno == EINTR);
    if (size < ssize_t(header) || size > ssize_t(packet.size())) return {};
    auto word = [&](std::size_t at) {
        return U32(packet[at]) << 24 | U32(packet[at+1]) << 16 | U32(packet[at+2]) << 8 | U32(packet[at+3]);
    };
    if (word(0) != protocol || word(20) != std::size_t(size) - header) return {};
    Message message{Kind(word(4)), {word(8), word(12)}, word(16), Bytes(packet.begin()+header, packet.begin()+size)};
    if (!valid(message)) return {};
    return message;
}

} // namespace smoothie_control::linux_host::guest
