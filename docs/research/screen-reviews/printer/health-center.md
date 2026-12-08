# Health center

Source is `examples/interface-sets/printer/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6a5b7b4bcbfdccc1e53b086eee57f38b02b94e45485cc64123ec5e6ee9e3ef3b`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `3fdcddfaa4791eba6caaa2be81075e0b13c0bacce85d6d6098cec2191d1f92d4`). The historical truncation did not reproduce with this build and fixture.

With no controller, each card displays a complete missing-value marker (scene PNG SHA256 `c6598a773b743daa1b692dd3b90c7b574c53f3842af70c9d9edca31846392249`).

The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `5bab30065ca3e43dd086a0e6629b4701fb5bbd8cd83199ddde1a1e6e1c1dd421`).

Historical compact Printer browser replay JPEG SHA-256 `023d683ea0d64868405f59c9a3d1150d417d0cd8ea6cc755bfefd751b4b321d1`. Connected, Idle, Alarms and Connection fit. Machine SD starts at the scroll edge.

Historical desktop Printer browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected, Idle and five navigation choices fit.

The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.
