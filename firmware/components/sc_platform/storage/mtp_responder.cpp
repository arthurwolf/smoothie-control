// MTP responder over ContentFiles (plan §3.10, Task 7.2). See mtp_responder.hpp for the transaction model.
#include "sc_platform/mtp_responder.hpp"
#include <algorithm>
#include <ctime>

namespace smoothie_control::platform {
namespace {
constexpr size_t kReadChunk = 16 * 1024;     // GetObject reads the file in chunks of this size, not per USB packet
constexpr size_t kMaxDataset = 4096;         // largest accepted ObjectInfo / property value dataset
constexpr size_t kMaxDirectoryEntries = 4096;
constexpr size_t kMaxQueuedChanges = 256;
constexpr uint64_t kDeleteBudgetMs = 3000;   // one DeleteObject of a folder; the rest is reported as partial deletion
constexpr uint16_t kTypeUint16 = 0x0004, kTypeUint32 = 0x0006, kTypeUint64 = 0x0008, kTypeString = 0xFFFF;

const std::vector<uint16_t> kOperations = {
    mtp::op_get_device_info, mtp::op_open_session, mtp::op_close_session, mtp::op_get_storage_ids,
    mtp::op_get_storage_info, mtp::op_get_num_objects, mtp::op_get_object_handles, mtp::op_get_object_info,
    mtp::op_get_object, mtp::op_delete_object, mtp::op_send_object_info, mtp::op_send_object,
    mtp::op_get_device_prop_desc, mtp::op_get_device_prop_value, mtp::op_move_object, mtp::op_get_partial_object,
    mtp::op_get_object_props_supported, mtp::op_get_object_prop_desc, mtp::op_get_object_prop_value,
    mtp::op_set_object_prop_value};
const std::vector<uint16_t> kEvents = {mtp::event_object_added, mtp::event_object_removed,
                                       mtp::event_object_info_changed, mtp::event_storage_info_changed};
const std::vector<uint16_t> kObjectProps = {mtp::prop_storage_id, mtp::prop_object_format, mtp::prop_object_size,
                                            mtp::prop_object_file_name, mtp::prop_date_modified, mtp::prop_parent_object};

std::string join(const std::string& directory, const std::string& name) {
    return directory.empty() ? name : directory + "/" + name;
}
std::string parent_of(const std::string& relative) {
    const auto slash = relative.rfind('/');
    return slash == std::string::npos ? std::string() : relative.substr(0, slash);
}
std::string name_of(const std::string& relative) {
    const auto slash = relative.rfind('/');
    return slash == std::string::npos ? relative : relative.substr(slash + 1);
}
bool within(const std::string& path, const std::string& prefix) {
    return path == prefix || (path.size() > prefix.size() && path.compare(0, prefix.size(), prefix) == 0 &&
                              path[prefix.size()] == '/');
}
bool valid_name(const std::string& name) {
    if (name.empty() || name == "." || name == ".." || name.size() > 255) return false;
    for (const char c : name)
        if (c == '/' || c == '\\' || static_cast<unsigned char>(c) < 0x20) return false;
    return true;
}
uint32_t read32(const std::vector<uint8_t>& b, size_t at) {
    return uint32_t(b[at]) | uint32_t(b[at + 1]) << 8 | uint32_t(b[at + 2]) << 16 | uint32_t(b[at + 3]) << 24;
}
uint16_t read16(const std::vector<uint8_t>& b, size_t at) { return uint16_t(b[at] | b[at + 1] << 8); }
} // namespace

namespace mtp_codec {
void put16(std::vector<uint8_t>& out, uint16_t value) {
    out.push_back(uint8_t(value));
    out.push_back(uint8_t(value >> 8));
}
void put32(std::vector<uint8_t>& out, uint32_t value) {
    for (int i = 0; i < 4; ++i) out.push_back(uint8_t(value >> (8 * i)));
}
void put64(std::vector<uint8_t>& out, uint64_t value) {
    for (int i = 0; i < 8; ++i) out.push_back(uint8_t(value >> (8 * i)));
}
void put_string(std::vector<uint8_t>& out, const std::string& utf8) {
    std::vector<uint16_t> units;
    for (size_t i = 0; i < utf8.size();) {
        const auto c = static_cast<unsigned char>(utf8[i]);
        uint32_t code = 0xFFFD;
        size_t length = 1;
        if (c < 0x80) code = c;
        else if ((c >> 5) == 0x6) { code = c & 0x1F; length = 2; }
        else if ((c >> 4) == 0xE) { code = c & 0x0F; length = 3; }
        else if ((c >> 3) == 0x1E) { code = c & 0x07; length = 4; }
        if (length > 1) {
            if (i + length > utf8.size()) { code = 0xFFFD; length = 1; }
            else
                for (size_t k = 1; k < length; ++k) code = code << 6 | (static_cast<unsigned char>(utf8[i + k]) & 0x3F);
        }
        i += length;
        if (code >= 0x10000) {
            code -= 0x10000;
            units.push_back(uint16_t(0xD800 | (code >> 10)));
            units.push_back(uint16_t(0xDC00 | (code & 0x3FF)));
        } else {
            units.push_back(uint16_t(code));
        }
    }
    if (units.empty()) {
        out.push_back(0);
        return;
    }
    if (units.size() > 254) units.resize(254);  // PTP strings hold at most 255 units including the terminator
    out.push_back(uint8_t(units.size() + 1));
    for (const auto unit : units) put16(out, unit);
    put16(out, 0);
}
void put_array16(std::vector<uint8_t>& out, const std::vector<uint16_t>& values) {
    put32(out, uint32_t(values.size()));
    for (const auto value : values) put16(out, value);
}
void put_array32(std::vector<uint8_t>& out, const std::vector<uint32_t>& values) {
    put32(out, uint32_t(values.size()));
    for (const auto value : values) put32(out, value);
}
bool get_string(const std::vector<uint8_t>& in, size_t& offset, std::string& utf8) {
    if (offset >= in.size()) return false;
    const size_t count = in[offset];
    if (offset + 1 + 2 * count > in.size()) return false;
    utf8.clear();
    for (size_t i = 0; i < count; ++i) {
        uint32_t code = read16(in, offset + 1 + 2 * i);
        if (code == 0) {
            if (i + 1 != count) return false;
            break;
        }
        if (code >= 0xD800 && code < 0xDC00) {
            if (i + 1 >= count) return false;
            const uint32_t low = read16(in, offset + 1 + 2 * (i + 1));
            if (low < 0xDC00 || low >= 0xE000) return false;
            code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
            ++i;
        } else if (code >= 0xDC00 && code < 0xE000) {
            return false;
        }
        if (code < 0x80) utf8.push_back(char(code));
        else if (code < 0x800) { utf8.push_back(char(0xC0 | code >> 6)); utf8.push_back(char(0x80 | (code & 0x3F))); }
        else if (code < 0x10000) {
            utf8.push_back(char(0xE0 | code >> 12));
            utf8.push_back(char(0x80 | ((code >> 6) & 0x3F)));
            utf8.push_back(char(0x80 | (code & 0x3F)));
        } else {
            utf8.push_back(char(0xF0 | code >> 18));
            utf8.push_back(char(0x80 | ((code >> 12) & 0x3F)));
            utf8.push_back(char(0x80 | ((code >> 6) & 0x3F)));
            utf8.push_back(char(0x80 | (code & 0x3F)));
        }
    }
    offset += 1 + 2 * count;
    return true;
}
std::string date_text(int64_t seconds) {
    const std::time_t time = static_cast<std::time_t>(seconds);
    std::tm parts{};
    gmtime_r(&time, &parts);
    char text[32];
    std::strftime(text, sizeof text, "%Y%m%dT%H%M%S", &parts);
    return text;
}
} // namespace mtp_codec

using namespace mtp_codec;

MtpResponder::MtpResponder(ContentFiles& files, MtpVolumes volumes, MtpIdentity identity)
    : files_(files), volumes_(std::move(volumes)), identity_(std::move(identity)) {
    listener_ = files_.subscribe([this](const ChangeEvent& event) {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (queue_.size() >= kMaxQueuedChanges) {
            queue_overflow_ = true;
            return;
        }
        queue_.push_back(event);
    });
}

MtpResponder::~MtpResponder() {
    files_.unsubscribe(listener_);
    upload_.abort();
}

// ---------------------------------------------------------------------------------------------------------- handles

std::optional<ContentRoot> MtpResponder::root_of(uint32_t storage) {
    if (storage == mtp::storage_sd) return ContentRoot::sd;
    if (storage == mtp::storage_flash) return ContentRoot::flash;
    return std::nullopt;
}
bool MtpResponder::storage_valid(uint32_t storage) const {
    const auto root = root_of(storage);
    return root && (!volumes_.available || volumes_.available(*root));
}
const MtpResponder::Object* MtpResponder::object(uint32_t handle) const {
    const auto found = objects_.find(handle);
    return found == objects_.end() ? nullptr : &found->second;
}
std::optional<uint32_t> MtpResponder::handle_of(const ContentPath& path) const {
    const auto found = by_path_.find({path.root, path.relative});
    if (found == by_path_.end()) return std::nullopt;
    return found->second;
}
uint32_t MtpResponder::assign(const ContentPath& path, uint32_t parent, bool directory) {
    if (const auto existing = handle_of(path)) {
        auto& entry = objects_[*existing];
        entry.directory = directory;
        entry.parent = parent;
        return *existing;
    }
    if (objects_.size() >= mtp::max_handles || next_handle_ == mtp::all) return 0;
    const auto handle = next_handle_++;
    objects_[handle] = Object{path, parent, directory};
    by_path_[{path.root, path.relative}] = handle;
    return handle;
}
// A caller can pass a path owned by the very object being removed. Keep an
// independent key until both indexes and the listed directories are updated.
void MtpResponder::forget(ContentPath path, bool tree) {
    const auto key = std::make_pair(path.root, path.relative);
    if (const auto found = by_path_.find(key); found != by_path_.end()) {
        objects_.erase(found->second);
        by_path_.erase(found);
    }
    listed_.erase(key);
    if (!tree) return;

    // Descendants are contiguous in the path indexes. Look up "dir/" separately
    // because names like "dir-old" sort between "dir" and its children.
    const auto prefix = std::make_pair(path.root, path.relative + "/");
    auto child = [&](const auto& candidate) {
        return candidate.first == prefix.first && candidate.second.compare(0, prefix.second.size(), prefix.second) == 0;
    };
    auto file = by_path_.lower_bound(prefix);
    while (file != by_path_.end() && child(file->first)) {
        objects_.erase(file->second);
        file = by_path_.erase(file);
    }
    auto folder = listed_.lower_bound(prefix);
    while (folder != listed_.end() && child(*folder)) folder = listed_.erase(folder);
}
void MtpResponder::forget_all() {
    // Drop the hash buckets and transfer buffers once a session ends, but
    // keep the allocations reusable between requests in the same session.
    decltype(objects_){}.swap(objects_);
    by_path_.clear();
    listed_.clear();
    if (pending_ == Pending::none) {
        std::vector<uint8_t>().swap(read_chunk_);
        std::vector<uint8_t>().swap(buffer_);
    }
}
bool MtpResponder::hidden(const ContentPath& directory, const std::string& name) const {
    // Temporary files of an unfinished atomic write are never shown; under compiled/ dot names are private state.
    if (content_layout::temporary_name(name)) return true;
    if (directory.root != ContentRoot::sd || name.empty() || name[0] != '.') return false;
    const std::string prefix(content_layout::kCompiledPrefix.substr(0, content_layout::kCompiledPrefix.size() - 1));
    return within(directory.relative, prefix);
}
uint16_t MtpResponder::list_children(ContentRoot root, const std::string& directory, uint32_t parent,
                                     Listing& listing) {
    // Preserve depth-first order without consuming the USB task stack for every
    // directory. Drop an exhausted parent's entries before entering its last child.
    struct Folder {
        ContentPath path;
        uint32_t parent;
        std::vector<DirectoryEntry> entries;
        size_t next = 0;
    };
    std::vector<Folder> folders;
    folders.push_back({{root, directory}, parent, {}});
    while (!folders.empty()) {
        auto& current = folders.back();
        if (current.next == 0) {
            if (!files_.list(current.path, kMaxDirectoryEntries, current.entries).ok()) return mtp::general_error;
            listed_.insert({root, current.path.relative});
        }
        if (current.next == current.entries.size()) {
            folders.pop_back();
            continue;
        }
        const auto& entry = current.entries[current.next++];
        if (hidden(current.path, entry.name)) continue;
        ContentPath child{root, join(current.path.relative, entry.name)};
        const auto handle = assign(child, current.parent, entry.is_directory);
        if (!handle) return mtp::general_error;
        const auto format = entry.is_directory ? mtp::format_association : mtp::format_undefined;
        if (!listing.format || listing.format == format) {
            ++listing.count;
            if (!listing.count_only) put32(buffer_, handle);
        }
        if (listing.recursive && entry.is_directory) {
            if (current.next == current.entries.size()) folders.pop_back();
            folders.push_back({std::move(child), handle, {}});
        }
    }
    return mtp::ok;
}
uint16_t MtpResponder::resolve_parent(uint32_t storage, uint32_t parent, ContentRoot& root, std::string& directory) const {
    if (parent == 0 || parent == mtp::all) {
        const auto chosen = root_of(storage);
        if (!chosen) return mtp::invalid_storage_id;
        if (!storage_valid(storage)) return mtp::store_not_available;
        root = *chosen;
        directory.clear();
        return mtp::ok;
    }
    const auto* folder = object(parent);
    if (!folder || !folder->directory) return mtp::invalid_parent_object;
    if (storage != 0 && storage != mtp::all && storage != storage_of(folder->path.root)) return mtp::invalid_parent_object;
    if (!storage_valid(storage_of(folder->path.root))) return mtp::store_not_available;
    root = folder->path.root;
    directory = folder->path.relative;
    return mtp::ok;
}

// ------------------------------------------------------------------------------------------------------ transaction

MtpReply MtpResponder::respond(uint16_t code, std::initializer_list<uint32_t> params) {
    MtpReply reply;
    reply.response.code = code;
    for (const auto value : params)
        if (reply.response.param_count < reply.response.params.size())
            reply.response.params[reply.response.param_count++] = value;
    return reply;
}
MtpReply MtpResponder::send_buffer() {
    pending_ = Pending::buffer_out;
    buffer_offset_ = 0;
    pending_response_ = MtpResponse{};
    MtpReply reply;
    reply.phase = MtpPhase::data_to_host;
    reply.data_length = buffer_.size();
    return reply;
}

MtpReply MtpResponder::handle(const MtpCommand& command) {
    drain_events_into_pending();
    if (pending_ != Pending::none) cancel();
    buffer_.clear();
    data_failed_ = false;
    if (command.code == mtp::op_get_device_info) return get_device_info();
    if (command.code == mtp::op_open_session) {
        if (session_id_) return respond(mtp::session_already_open, {session_id_});
        if (command.params[0] == 0) return respond(mtp::invalid_parameter);
        session_id_ = command.params[0];
        forget_all();
        send_handle_.reset();
        return respond(mtp::ok);
    }
    // Operations with a host data phase always receive it (a host keeps sending even after an early response);
    // their failures are reported by finish_data_in().
    const bool host_data = command.code == mtp::op_send_object_info || command.code == mtp::op_send_object ||
                           command.code == mtp::op_set_object_prop_value;
    if (!session_id_) {
        if (!host_data) return respond(mtp::session_not_open);
        pending_ = Pending::object_info_in;  // discard the payload, then report the error
        pending_response_ = MtpResponse{};
        pending_response_.code = mtp::session_not_open;
        data_failed_ = true;
        MtpReply reply;
        reply.phase = MtpPhase::data_from_host;
        return reply;
    }
    switch (command.code) {
    case mtp::op_close_session:
        session_id_ = 0;
        forget_all();
        send_handle_.reset();
        out_events_.clear();
        return respond(mtp::ok);
    case mtp::op_get_storage_ids: return get_storage_ids();
    case mtp::op_get_storage_info: return get_storage_info(command);
    case mtp::op_get_num_objects: return get_object_handles(command, true);
    case mtp::op_get_object_handles: return get_object_handles(command, false);
    case mtp::op_get_object_info: return get_object_info(command);
    case mtp::op_get_object: return get_object(command, false);
    case mtp::op_get_partial_object: return get_object(command, true);
    case mtp::op_delete_object: return delete_object(command);
    case mtp::op_send_object_info: return send_object_info(command);
    case mtp::op_send_object: return send_object(command);
    case mtp::op_move_object: return move_object(command);
    case mtp::op_get_object_props_supported: return get_object_props_supported(command);
    case mtp::op_get_object_prop_desc: return get_object_prop_desc(command);
    case mtp::op_get_object_prop_value: return get_object_prop_value(command);
    case mtp::op_set_object_prop_value: return set_object_prop_value(command);
    case mtp::op_get_device_prop_desc: return get_device_prop(command, true);
    case mtp::op_get_device_prop_value: return get_device_prop(command, false);
    default: return respond(mtp::operation_not_supported);
    }
}

void MtpResponder::data_in(const uint8_t* bytes, size_t count) {
    if (data_failed_ || !count) return;
    switch (pending_) {
    case Pending::object_info_in:
    case Pending::prop_value_in:
        if (count > kMaxDataset - buffer_.size()) {
            data_failed_ = true;
            return;
        }
        buffer_.insert(buffer_.end(), bytes, bytes + count);
        return;
    case Pending::object_in:
        if (upload_.written() > send_size_ || count > send_size_ - upload_.written() || !upload_.append(bytes, count).ok()) data_failed_ = true;
        return;
    default:
        return;
    }
}

MtpResponse MtpResponder::finish_data_in() {
    MtpResponse response;
    switch (pending_) {
    case Pending::object_info_in: response = finish_object_info(); break;
    case Pending::object_in: response = finish_object(); break;
    case Pending::prop_value_in: response = finish_prop_value(); break;
    default: response.code = mtp::general_error; break;
    }
    pending_ = Pending::none;
    buffer_.clear();
    data_failed_ = false;
    return response;
}

size_t MtpResponder::data_out(uint8_t* destination, size_t max) {
    if (pending_ == Pending::buffer_out) {
        const size_t count = std::min(max, buffer_.size() - buffer_offset_);
        std::copy_n(buffer_.begin() + buffer_offset_, count, destination);
        buffer_offset_ += count;
        return count;
    }
    if (pending_ != Pending::file_out || data_failed_) return 0;
    if (files_.generation(file_path_.root) != file_generation_) {
        data_failed_ = true;
        return 0;
    }
    size_t produced = 0;
    while (produced < max && file_remaining_ > 0) {
        if (read_chunk_offset_ >= read_chunk_.size()) {
            const size_t want = size_t(std::min<uint64_t>(kReadChunk, file_remaining_));
            if (!files_.read_range(file_path_, file_offset_, want, read_chunk_).ok() ||
                read_chunk_.size() != want || files_.generation(file_path_.root) != file_generation_) {
                data_failed_ = true;
                break;
            }
            file_offset_ += read_chunk_.size();
            read_chunk_offset_ = 0;
        }
        const size_t count = size_t(std::min<uint64_t>(
            {uint64_t(max - produced), uint64_t(read_chunk_.size() - read_chunk_offset_), file_remaining_}));
        std::copy_n(read_chunk_.begin() + read_chunk_offset_, count, destination + produced);
        read_chunk_offset_ += count;
        produced += count;
        file_remaining_ -= count;
    }
    return produced;
}

MtpResponse MtpResponder::finish_data_out() {
    MtpResponse response = pending_response_;
    if (pending_ == Pending::none || data_failed_ || (pending_ == Pending::file_out && file_remaining_ != 0) ||
        (pending_ == Pending::buffer_out && buffer_offset_ != buffer_.size()))
        response = MtpResponse{mtp::general_error, {}, 0};
    pending_ = Pending::none;
    buffer_.clear();
    read_chunk_.clear();
    read_chunk_offset_ = 0;
    data_failed_ = false;
    return response;
}

void MtpResponder::cancel() {
    if (pending_ == Pending::object_in) {
        upload_.abort();
        send_handle_.reset();
    }
    pending_ = Pending::none;
    buffer_.clear();
    read_chunk_.clear();
    read_chunk_offset_ = 0;
    data_failed_ = false;
}

void MtpResponder::reset() {
    cancel();
    upload_.abort();
    send_handle_.reset();
    session_id_ = 0;
    forget_all();
    out_events_.clear();
}

std::string MtpResponder::status() const {
    return "mtp_session=" + std::to_string(session_id_ ? 1 : 0) + " mtp_handles=" + std::to_string(objects_.size()) +
           " mtp_events_dropped=" + std::to_string(events_dropped_);
}

// ---------------------------------------------------------------------------------------------------------- datasets

MtpReply MtpResponder::get_device_info() {
    put16(buffer_, 100);              // PTP standard version 1.00
    put32(buffer_, 6);                // MTP vendor extension (Microsoft); libmtp requires it
    put16(buffer_, 100);
    put_string(buffer_, "microsoft.com: 1.0;");
    put16(buffer_, 0);                // functional mode
    put_array16(buffer_, kOperations);
    put_array16(buffer_, kEvents);
    put_array16(buffer_, {mtp::device_prop_friendly_name});
    put_array16(buffer_, {});         // capture formats
    put_array16(buffer_, {mtp::format_undefined, mtp::format_association});
    put_string(buffer_, identity_.manufacturer);
    put_string(buffer_, identity_.model);
    put_string(buffer_, identity_.version);
    put_string(buffer_, identity_.serial);
    return send_buffer();
}

MtpReply MtpResponder::get_storage_ids() {
    std::vector<uint32_t> ids;
    for (const auto id : {mtp::storage_sd, mtp::storage_flash})
        if (storage_valid(id)) ids.push_back(id);
    put_array32(buffer_, ids);
    return send_buffer();
}

MtpReply MtpResponder::get_storage_info(const MtpCommand& command) {
    const auto storage = command.params[0];
    const auto root = root_of(storage);
    if (!root) return respond(mtp::invalid_storage_id);
    if (!storage_valid(storage)) return respond(mtp::store_not_available);
    uint64_t total = 0, free = 0;
    if (!volumes_.space || !volumes_.space(*root, total, free)) total = free = 0;
    const bool sd = *root == ContentRoot::sd;
    put16(buffer_, sd ? 0x0004 : 0x0003);  // removable RAM (SD card) / fixed RAM (interface flash)
    put16(buffer_, 0x0002);                // generic hierarchical
    put16(buffer_, 0x0000);                // read-write
    put64(buffer_, total);
    put64(buffer_, free);
    put32(buffer_, 0xFFFFFFFFu);           // free space in objects: not used
    put_string(buffer_, sd ? "SD card" : "Interface flash");
    uint32_t serial = 0;
    put_string(buffer_, files_.volume_serial(*root, serial).ok() ? std::to_string(serial) : std::string());
    return send_buffer();
}

MtpReply MtpResponder::get_object_handles(const MtpCommand& command, bool count_only) {
    const auto storage = command.params[0], format = command.params[1], parent = command.params[2];
    Listing listing{format, parent == 0, count_only};
    if (!count_only) put32(buffer_, 0);  // Fill the count once all requested stores have been visited.
    if (storage == mtp::all && (parent == 0 || parent == mtp::all)) {
        for (const auto id : {mtp::storage_sd, mtp::storage_flash}) {
            if (!storage_valid(id)) continue;
            if (const auto code = list_children(*root_of(id), "", 0, listing); code != mtp::ok)
                return respond(code);
        }
    } else {
        ContentRoot root;
        std::string directory;
        if (const auto code = resolve_parent(storage, parent, root, directory); code != mtp::ok) return respond(code);
        const auto parent_handle = (parent == 0 || parent == mtp::all) ? 0u : parent;
        if (const auto code = list_children(root, directory, parent_handle, listing); code != mtp::ok)
            return respond(code);
    }
    if (count_only) return respond(mtp::ok, {listing.count});
    for (unsigned i = 0; i < 4; ++i) buffer_[i] = uint8_t(listing.count >> (8 * i));
    return send_buffer();
}

MtpReply MtpResponder::get_object_info(const MtpCommand& command) {
    const auto* entry = object(command.params[0]);
    if (!entry) return respond(mtp::invalid_object_handle);
    if (!storage_valid(storage_of(entry->path.root))) return respond(mtp::store_not_available);
    FileStamp stamp;
    if (!files_.stat(entry->path, stamp).ok()) {
        forget(entry->path, true);
        return respond(mtp::invalid_object_handle);
    }
    const bool directory = entry->directory;
    const uint64_t size = directory ? 0 : stamp.size;
    put32(buffer_, storage_of(entry->path.root));
    put16(buffer_, directory ? mtp::format_association : mtp::format_undefined);
    put16(buffer_, 0);                                            // protection: none
    put32(buffer_, size > 0xFFFFFFFEu ? 0xFFFFFFFFu : uint32_t(size));
    put16(buffer_, 0);                                            // thumb format
    for (int i = 0; i < 6; ++i) put32(buffer_, 0);                // thumb size/w/h, image w/h/bit depth
    put32(buffer_, entry->parent);
    put16(buffer_, directory ? 0x0001 : 0x0000);                  // generic folder
    put32(buffer_, 0);                                            // association description
    put32(buffer_, 0);                                            // sequence number
    put_string(buffer_, name_of(entry->path.relative));
    const auto date = date_text(stamp.mtime);
    put_string(buffer_, date);                                    // created (FAT keeps no separate value here)
    put_string(buffer_, date);
    put_string(buffer_, "");                                      // keywords
    return send_buffer();
}

MtpReply MtpResponder::get_object(const MtpCommand& command, bool partial) {
    const auto* entry = object(command.params[0]);
    if (!entry) return respond(mtp::invalid_object_handle);
    if (entry->directory) return respond(mtp::invalid_object_handle);
    if (!storage_valid(storage_of(entry->path.root))) return respond(mtp::store_not_available);
    file_generation_ = files_.generation(entry->path.root);
    FileStamp stamp;
    if (!files_.stat(entry->path, stamp).ok()) return respond(mtp::invalid_object_handle);
    uint64_t offset = 0, length = stamp.size;
    if (partial) {
        offset = std::min<uint64_t>(command.params[1], stamp.size);
        length = std::min<uint64_t>(command.params[2], stamp.size - offset);
    }
    pending_ = Pending::file_out;
    file_path_ = entry->path;
    file_offset_ = offset;
    file_remaining_ = length;
    read_chunk_.clear();
    read_chunk_offset_ = 0;
    pending_response_ = MtpResponse{};
    if (partial) {
        pending_response_.params[0] = uint32_t(length);
        pending_response_.param_count = 1;
    }
    MtpReply reply;
    reply.phase = MtpPhase::data_to_host;
    reply.data_length = length;
    return reply;
}

MtpReply MtpResponder::delete_object(const MtpCommand& command) {
    const auto handle = command.params[0];
    if (handle == mtp::all) return respond(mtp::operation_not_supported);  // never "delete everything"
    const auto* entry = object(handle);
    if (!entry) return respond(mtp::invalid_object_handle);
    if (!storage_valid(storage_of(entry->path.root))) return respond(mtp::store_not_available);
    const auto path = entry->path;
    const bool directory = entry->directory;
    Status status;
    if (directory) {
        const Operation operation(OperationId{}, now_ms() + kDeleteBudgetMs);
        status = files_.remove_tree(path, ChangeOrigin::mtp, operation);
    } else {
        status = files_.remove(path, ChangeOrigin::mtp);
    }
    if (!status.ok()) {
        if (directory) {
            bool still = false;
            if (!files_.is_directory(path, still).ok() || !still) {
                forget(path, true);
                return respond(mtp::ok);
            }
            forget(path, true);  // children may be gone; the host re-lists the folder
            return respond(mtp::partial_deletion);
        }
        return respond(status.code == "content_not_found" ? mtp::invalid_object_handle : mtp::general_error);
    }
    forget(path, directory);
    return respond(mtp::ok);
}

MtpReply MtpResponder::send_object_info(const MtpCommand& command) {
    pending_ = Pending::object_info_in;
    pending_response_ = MtpResponse{};
    prop_handle_ = command.params[0];  // storage
    prop_code_ = 0;
    send_parent_param_ = command.params[1];
    send_handle_.reset();
    MtpReply reply;
    reply.phase = MtpPhase::data_from_host;
    return reply;
}

MtpResponse MtpResponder::finish_object_info() {
    MtpResponse response;
    if (pending_response_.code != mtp::ok) return pending_response_;
    if (data_failed_ || buffer_.size() < 53) return MtpResponse{mtp::invalid_parameter, {}, 0};
    uint32_t storage = prop_handle_;
    if (storage == 0) storage = mtp::storage_sd;  // "responder decides"
    ContentRoot root;
    std::string directory;
    if (const auto code = resolve_parent(storage, send_parent_param_, root, directory); code != mtp::ok)
        return MtpResponse{code, {}, 0};
    const uint16_t format = read16(buffer_, 4);
    const uint32_t size = read32(buffer_, 8);
    size_t offset = 52;
    std::string name;
    if (!get_string(buffer_, offset, name) || !valid_name(name)) return MtpResponse{mtp::invalid_parameter, {}, 0};
    const ContentPath path{root, join(directory, name)};
    if (!check_content_relative(path.relative).ok()) return MtpResponse{mtp::invalid_parameter, {}, 0};
    const auto parent_handle = directory.empty() ? 0u : *handle_of(ContentPath{root, directory});
    const auto reply_parent = directory.empty() ? mtp::all : parent_handle;
    if (format == mtp::format_association) {
        bool existing = false;
        if (!(files_.is_directory(path, existing).ok() && existing) &&
            !files_.make_directories(path, ChangeOrigin::mtp).ok())
            return MtpResponse{mtp::access_denied, {}, 0};
        const auto handle = assign(path, parent_handle, true);
        if (!handle) return MtpResponse{mtp::general_error, {}, 0};
        listed_.insert({root, path.relative});  // empty and seen: later device writes in it become events
        response.params = {storage_of(root), reply_parent, handle, 0, 0};
        response.param_count = 3;
        return response;
    }
    bool is_folder = false;
    if (files_.is_directory(path, is_folder).ok() && is_folder) return MtpResponse{mtp::access_denied, {}, 0};
    // 0xFFFFFFFF means "4 GiB or more": beyond FAT, and a USB data phase of unknown length could never end.
    if (size == 0xFFFFFFFFu) return MtpResponse{mtp::object_too_large, {}, 0};
    uint64_t total = 0, free = 0;
    if (volumes_.space && volumes_.space(root, total, free) && size > free)
        return MtpResponse{mtp::store_full, {}, 0};
    const auto handle = assign(path, parent_handle, false);
    if (!handle) return MtpResponse{mtp::general_error, {}, 0};
    send_handle_ = handle;
    send_size_ = size;
    response.params = {storage_of(root), reply_parent, handle, 0, 0};
    response.param_count = 3;
    return response;
}

MtpReply MtpResponder::send_object(const MtpCommand&) {
    MtpReply reply;
    reply.phase = MtpPhase::data_from_host;
    pending_ = Pending::object_in;
    pending_response_ = MtpResponse{};
    const auto* entry = send_handle_ ? object(*send_handle_) : nullptr;
    if (!entry) {
        pending_response_.code = mtp::no_valid_object_info;
        data_failed_ = true;
        return reply;
    }
    reply.data_length = send_size_;
    upload_.abort();
    if (!files_.begin_write(entry->path, send_size_, ChangeOrigin::mtp, upload_).ok()) {
        pending_response_.code = mtp::access_denied;
        data_failed_ = true;
    }
    return reply;
}

MtpResponse MtpResponder::finish_object() {
    const auto expected = send_size_;
    send_handle_.reset();
    if (pending_response_.code != mtp::ok) {
        upload_.abort();
        return pending_response_;
    }
    if (data_failed_) {
        upload_.abort();
        return MtpResponse{mtp::general_error, {}, 0};
    }
    if (expected != ContentWriteSession::kUnknownSize && upload_.written() != expected) {
        upload_.abort();
        return MtpResponse{mtp::incomplete_transfer, {}, 0};
    }
    if (!upload_.commit().ok()) {
        upload_.abort();
        return MtpResponse{mtp::general_error, {}, 0};
    }
    return MtpResponse{};
}

uint16_t MtpResponder::rename_object(uint32_t handle, const ContentPath& to) {
    const auto* entry = object(handle);
    if (!entry) return mtp::invalid_object_handle;
    const auto from = entry->path;
    if (from == to) return mtp::ok;
    if (!check_content_relative(to.relative).ok()) return mtp::invalid_parameter;
    if (entry->directory && within(to.relative, from.relative)) return mtp::invalid_parent_object;
    FileStamp existing;
    if (files_.stat(to, existing).ok()) return mtp::access_denied;  // never replace another object by a rename
    if (!files_.rename(from, to, ChangeOrigin::mtp).ok()) return mtp::general_error;
    // Re-key the object and, for folders, everything below it; handles stay the same.
    // The handle table is not re-keyed. Reuse the ordered index nodes instead of
    // duplicating the entire moved subtree and all unrelated directory names.
    for (auto& [id, item] : objects_) {
        auto& path = item.path;
        if (path.root != from.root || !within(path.relative, from.relative)) continue;
        auto node = by_path_.extract({path.root, path.relative});
        path.relative.replace(0, from.relative.size(), to.relative);
        if (node.empty()) by_path_[{path.root, path.relative}] = id;
        else {
            node.key().second = path.relative;
            by_path_.insert(std::move(node));
        }
    }
    for (auto it = listed_.begin(); it != listed_.end();) {
        auto current = it++;
        if (current->first != from.root || !within(current->second, from.relative)) continue;
        auto node = listed_.extract(current);
        node.value().second.replace(0, from.relative.size(), to.relative);
        listed_.insert(std::move(node));
    }
    const auto parent = parent_of(to.relative);
    objects_[handle].parent = parent.empty() ? 0u : handle_of(ContentPath{to.root, parent}).value_or(0u);
    return mtp::ok;
}

MtpReply MtpResponder::move_object(const MtpCommand& command) {
    const auto* entry = object(command.params[0]);
    if (!entry) return respond(mtp::invalid_object_handle);
    const auto storage = command.params[1];
    if (storage != storage_of(entry->path.root)) return respond(mtp::operation_not_supported);  // host copies instead
    ContentRoot root;
    std::string directory;
    if (const auto code = resolve_parent(storage, command.params[2], root, directory); code != mtp::ok)
        return respond(code);
    return respond(rename_object(command.params[0], ContentPath{root, join(directory, name_of(entry->path.relative))}));
}

// -------------------------------------------------------------------------------------------------------- properties

MtpReply MtpResponder::get_object_props_supported(const MtpCommand&) {
    put_array16(buffer_, kObjectProps);
    return send_buffer();
}

MtpReply MtpResponder::get_object_prop_desc(const MtpCommand& command) {
    const auto code = uint16_t(command.params[0]);
    uint16_t type = 0;
    switch (code) {
    case mtp::prop_storage_id: case mtp::prop_parent_object: type = kTypeUint32; break;
    case mtp::prop_object_format: type = kTypeUint16; break;
    case mtp::prop_object_size: type = kTypeUint64; break;
    case mtp::prop_object_file_name: case mtp::prop_date_modified: type = kTypeString; break;
    default: return respond(mtp::invalid_object_prop_code);
    }
    put16(buffer_, code);
    put16(buffer_, type);
    buffer_.push_back(code == mtp::prop_object_file_name ? 1 : 0);  // get/set
    switch (type) {                                                   // factory default value
    case kTypeUint16: put16(buffer_, 0); break;
    case kTypeUint32: put32(buffer_, 0); break;
    case kTypeUint64: put64(buffer_, 0); break;
    default: put_string(buffer_, ""); break;
    }
    put32(buffer_, 0);     // group code
    buffer_.push_back(0);  // form flag: none
    return send_buffer();
}

MtpReply MtpResponder::get_object_prop_value(const MtpCommand& command) {
    const auto* entry = object(command.params[0]);
    if (!entry) return respond(mtp::invalid_object_handle);
    FileStamp stamp;
    if (!files_.stat(entry->path, stamp).ok()) return respond(mtp::invalid_object_handle);
    switch (uint16_t(command.params[1])) {
    case mtp::prop_storage_id: put32(buffer_, storage_of(entry->path.root)); break;
    case mtp::prop_object_format: put16(buffer_, entry->directory ? mtp::format_association : mtp::format_undefined); break;
    case mtp::prop_object_size: put64(buffer_, entry->directory ? 0 : stamp.size); break;
    case mtp::prop_object_file_name: put_string(buffer_, name_of(entry->path.relative)); break;
    case mtp::prop_date_modified: put_string(buffer_, date_text(stamp.mtime)); break;
    case mtp::prop_parent_object: put32(buffer_, entry->parent); break;
    default: return respond(mtp::invalid_object_prop_code);
    }
    return send_buffer();
}

MtpReply MtpResponder::set_object_prop_value(const MtpCommand& command) {
    pending_ = Pending::prop_value_in;
    pending_response_ = MtpResponse{};
    prop_handle_ = command.params[0];
    prop_code_ = uint16_t(command.params[1]);
    if (!object(prop_handle_)) pending_response_.code = mtp::invalid_object_handle;
    else if (prop_code_ != mtp::prop_object_file_name) pending_response_.code = mtp::access_denied;
    MtpReply reply;
    reply.phase = MtpPhase::data_from_host;
    return reply;
}

MtpResponse MtpResponder::finish_prop_value() {
    if (pending_response_.code != mtp::ok) return pending_response_;
    size_t offset = 0;
    std::string name;
    if (data_failed_ || !get_string(buffer_, offset, name) || !valid_name(name))
        return MtpResponse{mtp::invalid_object_prop_value, {}, 0};
    const auto* entry = object(prop_handle_);
    if (!entry) return MtpResponse{mtp::invalid_object_handle, {}, 0};
    const auto directory = parent_of(entry->path.relative);
    return MtpResponse{rename_object(prop_handle_, ContentPath{entry->path.root, join(directory, name)}), {}, 0};
}

MtpReply MtpResponder::get_device_prop(const MtpCommand& command, bool description) {
    if (uint16_t(command.params[0]) != mtp::device_prop_friendly_name) return respond(mtp::device_prop_not_supported);
    if (description) {
        put16(buffer_, mtp::device_prop_friendly_name);
        put16(buffer_, kTypeString);
        buffer_.push_back(0);  // read-only
        put_string(buffer_, identity_.model);
        put_string(buffer_, identity_.model);
        buffer_.push_back(0);
    } else {
        put_string(buffer_, identity_.model);
    }
    return send_buffer();
}

// ------------------------------------------------------------------------------------------------------------ events

void MtpResponder::drain_events_into_pending() {
    std::unique_lock<std::mutex> lock(queue_mutex_);
    if (queue_.empty() && !queue_overflow_) return;
    std::deque<ChangeEvent> changes;
    changes.swap(queue_);
    const bool overflow = queue_overflow_;
    queue_overflow_ = false;
    lock.unlock();
    if (overflow) {
        ++events_dropped_;
        // A dropped removal or remount can make a cached handle identify a
        // different file. Force a fresh listing instead of replaying partial history.
        if (pending_ != Pending::none) data_failed_ = true;
        send_handle_.reset();
        forget_all();
        out_events_.clear();
        push_event(mtp::event_storage_info_changed, mtp::storage_sd);
        push_event(mtp::event_storage_info_changed, mtp::storage_flash);
        return;
    }
    for (const auto& change : changes) on_change(change);
}

void MtpResponder::push_event(uint16_t code, uint32_t param) {
    if (!session_id_) return;
    if (out_events_.size() >= kMaxQueuedChanges) {
        ++events_dropped_;
        return;
    }
    MtpEvent event;
    event.code = code;
    event.params[0] = param;
    event.param_count = 1;
    out_events_.push_back(event);
}

void MtpResponder::on_change(const ChangeEvent& event) {
    const auto& path = event.path;
    if (event.kind == ChangeKind::volume_reset) {
        // A remount or another card: every handle of that root may now name a different file.
        for (auto it = objects_.begin(); it != objects_.end();) {
            if (it->second.path.root == path.root) {
                by_path_.erase({it->second.path.root, it->second.path.relative});
                it = objects_.erase(it);
            } else {
                ++it;
            }
        }
        for (auto it = listed_.begin(); it != listed_.end();)
            it = it->first == path.root ? listed_.erase(it) : std::next(it);
        if (send_handle_ && !object(*send_handle_)) send_handle_.reset();
        push_event(mtp::event_storage_info_changed, storage_of(path.root));
        return;
    }
    if (!session_id_ || path.root == ContentRoot::builtin) return;
    const bool removal = event.kind == ChangeKind::removed || event.kind == ChangeKind::renamed_from ||
                         event.kind == ChangeKind::directory_removed;
    if (event.origin == ChangeOrigin::mtp) {
        // MTP's own operations already updated the table; only side effects (packs deleted by the source write
        // hook) still have handles the host must drop.
        if (event.kind == ChangeKind::removed || event.kind == ChangeKind::directory_removed)
            if (const auto handle = handle_of(path)) {
                forget(path, true);
                push_event(mtp::event_object_removed, *handle);
            }
        return;
    }
    if (removal) {
        if (const auto handle = handle_of(path)) {
            forget(path, true);
            push_event(mtp::event_object_removed, *handle);
        }
        return;
    }
    // written, renamed_to, directory_created.
    if (const auto handle = handle_of(path)) {
        push_event(mtp::event_object_info_changed, *handle);
        return;
    }
    const auto directory = parent_of(path.relative);
    if (!listed_.count({path.root, directory})) return;  // the host has not seen that folder: nothing to announce
    if (hidden(ContentPath{path.root, directory}, name_of(path.relative))) return;
    bool is_folder = event.kind == ChangeKind::directory_created;
    if (event.kind == ChangeKind::renamed_to) files_.is_directory(path, is_folder);
    const auto parent = directory.empty() ? 0u : handle_of(ContentPath{path.root, directory}).value_or(0u);
    if (const auto handle = assign(path, parent, is_folder)) push_event(mtp::event_object_added, handle);
}

std::vector<MtpEvent> MtpResponder::drain_events() {
    drain_events_into_pending();
    std::vector<MtpEvent> events(out_events_.begin(), out_events_.end());
    out_events_.clear();
    return events;
}
} // namespace smoothie_control::platform
