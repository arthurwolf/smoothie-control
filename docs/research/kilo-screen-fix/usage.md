# Draft screen fixer

Use the [repair guide](../../screen-repair.md) to decide what deserves a trial. This experiment handles only presentation changes to the scrolling task body, including a narrow root on small interfaces. It has no apply mode. Every invocation creates a private directory under `/tmp` and prints its path as the first JSON line.

## Which prompt to use

- Use [grouped-prompt.txt](grouped-prompt.txt) for one design pass by filename. Supply the packet described in the [repair guide](../../screen-repair.md#feedback-evidence-index). It replaces the Job recovery specific instructions for future batches. The [historical packet](../grouped-job-recovery/rules.txt) stays with its original results. The grouped worker returns proposed edits. The candidate runner below does not execute this prompt.
- The [review prompt](../kilo-screen-review/review-prompt.txt) is loaded by the screen capture code for single-image diagnosis. The candidate runner loads [choose.txt](choose.txt) and matching [examples](examples.json) to select among locally rendered alternatives. Preserve their different response formats. Start a fresh run for updated instructions. Both runners include the prompt in the cache key.
- Recheck each changed root and theme locally. Compare the smallest and largest renders and the visible route before and after navigation. Separate layout edits from fixture, formatting, component, navigation, capability and catalogue issues. A model keep cannot close those issues.

## Run

From the repository root, set `BUNDLE` to an existing trusted `screen-review-bundle/capture.js` built with the checked-out engine. The runner compares the adjacent engine with the repository module. Set `CHROME` to an installed Chromium executable. Use the same model-scanner checkout, paid proxy database and scan file as the [review runner](../kilo-screen-review/full-run-plan.md).

```sh
background-run bun docs/research/kilo-screen-fix/draft.ts --bundle "$BUNDLE" --chromium "$CHROME" --limit 1
background-run bun docs/research/kilo-screen-fix/draft.ts --bundle "$BUNDLE" --chromium "$CHROME" --live
```

The first command renders alternatives offline. The second runs the fixed ten-case pilot through free visual models. For another bounded set, repeat `--route examples/interface-sets/cnc/heaters.yaml` with other machine entry paths. The default limit is ten. Only use routes whose rendered synthetic output is safe to share. If the renderer is missing, build the review capture with the project's remote build service using the inputs in `full-review.ts` and the script `web/scripts/build-screen-review-capture.sh`.

For a reproducible fresh draw, add `--seed layout-trial-2 --limit 10` instead of specifying routes. Change the seed for another draw. Ranking uses the hash of seed, newline and task filename, then the same ranking of family paths within a task. Excludes metadata and repeated destinations. The [December follow-up](../screen-layout-trials.html) used a separately frozen Python draw to keep the 50 reviewed tasks out of the test. Its exact routes and original seed are in the report.

The report generator uses Python 3 with Pillow, NumPy and SciPy to compute exact differences locally. Hover or focus the After image, or select Show boxes to pin the outlines. Each alternate has its own same-size original.

Open `index.html` in the printed directory. Each numbered folder holds the original and trial images at two widths, the selected resolved document in `draft.yaml` and a decision record in `result.json`. An unchanged draft is a copy of the input. A modified draft is reserialized, so compare the structured edit list rather than line counts. A successful render is only evidence about that fixture and geometry. No production screen, machine, connection or ongoing review job is required.

## Spend model calls on differences

1. Resolve aliases and parameters locally. Use the same synthetic snapshot and production renderer for each candidate. The fixed pilot references the [independent draw](../../panel-random-check/sample.json) by index. The test deliberately includes promising cases and controls. It is not a new random survey.
2. Generate variants using [recipes](recipes.ts). The model cannot issue shell commands or patch arbitrary fields. The 14 recipes can change height, gap, padding, group justification, caption alignment, icon stacking, text role and background. A final job-cancellation request excludes that body. All other data survives a YAML round trip. A failed parse or render is an error, never a successful keep.
3. Filter duplicate primary images, lost full visibility, changes to content or focus, new button overlap and newly stacked short buttons. Keep at most three alternatives beside the original, ranked by the increase in complete targets across both sizes. Record deferred choices separately. The second width is a local check. The model sees only the primary-size images, two sets of button counts, the [brief](choose.txt) and relevant [examples](examples.json). No candidate means zero inference calls.
4. The paid-proxy adapter retries with backoff and fails closed. Use the current scanner's free visual recommendation with vision-capable fallbacks. Text-only routes cannot compare pictures. Responses must select one offered name with a reason. An invalid result cannot write a model-generated file path.
5. Use `--reuse` with a trusted previous output directory to reuse exact prompt, option and image matches. A new run still renders and validates its own candidates. The cache represents a visual preference, so it can be reused across aliases or model changes. Omit the flag for an independent judgement. Successful response usage excludes missing provider figures and failed attempts.
6. Review both sizes yourself before considering a rule. The current checks cannot prove line breaks, switch alignment, gesture behavior, command semantics, offscreen reachability or device usability. For the next batch group by actual structure, test counterexamples and promote repeated wins to shared authoring code. Recheck all consumers locally. Avoid spending one call per alias, parameter and display.

Run the structural checks with `background-run bun test docs/research/kilo-screen-fix/recipes.test.ts docs/research/kilo-screen-review/case-source.test.ts`.

## Pilot assessment, 2026-12-13

The ten cases used the same synthetic snapshot, four-way key hints and package themes. Nine had 480 × 480 and 360 × 320 checks. The large interface used 800 × 480 and 640 × 400. Each choice compared actual frame images at the first size. The second size was inspected locally. This is a feasibility test, with no estimate of success on unseen tasks.

| Task | Final result | Independent assessment |
|---|---|---|
| Heaters | Keep | A 56 px row still has an inline icon and label and gives more touch area. Worth trying on the panel. The 76 px option stacks them. |
| Fans | Keep | Moderate growth also fits here. A larger button does not enlarge the toggle itself. Test each hit region before generalizing. |
| Spindles | Keep | One taller row still leaves a mostly blank page. The model called a physical key hint a dropdown. Verify its interpretation. |
| Workspace guide | Keep | The 64 px alternative loses a readable fourth caption on the small view. Counting complete rectangles alone missed this. |
| Info | Center stacked icons | Both short choices become centered groups on both displays. The two commands, order and footer are unchanged. This is the strongest candidate. |
| Settings | Keep | Disagree on the small view. The 6 px gap reveals one more complete target. Full button counts including the footer change from 7 to 8. At 480 px both have 10. |
| More controls | Local rejection | Stacked captions fail the height check on the small panel. Tighter spacing gains no full button. |
| Configuration | No candidate | The grid already uses centered icons and captions. |
| G59.2 | Local rejection | The primary issue is context and hierarchy. Compressing gaps gains no complete target. |
| Cancel job | No candidate | Preserve the separate choices and consequence. This experiment does not redesign confirmations. |

The initial Heaters calibration used 1,937 tokens. After adding moderate growth, eight successful comparisons used 20,370 tokens and two screens needed no call. A second pass ruled out compact spacing when neither size gained a complete button and supplied counts otherwise. It reused five exact answers, skipped four cases and used 1,888 new tokens on Settings. Total reported usage was 24,195 tokens across ten successful calls including calibration and retest. All used the free Nemotron 3.5 Super VL route with zero reported provider cost. Free service availability can change.

For a fresh pass with these final rules the six retained answers account for 15,852 tokens. This is historical usage, not a budget guarantee. Inspect the proposed edits before promotion. Measure caption visibility separately from hit area and consider an explicit small-size rule for Settings. Never infer that a model keep, an uncovered page or a local rejection means the screen is finished.

## Follow-up with 14 transformations

The [ten reserved cases](../screen-layout-trials.html#trial) produced two clear improvements, one mixed result and one minor change. Five originals won the vote and one had no distinct primary alternative. The nine decisions account for 38,965 tokens. An earlier coordinate grid comparison used another 3,105. Compact JSON serialization for changed YAML drafts fixed three parser or size failures. Six cached decisions matched the new inputs.

Review the second size before adopting a draft. In Print monitor, Dense restored the full Cancel caption without changing the count of whole buttons. In Work coordinate systems, Compact recovered two whole buttons on the shorter view even though the model voted to keep the original. Check the smaller view whenever the model overlooks a measured gain.
