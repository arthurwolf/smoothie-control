# Feed override

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `dd3f87585b60d02a697195d84636e1f3b18fb3bc7f3f222e07f08c92550d919d`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Browser initial 1280×720 desktop

All five percentage presets fit with separate spacing. The reported override is unset. Precision adjustment, the profile-limit note and the fixed footer remain readable. This was a visual assessment of the historical initial frame. No machine action was invoked.

[Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`.

## Browser initial 256×144 compact

Precision adjustment, the unset reading and 50% fit. The historical down-scroll cue overlaps the partially visible 75% label at the bottom. Check this consumer with the current shared scroll-indicator repair. No machine action was invoked.

[Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7acfd2eb353e9618cba19cfb4f9a6de3dbefb26134bb6b57e2869458665d5646`.

## Rebuilt compact replay pending

The historical capture ledger identifies both the Feed alias (`feed.yaml`) and the parameterized `override-overview.yaml` runtime route. A rebuilt replay must select the alias, wait for the runtime route with zero pending work, and compare the scroll cue bounds with the clipped preset rows. The initial scratch replay retained a wait for the Jog route, so its timeout says nothing about Feed. Two retries with the correct route were interrupted by Chromium closing before a settled frame was collected. Current verification of the historical overlap remains open. See the [shared scroll-indicator repair](../host/shared-scroll-indicator.md) for verified consumers.

### Rebuilt compact result

Playwright's installed standalone Chromium headless shell completed the same replay against browser receipt `c5c5fb18aa344e68bcd85477892558b6`. The synthetic Smoothieware GLCD Feed alias settled to `override-overview.yaml` at 256×144 with zero pending work. JPEG SHA-256 `c4e2c893f69eed4c28b79743010022fbf5926bb36087a5861d92c32300a604dc`.

The 50% preset is fully readable. The 75% row starts at y=110.8125 and runs behind the scroller's clipped edge. The bottom marker bounds are x=114–142 and y=118–124. The image still shows a fragment of the 75% caption immediately above the cue, which can look like overlap even if the marker and effective text clip do not intersect. Inspect the effective clip and scroll the row fully into view to distinguish a marker collision from a partial caption during continuous scroll. No machine actions were invoked.

The rebuilt geometry confirms zero overlap. The initial 75% row clips from y=110.8125 through y=118, where the reserved marker strip begins. A downward wheel event of 45 browser pixels moves the row to y=80.8125–98.8125. Its whole 18 px row is then visible, and the screenshot shows the complete caption. Back and Stop stay at y=125–143 with unchanged bounds. The initial fragment is the scroller's partial next row. No values were selected and no machine requests were sent.

| State | PNG SHA-256 |
| --- | --- |
| Initial | `6c188f978c451cb113afe71cc003bc29a4ece21ceeb0c9bd8ad334b08233e8e5` |
| After wheel scroll | `a47d61f803b9b1ff80b0c138d5f0b260d743cb687979ff2d8414522c86cf0e32` |
