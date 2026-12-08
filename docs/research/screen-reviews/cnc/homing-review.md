# CNC — Homing review

The browser qualification capture for `examples/interface-sets/cnc/homing-review.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `0fc1fa17f682e8a130eb726501fd5863d21dd0dde79b4dea8b97fb5835f6eeb8`.

The header renders as “Before…” and the first card shows the complete “Before homing” title. The first inspection instruction wraps cleanly. The scroll indicator overlays the next partially visible action. Verify that focus reveals that action without moving the Back or Stop buttons.

This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending.

## Additional browser sizes

Compact shows the full header and first inspection card, and clips the following action. Wide exposes the action below the instruction with the footer visible. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `3c02b6c983e94b31a5e0746e50433caf0474b49229b3bf607c0244e98dfeeaf6`
- 720p original scene JPEG SHA-256 `66826f51d52e8d921dc4607c5b45c65e2e850afaf457f7cb04d8de7ed8590e63`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The historical heading ellipsizes and repeats on the first card. The inspection step fits and the next action intersects the scroll marker. JPEG SHA-256 `b20e39fd25fc3a2fdc14d1ad5c86656abf11b5a9ba44784b96751665e80af392`.

The [current motion guide review](../inventory/motion-workflow.md) records the destination and constrained layout checks.
