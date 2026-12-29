# 516-3 · Native passive P8 Display settings · R5

Status: Ready for review · independent actual native visual scoped PASS · no deployment.

At 640 × 172, all ten native frames passed; that is the only P8 viewport checked here, with no physical-device test.

| Stable item | Exact state / view | Before | Candidate |
| --- | --- | --- | --- |
| P8N1 | Unavailable storage · entry | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/before-unavailable-entry.png>) | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/candidate-unavailable-entry.png>) |
| P8N2 | Unavailable storage · scrolled last setting | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/before-unavailable-last-setting.png>) | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/candidate-unavailable-last-setting.png>) |
| P8N3 | Storage available | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/before-available-entry.png>) | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/candidate-available-entry.png>) |
| P8N4 | Storage status missing | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/before-missing-entry.png>) | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/candidate-missing-entry.png>) |
| P8N5 | Storage restored | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/before-restored-entry.png>) | [Actual](<control-native-passive-p8-516-3-r5-2026-12-27/actual/native-output/candidate-restored-entry.png>) |

## P8N1 – P8N2

The unavailable-storage warning is shorter and amber in the candidate: “Changes last until restart.” The shorter warning still tells you what happens at restart, but no longer says storage is unavailable; the brightness thumb and value also shift a little to the right.

In both unavailable versions, Sound is cut off at first; two scrolls bring both switches fully into view and clip the preceding Bright/Timeout row at the top.

- Entry changed pixels: 9,500 of 110,080; x 8–553, y 40–153.
- Last-setting changed pixels: 1,767 of 110,080; x 94–241, y 38–69.

## P8N3 – P8N5

Available, missing and restored each have an identical before/after PNG, with no change to the Back, Home or Stop sidebar.

## Exact evidence

| Field | Result |
| --- | --- |
| R5 source seal | `1dfce3d96b778a2cb3ec75fb458b2877ba65351ab6dc4508eaa4ba14b2bb93d7` |
| Actual native verification | [Ten results](control-native-passive-p8-516-3-r5-2026-12-27/proof/ACTUAL-VERIFY.json), SHA-256 `13ed98b0fd8176544f55e55b8acd1470271b785b27b9ca4e5b9a6eebbc46fee3` |
| Terminal result | [Exact terminal receipt](control-native-passive-p8-516-3-r5-2026-12-27/proof/ACTUAL-TERMINAL-RECEIPT.json), exit 0, PID and cgroup absent |
| Independent visual QC | [Evidence](control-native-passive-p8-516-3-r5-2026-12-27/proof/INDEPENDENT-VISUAL-QC.json), scope limited to these actual images |
| Archive | [Exact inventory](control-native-passive-p8-516-3-r5-2026-12-27/proof/ARCHIVE-MANIFEST.json), 31 native outputs, 10 PNGs |
| Writing review | [Four variants, three votes and final wording](control-native-passive-p8-516-3-r5-2026-12-27/proof/PROSE-REVIEW.json) |
| Original user prompts | [Exact messages](control-native-passive-p8-516-3-r5-2026-12-27/proof/PROMPT-RECORD.json) |
| Physical device, other sizes, live storage persistence | Not tested in R5 |
| User approval / production deployment | Not performed |
| HTML review page | Static asset/link/anchor audit only; browser rendering not performed |
