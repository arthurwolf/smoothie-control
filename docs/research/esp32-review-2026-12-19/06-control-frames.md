# Who answers a WebSocket ping? 2026-12-19

A split text message can be interrupted by a ping or pong. The receiver has two jobs here. It must leave the partial text intact, and the connection must answer a ping. Those jobs belong to different layers.

The [Espressif client at websocket-v1.8.0](https://github.com/espressif/esp-protocols/blob/websocket-v1.8.0/components/esp_websocket_client/esp_websocket_client.c#L1018-L1065) dispatches the data event before it handles the ping. It uses its receive buffer for the reply. The implementation warns that a ping exceeding that buffer will not work. [RFC 6455 sections 5.5 and 5.5.2](https://www.rfc-editor.org/rfc/rfc6455#section-5.5) limit control payloads to 125 bytes and require the reply to carry the same application data. The configured 4,096-byte receive buffer covers every legal ping.

Keep replies in the client. The platform callback should bypass the message assembler for control frames. Avoid a second send, a second copy, or an extra buffer in the platform. Preserve the existing separate terminal event path.

The existing integration double injects a one-byte ping between two data frames. Extend it to include maximum-length ping and pong payloads plus empty control frames. Assert no machine event for each and verify the assembled text after the continuation. A synthetic event does not exercise the client's wire reply. A real network peer would be needed to verify that reply.
