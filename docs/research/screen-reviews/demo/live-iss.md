# Printer demo — Live iss

## Live data states

The current engine reproduced 20 failures across five effective layouts. An older successful update took precedence after Live data was switched off, the map stayed visible when the network went offline, and absent values appeared as zero coordinates and a zero crew count. The demo generator now gives the off setting priority, requires connectivity before showing data, and shows a dash for missing readings. A plotted position requires both coordinates. Valid zero coordinates and a zero crew count still display as zero.

The regenerated screen passed 35 synthetic host-state cases at 256×144, 360×360 round, 172×640, 800×480 and 1280×720. The seven cases covered off while online, off while offline, offline with stale data, loading, failure, a partial response and valid zero values. No live service was contacted.

The production Chromium host loaded the revised YAML in an isolated local package at 256×144, 360×360 round and 800×480. Clicking Live data showed the off state and hid the connection prompt. Clicking again restored the prompt at every size. External requests were disabled for this replay.

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/live-iss.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `6432a501bf49b62ca11d729b31be23887834cb698ac2b259c1bc50e5260a172b`.

Needs internet is legible at rest. The two action rows share a single rounded background and have little visual separation; verify their bounds before changing the shared unavailable treatment.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The data state and both top actions fit partially. The final action is below the boundary. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `cd2c4813ab994acef38881c01d9c2b2e6f3e917ce2344a59d64bb611dadecc98`.
