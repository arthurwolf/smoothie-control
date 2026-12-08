# Health center

Source is `examples/interface-sets/universal/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5a5696335965b67c4bee726ad447ac9601d99b30267357f09016a72c3a0fbaad`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `85b67242bf9894291beb9c96a5de3e7c870579f8739b7b3c957f231be286a344`). The historical truncation did not reproduce with this build and fixture.

The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `05179daf911b50813c6c41f18c78d3d931b8271c103cdb79723b427cd4a2ce81`).

Historical compact Universal browser replay JPEG SHA-256 `28e8885cff143fe78722b06468dcf608b72dae11de8d3c72a73ace14817a040b`. Connection, Idle and two links fit. Machine SD starts at the scroll edge.

Historical desktop Universal browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected/idle cards and five destinations fit.

The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.
