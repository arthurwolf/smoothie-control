# Output editors

The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open.

| Preview | JPEG SHA-256 | Matching review |
| --- | --- | --- |
| 360×360 round | `bbff95a9ffdb4661340f8d2c7e1a0d9edb87ce94893ddd04447761cc223f38e3` | [Reviewed frame](../universal-large/output-editors.md) |

Historical 144p browser replay JPEG SHA-256 `40f4ebfe33859b7ae6d2e6ea2bc9eaeab11e2b2398837d9fb8ac8f9cf61f4092` for lathe. The initial viewport is byte-identical to the frame documented in the [smoothie-glcd output-editors review](../smoothie-glcd/output-editors.md). Interaction is tracked separately.

Historical desktop Lathe browser replay JPEG SHA-256 `aea78a1b17f4f7893930ab4790f9b8d81d8e3e52fc5abcc2d9aca3be36ac1c6f`. All five output destinations fit.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `5ca30de9094a8bc41f625abf39784b3de0659e203da951f1980b77dafa02fecb`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `341364db65cd8e38a39b85cc10ed6c13c78127e768a05ded708d76785dd1986f`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
