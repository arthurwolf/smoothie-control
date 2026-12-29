#pragma once
// MTP (Media Transfer Protocol) responder over ContentFiles: the protocol logic of USB file access on the boards with
// native USB (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.10, Task 7.2). Pure C++ without TinyUSB
// types, so the host suite drives it directly; firmware/components/sc_platform/system/usb_device.cpp moves the bytes.
//
// One transaction = handle(command) -> optional data phase -> response:
//   phase response        : the reply carries the response.
//   phase data_to_host    : call data_out() until data_length bytes were produced, then finish_data_out().
//   phase data_from_host  : call data_in() with every payload byte the host sends, then finish_data_in().
// cancel() aborts the current transaction (nothing half-written is ever published: uploads stream into a
// ContentWriteSession that is committed only after the last byte). Data phases carry payload only; the 12-byte USB
// container header belongs to the transport.
//
// Every mutation goes through ContentFiles with origin `mtp`, so the write hook (packs removed before their source
// changes) and the ChangeEvents apply exactly as for the editor or the shell. Changes made by anything else (editor,
// compiler, sweeper) are turned into MTP events (ObjectAdded / ObjectRemoved / ObjectInfoChanged) while a session is
// open; drain_events() returns them. Object handles are assigned lazily per directory listing, never reused within one
// responder (a stale host handle can never name another file), and forgotten on session open and volume reset.
#include "sc_platform/content_files.hpp"
#include <array>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <unordered_map>

namespace smoothie_control::platform {

namespace mtp {
// Operation, response, event, format and property codes (PIMA 15740 / MTP 1.1).
enum : uint16_t {
    op_get_device_info = 0x1001, op_open_session = 0x1002, op_close_session = 0x1003, op_get_storage_ids = 0x1004,
    op_get_storage_info = 0x1005, op_get_num_objects = 0x1006, op_get_object_handles = 0x1007,
    op_get_object_info = 0x1008, op_get_object = 0x1009, op_delete_object = 0x100B, op_send_object_info = 0x100C,
    op_send_object = 0x100D, op_get_device_prop_desc = 0x1014, op_get_device_prop_value = 0x1015,
    op_move_object = 0x1019, op_get_partial_object = 0x101B, op_get_object_props_supported = 0x9801,
    op_get_object_prop_desc = 0x9802, op_get_object_prop_value = 0x9803, op_set_object_prop_value = 0x9804,
};
enum : uint16_t {
    ok = 0x2001, general_error = 0x2002, session_not_open = 0x2003, operation_not_supported = 0x2005,
    parameter_not_supported = 0x2006, incomplete_transfer = 0x2007, invalid_storage_id = 0x2008,
    invalid_object_handle = 0x2009, device_prop_not_supported = 0x200A, store_full = 0x200C,
    access_denied = 0x200F, partial_deletion = 0x2012, store_not_available = 0x2013,
    no_valid_object_info = 0x2015, device_busy = 0x2019, invalid_parent_object = 0x201A, invalid_parameter = 0x201D,
    session_already_open = 0x201E, transaction_cancelled = 0x201F, invalid_object_prop_code = 0xA801,
    invalid_object_prop_value = 0xA803, object_too_large = 0xA809,
};
enum : uint16_t {
    event_object_added = 0x4002, event_object_removed = 0x4003, event_object_info_changed = 0x4007,
    event_storage_info_changed = 0x400C,
};
enum : uint16_t { format_undefined = 0x3000, format_association = 0x3001 };
enum : uint16_t {
    prop_storage_id = 0xDC01, prop_object_format = 0xDC02, prop_object_size = 0xDC04, prop_object_file_name = 0xDC07,
    prop_date_modified = 0xDC09, prop_parent_object = 0xDC0B, device_prop_friendly_name = 0xD402,
};
inline constexpr uint32_t storage_sd = 0x00010001u;
inline constexpr uint32_t storage_flash = 0x00020001u;
inline constexpr uint32_t all = 0xFFFFFFFFu;
inline constexpr size_t max_handles = 8192;
} // namespace mtp

struct MtpCommand {
    uint16_t code = 0;
    uint32_t transaction_id = 0;
    std::array<uint32_t, 5> params{};
    uint8_t param_count = 0;
};
struct MtpResponse {
    uint16_t code = mtp::ok;
    std::array<uint32_t, 5> params{};
    uint8_t param_count = 0;
};
enum class MtpPhase : uint8_t { response, data_to_host, data_from_host };
struct MtpReply {
    MtpPhase phase = MtpPhase::response;
    // data_to_host: exact payload bytes data_out() will produce. data_from_host: payload bytes the host announced
    // (SendObject), which ends the USB data phase; 0 = one dataset transfer (ObjectInfo, property value, refusals).
    uint64_t data_length = 0;
    MtpResponse response;      // phase response only
};
struct MtpEvent {
    uint16_t code = 0;
    std::array<uint32_t, 3> params{};
    uint8_t param_count = 0;
};
struct MtpIdentity {
    std::string manufacturer = "Smoothieware";
    std::string model = "Smoothie Control";
    std::string version;
    std::string serial;
};
// Volume facts the responder cannot learn from ContentFiles: which roots are mounted and their space.
struct MtpVolumes {
    std::function<bool(ContentRoot)> available;
    std::function<bool(ContentRoot, uint64_t& total, uint64_t& free)> space;
};

class MtpResponder {
public:
    MtpResponder(ContentFiles& files, MtpVolumes volumes, MtpIdentity identity = {});
    ~MtpResponder();
    MtpResponder(const MtpResponder&) = delete;
    MtpResponder& operator=(const MtpResponder&) = delete;

    MtpReply handle(const MtpCommand& command);
    // Host-to-device payload; a failed write is remembered and reported by finish_data_in().
    void data_in(const uint8_t* bytes, size_t count);
    MtpResponse finish_data_in();
    // Device-to-host payload: writes up to max bytes, returns the count (0 only when nothing is left or reading failed;
    // a read failure turns the response into general_error and the transport pads the rest of the declared length).
    size_t data_out(uint8_t* destination, size_t max);
    MtpResponse finish_data_out();
    // Host Cancel / device reset / USB reset: abandons the transaction; an unfinished upload publishes nothing.
    void cancel();
    // Bus reset or USB stack stop: also closes the session.
    void reset();
    // Events for changes made by anything other than MTP itself, only while a session is open.
    std::vector<MtpEvent> drain_events();
    // Transport thread only. Keep the oldest event queued while the USB
    // endpoint is busy. Session close and reset discard all undelivered events.
    template <class Send>
    bool send_next_event(Send send) {
        if (out_events_.empty()) drain_events_into_pending();
        if (out_events_.empty() || !send(out_events_.front())) return false;
        out_events_.pop_front();
        return true;
    }

    bool session_open() const { return session_id_ != 0; }
    uint32_t session_id() const { return session_id_; }
    size_t handle_count() const { return objects_.size(); }
    // One-line state for the debug console `storage` reply.
    std::string status() const;

private:
    struct Object { ContentPath path; uint32_t parent = 0; bool directory = false; };
    enum class Pending : uint8_t { none, buffer_out, file_out, object_info_in, object_in, prop_value_in };

    ContentFiles& files_;
    MtpVolumes volumes_;
    MtpIdentity identity_;
    ContentFiles::ListenerId listener_ = 0;

    uint32_t session_id_ = 0;
    uint32_t next_handle_ = 1;
    std::unordered_map<uint32_t, Object> objects_;
    std::map<std::pair<ContentRoot, std::string>, uint32_t> by_path_;
    std::set<std::pair<ContentRoot, std::string>> listed_;  // directories whose children the host has seen

    // Current transaction.
    Pending pending_ = Pending::none;
    MtpResponse pending_response_;
    std::vector<uint8_t> buffer_;  // outgoing dataset or incoming small dataset
    size_t buffer_offset_ = 0;
    ContentPath file_path_;        // GetObject / GetPartialObject source
    uint64_t file_offset_ = 0, file_remaining_ = 0, file_generation_ = 0;
    std::vector<uint8_t> read_chunk_;
    size_t read_chunk_offset_ = 0;
    bool data_failed_ = false;
    uint32_t prop_handle_ = 0;
    uint16_t prop_code_ = 0;

    // SendObjectInfo -> SendObject.
    std::optional<uint32_t> send_handle_;
    uint32_t send_parent_param_ = 0;
    uint64_t send_size_ = 0;
    ContentWriteSession upload_;

    // Change events from ContentFiles listeners (any thread) -> drained on the transport thread.
    std::mutex queue_mutex_;
    std::deque<ChangeEvent> queue_;
    bool queue_overflow_ = false;
    std::deque<MtpEvent> out_events_;  // translated, waiting for drain_events()
    size_t events_dropped_ = 0;

    MtpReply respond(uint16_t code, std::initializer_list<uint32_t> params = {});
    MtpReply send_buffer();
    bool storage_valid(uint32_t storage) const;
    static uint32_t storage_of(ContentRoot root) { return root == ContentRoot::flash ? mtp::storage_flash : mtp::storage_sd; }
    static std::optional<ContentRoot> root_of(uint32_t storage);
    const Object* object(uint32_t handle) const;
    uint32_t assign(const ContentPath& path, uint32_t parent, bool directory);
    void forget(ContentPath path, bool tree);
    void forget_all();
    std::optional<uint32_t> handle_of(const ContentPath& path) const;
    bool hidden(const ContentPath& directory, const std::string& name) const;
    struct Listing {
        uint32_t format;
        bool recursive, count_only;
        uint32_t count = 0;
    };
    uint16_t list_children(ContentRoot root, const std::string& directory, uint32_t parent, Listing& listing);
    uint16_t resolve_parent(uint32_t storage, uint32_t parent, ContentRoot& root, std::string& directory) const;

    MtpReply get_device_info();
    MtpReply get_storage_ids();
    MtpReply get_storage_info(const MtpCommand& command);
    MtpReply get_object_handles(const MtpCommand& command, bool count_only);
    MtpReply get_object_info(const MtpCommand& command);
    MtpReply get_object(const MtpCommand& command, bool partial);
    MtpReply delete_object(const MtpCommand& command);
    MtpReply send_object_info(const MtpCommand& command);
    MtpReply send_object(const MtpCommand& command);
    MtpReply move_object(const MtpCommand& command);
    MtpReply get_object_props_supported(const MtpCommand& command);
    MtpReply get_object_prop_desc(const MtpCommand& command);
    MtpReply get_object_prop_value(const MtpCommand& command);
    MtpReply set_object_prop_value(const MtpCommand& command);
    MtpReply get_device_prop(const MtpCommand& command, bool description);
    MtpResponse finish_object_info();
    MtpResponse finish_object();
    MtpResponse finish_prop_value();
    uint16_t rename_object(uint32_t handle, const ContentPath& to);
    void on_change(const ChangeEvent& event);
    void drain_events_into_pending();
    void push_event(uint16_t code, uint32_t param);
};

namespace mtp_codec {
// PTP little-endian dataset helpers (public for tests and the transport).
void put16(std::vector<uint8_t>& out, uint16_t value);
void put32(std::vector<uint8_t>& out, uint32_t value);
void put64(std::vector<uint8_t>& out, uint64_t value);
// PTP string: count of UTF-16 code units including the terminator (0 = empty string), then UTF-16LE.
void put_string(std::vector<uint8_t>& out, const std::string& utf8);
void put_array16(std::vector<uint8_t>& out, const std::vector<uint16_t>& values);
void put_array32(std::vector<uint8_t>& out, const std::vector<uint32_t>& values);
// Reads a PTP string at offset (advanced past it); false when truncated or malformed.
bool get_string(const std::vector<uint8_t>& in, size_t& offset, std::string& utf8);
std::string date_text(int64_t seconds);  // "YYYYMMDDThhmmss" (UTC)
} // namespace mtp_codec
} // namespace smoothie_control::platform
