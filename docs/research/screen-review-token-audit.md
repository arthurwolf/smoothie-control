# Smoothie Control screen review token audit

## Historical usage

The parent transcript is `/home/arthur/.codex/sessions/2026/11/24/rollout-2026-11-24T04-26-43-01a20b97-6da4-7901-b3b3-16734cede117.jsonl`. The execution request is line 539 and the pause request is line 41048. Subtract the cumulative usage records at lines 534 and 41039 to isolate that interval.

| Parent transcript meter | During execution |
| --- | ---: |
| Input, including cache hits | 1,009,046,860 |
| Cached input | 1,001,810,176 |
| Fresh input | 7,236,684 |
| Output | 1,226,824 |
| Reasoning tokens within output | 130,543 |
| Account weekly meter in the same reset window | 1% → 23% |

The account meter moved 22 percentage points during this interval. It includes account activity outside this transcript. The token delta measures the parent transcript only and does not add child sessions again. Raw totals include repeated context and do not provide a billing or weekly-quota conversion.

The review used retained browser captures, native renders, exact-image reuse, repeated focused visual comparisons, and remote build and interaction checks. For examples see the first image inspection at line 736, the first compaction at 1048 and the monitor wait at 1059. A call-name and command-text census within the interval found 4013 shell-classified calls, 830 session-read calls, 620 view-image-bearing calls, 73 monitor-wait-bearing calls, and 25 compactions. Those categories count calls, including mixed work. The phase includes both visual review and the cost of repair, engineering and verification.

## Blind review pilot

A–E are gallery screenshots 02-before, 07-before, 12-before, 19-before and 13-after. A is the brightness footer collision, B the Media label collision, C the overlapping Busy and opener labels, D the clipped Print from media title or redundant scroll instruction, and E an adaptive-keypad negative control with no known blocking visual defect in the sampled state. Score one point for identifying the seeded defect in each of A–D or leaving E clear. A plausible new observation on E still requires independent reproduction. A wrong fix can accompany a correct identification, so these scores qualify findings only. The D finding was checked against the existing Printer demo Files review.

Each arm was one fresh worker, with the same five inputs except for packaging, crop and instruction variants. Workers had no access to the answer key. Model and low effort were checked in turn-context records. Totals include each worker's repeated context, tool calls and final response, and exclude parent setup and scoring. Cache warmth varied with run order. All measured weekly snapshots rounded to 0% in these runs.

| Method | Score | Input | Fresh input | Output | Total |
| --- | ---: | ---: | ---: | ---: | ---: |
| Separate full-frame calls, control | 4/5 | 287807 | 42559 | 615 | 288422 |
| Full frames batched in one image call | 3/5 | 122812 | 27836 | 419 | 123231 |
| Contact sheet only | 2/5 | 122742 | 1526 | 368 | 123110 |
| Fixed-region crop sheet | 2/5 | 122730 | 1514 | 376 | 123106 |
| Compact output, at most 12 words per row | 2/5 | 122752 | 1664 | 158 | 122910 |
| GPT-6 Luna, batched native frames | 3/5 | 79815 | 40647 | 349 | 80164 |
| Contact sheet with selective native escalation | 4/5 | 165478 | 2918 | 513 | 165991 |
| One-call native frames with a short answer and a brief checklist | 3/5 | 82042 | 1402 | 211 | 82253 |
| Known-region crops with complete frames for uncertain regions | 4/5 | 122755 | 1539 | 413 | 123168 |
| One-call native frames with an explicit visual checklist | 4/5 | 82264 | 1427 | 197 | 82461 |

The best general-purpose candidate is the one-call native-frame review with an explicit checklist. It removed a separate instruction-file turn, detected all four seeded defects and used 71% fewer raw worker tokens than the serial control. It flagged an unconfirmed spacing observation on E. The known-region crop arm matched the control's findings and kept E clear, with 57% fewer raw tokens versus serial. Use this crop method for known issue locations such as before/after repair checks. Its crops were selected with knowledge of the relevant screen regions. Exploratory whole-screen coverage still requires the whole frame. The fixed crop missed C entirely and induced a false clipping claim on E.

Simple batching removed four context replays but lost the clean-control match in this one run. Strict short answers saved only 261 generated tokens relative to the batched comparison and missed two seeded defects. Luna missed the brightness-footer collision. Its cache was colder than several Terra runs, so the fresh-token comparison cannot isolate model economics. The progressive reviewer escalated all five frames and still missed D, making the preliminary atlas an extra turn for this set.

For remaining work, use one call per batch of native frames, keep the short checklist in the assignment, require one observable finding or an explicit clean verdict, and keep uncertain observations in a separate verification queue. Use exact-image reuse for initial visual coverage while preserving route and interaction rows. Apply targeted crops to a verified shared repair. Keep ordinary capture, hash reconciliation and test result extraction deterministic. Recheck the pilot on another held-out set before treating its quality numbers as stable. The measured improvement applies to the visual-review loop. The weekly meter and the remaining cross-platform build and replay costs prevent extrapolating the 71% raw reduction to the whole goal.

## Worker transcript evidence
- `/root/audit_baseline` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-37-51-01a23be9-3f85-7b81-90be-e63ded9119cc.jsonl:55), final answer at line 54.
- `/root/audit_batch` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-37-56-01a23be9-52be-77b1-880a-0f7c30b09e85.jsonl:35), final answer at line 34.
- `/root/audit_atlas` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-38-01-01a23be9-672b-7653-b801-28eecdf613c7.jsonl:31), final answer at line 30.
- `/root/audit_crop` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-38-27-01a23be9-cd43-7ae2-afea-b5743b62d175.jsonl:31), final answer at line 30.
- `/root/audit_short` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-38-33-01a23be9-e196-7150-af15-dac10c96d550.jsonl:31), final answer at line 30.
- `/root/audit_luna` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-38-38-01a23be9-f4bc-7f50-be8e-cab8746cc504.jsonl:29), final answer at line 28.
- `/root/audit_escalate` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-38-58-01a23bea-44c4-75f3-9ec1-b30a4442c257.jsonl:44), final answer at line 43.
- `/root/audit_combined` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-39-29-01a23bea-bcef-7890-a8d1-49702185186e.jsonl:30), final answer at line 29.
- `/root/audit_safe_crop` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-39-59-01a23beb-31bf-71b0-a7fe-b3fa1ff28ead.jsonl:31), final answer at line 30.
- `/root/audit_rubric` — [transcript](/home/arthur/.codex/sessions/2026/12/03/rollout-2026-12-03T13-40-21-01a23beb-8968-7fe1-8489-b16114ac5258.jsonl:26), final answer at line 25.
