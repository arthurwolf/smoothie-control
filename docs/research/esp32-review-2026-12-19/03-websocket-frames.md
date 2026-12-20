# Two layers of message fragmentation, 2026-12-19

A transport callback can deliver part of a frame. A frame can itself carry only part of a text message. In the [pinned 1.8.0 client receiver](https://github.com/espressif/esp-protocols/blob/websocket-v1.8.0/components/esp_websocket_client/esp_websocket_client.c#L995-L1029), each receive starts with offset zero and publishes successive chunks until reaching the payload length. The [event fields](https://github.com/espressif/esp-protocols/blob/websocket-v1.8.0/components/esp_websocket_client/include/esp_websocket_client.h#L77-L87) carry a separate final-frame flag.

[RFC 6455 section 5.4](https://www.rfc-editor.org/rfc/rfc6455#section-5.4) allows control frames between message fragments. Continuation frames must preserve the initial message type. The event handler should consume control events separately and leave the in-progress message untouched.

## Memory and tests

The production configuration passes SC_IO_BYTES from firmware/Kconfig.projbuild through firmware/main/composition.cpp to Transport. Its default 65,536 bytes is sixteen times the configured 4,096-byte callback buffer. Validate the declared length once per frame against the remaining message budget. Separately validate each callback's offset and size. Unsupported binary payloads still count toward the budget even though the receiver discards them.

For the host test, divide a short text at every possible message and callback boundary and reconstruct it exactly. Repeat with binary data, a continuation containing no bytes and a control event between fragments. Check recovery after invalid input and a declared size beyond the budget. The host double cannot establish network performance or hardware heap usage.
