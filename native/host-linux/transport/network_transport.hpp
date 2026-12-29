// Linux HTTP and V2 WebSocket transport for the machine service (plain TCP; https/wss report transport_unsupported).
// Same events as the ESP32 Transport. HTTP is one connection per request, no redirects; WebSocket sends whole
// frames and delivers complete (reassembled) messages. The host calls poll() for WebSocket reads.
#pragma once
#include <smoothie_control/contracts.hpp>
#include <functional>
#include <string>
namespace smoothie_control::linux_host {
using NetworkSink = std::function<bool(MachineEvent)>;
enum class WebsocketFrameType { text, binary };
struct ParsedUrl { std::string host, path; unsigned port = 0; };
/// scheme must be "http" or "ws"; returns false (and a code in error) for https/wss, userinfo, control bytes or a bad port.
bool parse_url(const std::string& url, const std::string& scheme, ParsedUrl& out, std::string& error);
/// RFC 6455 section 4.2.2: base64(SHA-1(key + GUID)).
std::string websocket_accept(const std::string& key);
class NetworkTransport {
    NetworkSink sink_;
    TransportLimits limits_;
    std::function<bool()> stopping_;
    TransportConfig config_;
    RequestKey key_{};
    bool open_ = false;
    int ws_fd_ = -1;
    Bytes rx_, message_;
    bool fragmented_ = false, binary_ = false;
    void emit(std::variant<TransportOpened, TransportData, TransportWriteCompleted, TransportResponseEvent, TransportClosed, TransportError> event);
    void fail(RequestKey key, const char* code, const std::string& message, DeliveryState delivery);
    void ws_close(bool send_close_frame);
    bool ws_send_frame(unsigned opcode, const std::uint8_t* data, std::size_t size);
public:
    // Invoked on the I/O thread only, never on a resolver thread.
    NetworkTransport(NetworkSink sink, TransportLimits limits, std::function<bool()> stopping = {})
        : sink_(std::move(sink)), limits_(limits), stopping_(std::move(stopping)) {}
    ~NetworkTransport() { ws_close(false); }
    NetworkTransport(const NetworkTransport&) = delete;
    NetworkTransport& operator=(const NetworkTransport&) = delete;
    /// http kind: records the base URL (no socket). websocket kind: connects and completes the handshake before TransportOpened.
    void open(const OpenTransport&);
    void http(const HttpRequest&);
    void websocket_send(const WebsocketSend&, WebsocketFrameType type = WebsocketFrameType::text);
    void close(const CloseTransport&);
    void poll();
    bool is_open() const { return open_; }
};
}
