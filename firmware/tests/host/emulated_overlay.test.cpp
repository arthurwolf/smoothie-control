#include "sc_platform/emulated_overlay.hpp"
#include "sc_platform/emulated_link.hpp"
#include <cassert>
#include <iostream>
#include <string>

namespace overlay = smoothie_control::platform::emulated_overlay;
using Bytes = std::vector<uint8_t>;
void append32(Bytes& data, uint32_t value) {
    for (unsigned i = 0; i < 32; i += 8) data.push_back(static_cast<uint8_t>(value >> i));
}
void add(Bytes& data, std::string_view name, overlay::Entry entry) {
    data.push_back(entry.is_dir);
    data.push_back(entry.writable);
    data.push_back(static_cast<uint8_t>(name.size()));
    data.push_back(static_cast<uint8_t>(name.size() >> 8));
    append32(data, entry.offset);
    append32(data, entry.size);
    data.insert(data.end(), name.begin(), name.end());
}

static void mixed_input() {
    namespace wire = smoothie_control::platform::emulated_link;
    const Bytes command{'a', 'b', '\n'};
    Bytes stream{'a', 3};
    append32(stream, 104);
    for (unsigned i = 0; i < 104; ++i) stream.push_back(i);
    stream.push_back('b');
    stream.push_back('\n');
    for (size_t split = 0; split <= stream.size(); ++split) {
        wire::Receiver receiver;
        wire::Reply reply;
        assert(receiver.begin_request());
        receiver.feed(stream.data(), split);
        if (split > 1 && split < 110) {
            assert(!receiver.ready());
            assert(!receiver.begin_request());
        }
        receiver.feed(stream.data() + split, stream.size() - split);
        assert(receiver.ready() && receiver.take(reply));
        assert(reply.size == 104);
        for (size_t i = 0; i < 104; ++i) assert(reply.bytes[i] == i);
        assert(!receiver.ready());
        Bytes actual(3);
        assert(receiver.pending() == 3 && receiver.read(actual.data(), 3) == 3);
        assert(actual == command);
    }
    wire::Receiver receiver;
    wire::Reply reply;
    for (unsigned length : {0, 1, 7, 105, 5000}) {
        Bytes invalid{3};
        append32(invalid, length);
        invalid.resize(5 + length, 3);
        receiver.feed(invalid.data(), invalid.size());
        assert(receiver.ready() && !receiver.take(reply) && !receiver.pending());
    }
    Bytes input(510, 'x');
    receiver.feed(input.data(), input.size());
    assert(receiver.read(input.data(), 508) == 508);
    receiver.feed(command.data(), command.size());
    assert(receiver.read(input.data(), 5) == 5);
    assert(input[1] == 'x' && input[2] == 'a' && input[4] == '\n');
    input.assign(600, 'x');
    receiver.feed(input.data(), input.size());
    receiver.feed(command.data(), command.size());
    receiver.feed(command.data(), command.size());
    assert(receiver.read(input.data(), input.size()) == 5);
    assert(input[0] == 1 && input[1] == '\n' && input[2] == 'a' && input[4] == '\n');
}

int main() {
    mixed_input();
    {
        Bytes sorted;
        add(sorted, "/icons", {true, false, 0, 0});
        add(sorted, "/icons/a", {false, false, 128, 1});
        add(sorted, "/icons/b", {false, false, 129, 2});
        overlay::Index fast;
        assert(fast.load(sorted, 3));
        assert(fast.find("/icons/b")->size == 2);
        assert(fast.children("/icons")->size() == 2);
        add(sorted, "/icons/b", {false, false, 131, 3});
        overlay::Index duplicate;
        assert(!duplicate.load(sorted, 4));
        assert(!duplicate.ready());
    }
    Bytes raw;
    add(raw, "/screens", {true, false, 0, 0});
    add(raw, "/screens/z", {false, false, 256, 21});
    add(raw, "/screens/deferred", {false, true, 0, 0});
    add(raw, "/screens/a", {false, false, 288, 0});
    add(raw, "/screens/empty", {true, false, 0, 0});
    add(raw, "/screens-older", {true, false, 0, 0});
    overlay::Index index;
    assert(!index.ready());
    for (size_t length = 0; length < raw.size(); ++length) {
        assert(!index.load(Bytes(raw.begin(), raw.begin() + length), 6));
        assert(!index.ready() && !index.find("/screens"));
    }
    assert(!index.load(raw, 5));
    assert(!index.load(raw, UINT32_MAX));
    auto duplicate = raw;
    add(duplicate, "/screens", {true, false, 0, 0});
    assert(!index.load(std::move(duplicate), 7));
    for (const std::string& path : {std::string("/"), std::string("/test/"), std::string("/a\0b", 4)}) {
        Bytes invalid;
        add(invalid, path, {true, false, 0, 0});
        assert(!index.load(std::move(invalid), 1));
    }
    for (const uint32_t offset : {0u, 32u, overlay::capacity - 1, UINT32_MAX}) {
        Bytes invalid;
        add(invalid, "/data", {false, false, offset, 2});
        assert(!index.load(std::move(invalid), 1));
    }
    assert(index.load(std::move(raw), 6));
    assert(index.ready());
    assert(index.find("/screens////")->is_dir);
    assert(index.find("/screens/z")->size == 21);
    assert(index.find("/screens/a")->offset == 288);
    assert(!index.find("/screens/deferred"));
    assert(!index.find("/screen"));
    assert(!index.children("/screens/empty"));
    const auto* children = index.children("/screens/");
    assert(children && children->size() == 4);
    assert(index.child(children->at(0)).name == "z");
    assert(index.child(children->at(1)).name == "deferred");
    assert(index.child(children->at(2)).name == "a");
    assert(index.child(children->at(3)).is_dir);
    assert(!index.load({}, 0));
    assert(children == index.children("/screens"));
    std::cout << "{\"type\":\"result\",\"suite\":\"emulated_overlay\",\"status\":\"passed\"}\n";
}
