# Component documentation shots

Each library component page shows pictures of the real web renderer beside the YAML that made them.
Author `docs/ui-manual/shots/<kind>.yaml`; pictures are rendered remotely by `tools/shots/run.sh` (not by authors).

## File format (see shots/sparkline.yaml)
```yaml
kind: sparkline            # must equal the file name
shots:
  - id: sizes              # snake_case, unique in file
    title: Three sizes
    caption: One or two sentences saying what to look at.   # >= 10 chars
    theme: light           # light | cyberpunk-dark | blueprint-dark | material-dark
    viewport: {width: 420, height: 260, shape: rect}        # width 120..900, height 80..700, shape rect|round
    state_defaults: {}     # optional initial state
    container: {}          # optional layout override of the root column (default direction column, padding 12, gap 10)
    content: [ ...nodes ]  # non-empty; MUST include a node of this kind; other kinds allowed as neighbours
    after: []              # optional: {tap: node_id} {focus: node_id} {adjust: n} {wait_ms: n}
```
Check without a browser: `bun docs/ui-manual/tools/shots/check.ts <kind>` (JSON line per shot, exit 1 on problems).
Read `docs/ui-manual/pages/components/<kind>.md` for the kind's real options before writing.

## Rules
- 4 to 7 shots per kind, genuinely different: options/variants, themes (use all four across the set), sizes, one round
  and one portrait viewport where sensible, states (via state_defaults or after steps), and neighbour components.
- At least one shot shows the kind next to other components in a realistic panel context.
- Every node needs a unique `id`. Text ignores padding; single-line text needs `wrap: none` and `layout: {shrink: 0}`;
  column parents shrink children, so give heights/min sizes to content that must stay visible.
- No fake production data, secrets, or real brand claims; example values are fine.
- Edit only your own `shots/<kind>.yaml` files. Never touch pages (generated) or other kinds.

## Failure log
Append one JSON line per problem you could not solve to the tracking file you are given:
`{"kind":"...","shot":"id or null","problem":"what failed","tried":"what you tried","needs":"sonnet|opus"}`
Do not give up silently and do not ship a shot whose checker result is not ok.
