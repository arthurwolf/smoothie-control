# Control schemes, key hints and scroll indicators (v0.1)

Status: design for implementation in BOTH cores (`packages/core` TypeScript, `native/core` C++) and both hosts (browser, ESP32).
Rule (CLAUDE.md "one engine"): everything below is computed by the engine; hosts only translate hardware into events and paint the
frame. Hosts never draw hints or indicators themselves. Arithmetic uses only `+ - * /`, comparisons and the shared 1/64 `snap`;
no `sin`, no `pow` (C++ is built with `-ffp-contract=off`).

## 1. Decoration layer

The frame gets a top layer of **decoration nodes** appended after all content nodes (and after overlays), in a fixed order:
first every `~hint.*` node by owner paint order (index in the frame's content nodes), then every `~more.*` node by owner paint order
(an owner's sides in the order `top`, `bottom`, `left`, `right`). Both are computed in `build_scene` after layout, before `dirty_regions`.
A decoration node is an ordinary `RenderNode`:

- `kind: "canvas"`, `id` starts with `~` (`~hint.<node id>`, `~more.<node id>.<side>`), `draw` filled by the engine in **node-local coordinates**
  (origin = `bounds.x, bounds.y`), `bounds` = the full rectangle the primitives use, `clip = intersect(bounds, owner.clip)` (the node is omitted when that
  clip has zero width or height), `style` = `{foreground: <owner resolved foreground, "#ffffff" when absent>, background: "#00000000"}`,
  `interaction: {enabled:false, focused:false, pressed:false, busy:false, unknown:false}`, `a11y: {label: "", role: "presentation"}`.
- New optional field `RenderNode.decoration?: true` (C++ `bool decoration`) marks them. Disabled interaction already removes them from
  focus order and hit testing; renderers draw them like any canvas node. Screen readers skip nodes with `decoration`.
- Hosts that serialize frames (parity traces) include them; their `draw` lists must be identical in both cores.
- Colors: the owner foreground parsed as `#rrggbb[aa]` with its alpha byte **replaced** by the given byte and written as lower-case `#rrggbbaa`
  (unparsable foreground: `#ffffff`). Alpha 255 would be written without the suffix but never occurs (bytes used: 0x38, 0x59, 0xb3).
- Every emitted coordinate, size and radius is passed through `snap` (1/64 units) exactly once, computed from the unsnapped doubles as written below.

## 2. Control schemes

`Viewport`-independent runtime setting `controls: "none" | "encoder" | "cross" | "two_button"` (default `none`).

- Contract: `ControlScheme` type, `RuntimeConfig.controls?`, and `CoreEvent {kind:"controls_changed", scheme}` (C++ `ControlsChanged`).
  Changing the scheme rebuilds the frame. `none` shows no scheme-specific hints. Hosts can still dispatch configured auxiliary controls.
- A host that declared both `input_touch` and `input_keyboard` capabilities can report their current detected availability with `CoreEvent {kind:"input_availability_changed", touch, keyboard}` (C++ `InputAvailabilityChanged`). Both fields must be booleans. Missing declarations or malformed fields fail with `invalid_config` without changing the runtime. The event invalidates capability bindings on active and suspended screens and reevaluates screen requirements without replacing an otherwise valid screen or its draft. Existing `inputs.touch` and `inputs.keyboard` settings can override detection; the event reports detection, not a physical safety guarantee. The host owns input cancellation and revocation when a device is lost.
- Event mapping done by hosts (the engine only defines events):
  | scheme | physical control | engine event |
  |---|---|---|
  | encoder | rotate clockwise / counter-clockwise (browser: ArrowDown / ArrowUp) | `focus_next` / `focus_previous` with `source:"encoder"` |
  | encoder | click, back buttons | `activate`, `back` |
  | cross | up, down, left, right | **new** `focus_move` with `direction` |
  | cross | click, back | `activate`, `back` |
  | two_button | next | `focus_next` |
  | two_button | click | `activate` |
  | two_button | optional dedicated Back button | `back` |
  | two_button | next and click held together | `back` (the hosts detect the chord; neither single event is sent for the chord) |
- `controls_changed` with an unknown scheme fails with `invalid_config` and changes nothing. The event dispatcher rejects a `focus_move` whose direction is not one of the four (`invalid_content`).
- New `InputEvent` kind `{kind:"focus_move"; direction:"up"|"down"|"left"|"right"}` (repeatable like `focus_next`; same repeat gate signature
  uses the direction). The router runs `spatial_target` (section 3); if there is none, focus does not change. In `cross` scheme the
  legacy arrow `key` events are not used by the browser host any more (it sends `focus_move`); in other schemes arrow `key` events keep the existing `Tab`-like behaviour.
- Browser keys: arrows (cross: the 4 directions; encoder: ArrowUp/ArrowDown rotate, left/right ignored; two_button: any arrow = next),
  Space/Enter = click, Backspace/Escape = back.
- On the focused browser surface without a simulated controller, arrows send `focus_move`.
  Left and right retain `adjust` on number inputs, toggles, lists and interactive drawing surfaces.
  Native text editing owns its cursor keys. Tab and Shift+Tab traverse controls sequentially and leave at either end.
  A simulated encoder or two-button controller keeps its own key mapping above.

### 2.1 Reserved hint gutter (`content_inset_right`)

While `controls != "none"`, enabled `button`, `toggle`, `text_input` and `number_input` RenderNodes reserve `content_inset_right` (px): `snap(cap + 6 + 2)`, where `cap = snap(min(16, max(8, floor(clipped_height - 8))))` is the key-cap size of section 4. The value is constant whether or not a hint is currently shown, so labels never jitter as focus moves. Nodes whose clipped width is below three gutters, disabled nodes, decorations and all other kinds get no field (absent = 0). Hosts keep the node background at full size and paint its content within the inset. Editable fields reserve at least their ordinary padding. The inset is computed by `apply_hint_gutter` and participates in dirty-region comparison.

## 3. Spatial target

`spatial_target(frame, order, focus, direction)`: candidates are the ids of the focus order (section 7: visible, or scrolled out of a scroll window) other than `focus`.
Use the centers `c = (bounds.x + bounds.width/2, bounds.y + bounds.height/2)` of node `bounds` (not clips).
For `direction` the primary axis delta `p` (up: `fy - cy`; down: `cy - fy`; left: `fx - cx`; right: `cx - fx`) must be `> 1/64`
(strictly; exactly 1/64 does not qualify); the secondary delta `s = |other axis difference|`. Score `p + 2*s`; lowest score wins; ties go to the
earlier index in the focus order (candidates are scanned in order and a candidate replaces the best only when its score is strictly lower).
No focus (or a focus that is not a frame node): `down`/`right` choose the first node of the order, `up`/`left` the last. Returns undefined when nothing qualifies.
The router leaves focus unchanged on undefined. `focus_move` is repeatable: the repeat gate signature is `focus_move:<source>:<direction>`
(delay 350 ms, interval 80 ms, as for `focus_next`).

## 4. Key hints for reachable controls

Computed when `controls != none`. The focus is the router's focus if it is in the focus order, otherwise undefined (then the hints show what the first move reaches).
Hint directions are tried in the order below; each target node gets at most ONE hint (first claimed wins), and the focused node itself is never hinted:

- `cross`: `up`, `down`, `left`, `right` each map to `spatial_target`; hint glyph = triangle pointing that way.
- `encoder`: only when the focus order has at least 2 nodes. `next` = `move_focus(order, focus, +1)` gets glyph `cw`, `previous` = `move_focus(order, focus, -1)` gets glyph `ccw`.
- `two_button`: `move_focus(order, focus, +1)` gets glyph `next`.

Placement (one `~hint.<id>` node per hinted target, owner = the target):
- Omit the hint on a canvas with no authored events. The canvas remains in the focus order, so keyboard and panel controls can still reveal passive artwork inside a scroll area.
- `c = intersect(owner.bounds, owner.clip)`; omit when empty. Size `s = snap(min(16, max(8, floor(c.height - 8))))`. Omit the badge when `c.width < s + 6`. Focus order and directional targets stay the same.
- Square `bounds = {x: snap(c.x + c.width - 6 - s), y: snap(c.y + c.height/2 - s/2), width: s, height: s}`; `clip = intersect(bounds, owner.clip)`.
- An interactive canvas may reserve its bottom-right corner for the badge with `extensions: {"smoothie-control:hint-placement": "bottom-right"}`. When `c.height >= s + 6`, its badge instead uses `y = snap(c.y + c.height - 6 - s)`; otherwise it retains the centered placement. Authors must keep that corner clear of meaningful content.
- `draw` (local coordinates): first a key cap `rounded_rect {x:0, y:0, width:s, height:s, radius:snap(s/4)}` with color alpha `0x38`, then the glyph primitives with alpha `0xb3`.
  `rounded_rect` outline is not available, so the cap is a fill. Never tinted by focus.
- Paint the badge over the owner's background and below its foreground. When there is no reserved gutter and the owner can display a caption, divide both alpha bytes by three using integer division.

Glyph geometry, `s` the snapped size; unsnapped doubles `m = s/2`, `a = s*0.22`, `r = s*0.28`, `t = s*0.12`, `d = s*0.16`, `h = s*0.1`, `g = s*0.08`.
`P(x,y)` = point `{x: snap(x), y: snap(y)}`. Triangles list apex first.

| glyph | primitives (in order) |
|---|---|
| `up` | triangle `P(m, m-r)`, `P(m-r, m+a)`, `P(m+r, m+a)` |
| `down` | triangle `P(m, m+r)`, `P(m-r, m-a)`, `P(m+r, m-a)` |
| `left` | triangle `P(m-r, m)`, `P(m+a, m-r)`, `P(m+a, m+r)` |
| `right` | triangle `P(m+r, m)`, `P(m-a, m-r)`, `P(m-a, m+r)` |
| `cw` | triangle `P(m, m+r+d)`, `P(m-r, m-a+d)`, `P(m+r, m-a+d)`; then `ring {x:snap(m), y:snap(m), radius:snap(r), thickness:snap(t), start_angle:180, end_angle:360}` (upper half arc) |
| `ccw` | triangle `P(m, m-r-d)`, `P(m-r, m+a-d)`, `P(m+r, m+a-d)`; then `ring {x:snap(m), y:snap(m), radius:snap(r), thickness:snap(t), start_angle:0, end_angle:180}` (lower half arc) |
| `next` | triangle `P(m+r-h, m)`, `P(m-a-h, m-r)`, `P(m-a-h, m+r)`; then `rect {x:snap(m+r-h+g), y:snap(m-r), width:snap(t), height:snap(r*2)}` |

(The rotate hint uses the `ring` primitive, which draws a stroked arc, instead of the filled-pie `arc` primitive; angles are degrees clockwise from +x in screen space.)
Worked values for `s = 16` are in the unit tests (`086-controls-indicators.test.ts`), e.g. `up` = `(8, 3.515625) (3.515625, 11.515625) (12.484375, 11.515625)`.

## 5. Scroll-more indicators

Emit a disabled `~more.<id>.<side>` canvas for each hidden side that can display a marker, in top, bottom, left, right order.

- Measure the flow in the original padded inner box. A scroll axis has geometric overflow if the measured extent exceeds that box by more than 1/64 px.
  A windowed list also has hidden items before the window when `window_start > 0`, or after it when `window_start + window_size < items.length`.
- Reserve 6 px at both ends of each overflowing axis if that dimension exceeds 18 px. A windowed list with hidden items also reserves the vertical space.
  Measure overflow before reserving the space. Translate flow children by the leading inset, and use the smaller window for flow clipping, offset clamping and focus reveal.
  Absolutely positioned children stay fixed. The list's own painted rows use its bounds inset by the vertical gutters.
- A scroll container has hidden leading content when its offset exceeds 1/64 px. It has hidden trailing content when its extent minus its reduced window size and offset exceeds 1/64 px.
  Union these sides with those of the list item window where applicable.
- The marker is a 28×6 px travel strip at the center of the corresponding edge of the original padded inner box, rotated for left and right.
  Skip a marker if the edge is shorter than 28 px or its strip is fully clipped by the owner or an ancestor.
- The pill is 28×5 px, with radius 2.5 px and foreground alpha `0x59`. It rests 1 px inside the edge and moves outward by `snap(e)`.
  For a 500 ms period, `phase = (now_ms mod 500) / 500`, `w = 1 - |2*phase - 1|`, and `e = w < 0.5 ? 2*w*w : 1 - 2*(1-w)*(1-w)`.
  The centered chevron points outward, with half width 4 px, half height 1 px, stroke 1 px and foreground alpha `0xb3`.
- A screen whose current frame has any `~more` node requests an animation rate of `min(20, limits.max_animation_fps)` fps (section 10.1 of components-v0.1);
  the screen's own `animate` request is combined by `max` after each is capped by `max_animation_fps`. Hosts raise `max_animation_fps` to 20 (browser) / 20 (firmware).
  The frame interval is `floor(1000/fps)` = 50 ms; ticks rebuild the frame at most once per interval, which is what advances the blip.
- Pointer hit testing and focus ignore them (they are disabled canvases).

## 6. Hit test region

Round viewports in `chord` and `fractal` modes use the full circle for pointer hit testing.
The engine uses the centre and radius calculated by `round_geometry` and accepts a pointer when
`dx*dx + dy*dy <= r*r`. Node bounds and clips still govern which control receives the event.
Round viewports in `safe_square` mode and rectangular viewports use their safe rectangle with half-open edges.

## 7. Verification

- TypeScript unit tests per section; a fixture `contracts/fixtures/components/controls-*.json` per scheme comparing the native frame (decoration
  nodes and `draw`) with TypeScript; the parity trace test must include a scheme change and a scrolled list.
- Browser: the controls card sends exactly the table in section 2; screenshots per scheme.
- ESP32: firmware maps its encoder / buttons to the same events, configures `controls` from the board profile, applies the two-button chord, and raises `max_animation_fps`.

## 7. Focus reveal and scroll-following focus

Hidden entries must be reachable. A long list in a scroll container shows only a window; every key, button, encoder and joystick user steps through all of it, a wheel or swipe user scrolls it, and the two never fight.

A wheel over a visible disabled child can scroll its nearest enabled scroll ancestor. The disabled child remains outside the focus order and receives no activation or adjustment.

**Focus order.** `focus_order` keeps an enabled interactive node when its `clip` has positive width and height, **or** when its `bounds` have positive width and height and one of its ancestors has `layout.overflow == "scroll"` and a `clip` with positive width and height (the node is only scrolled out of the window). Nodes hidden by `overflow: clip`, collapsed to zero size, or inside a zero-size window stay out. Hit testing, key hints (`c` empty is omitted) and scroll-more indicators are unchanged.

**Reveal on focus move.** When a dispatched input is not a `pointer_*` event and it changes the router's `focus_id` to a node, the next scene build reveals that node. An accepted explicit `focus` request also reveals the node if it already has focus. For either case: after layout, for each ancestor with `overflow == "scroll"`, innermost first, with `rect` the node's `bounds` (shifted by the offsets already applied for inner ancestors in this pass), `window` the ancestor's `bounds` minus its `padding` (width and height = the layout's `inner_width`/`inner_height`) and, per axis (`start`, `size` of `rect`; `w0`, `ws` of `window`; `offset` the current scroll offset; `margin_max = 8`):

- `free = ws - size`; if `free <= 0`: `new = offset + (start - w0)` (align the leading edge).
- otherwise `m = min(margin_max, free/2)`, `low = w0 + m`, `high = w0 + ws - m`; `start < low` gives `new = offset + (start - low)`; `start + size > high` gives `new = offset + (start + size - high)`; otherwise `new = offset` (already comfortably visible).
- `new = snap(clamp(new, 0, extent - inner))`. Clamping makes the first and last entry land flush with the content edge, so the matching scroll-more indicator disappears when nothing more is hidden.

If any offset changed, the scene is laid out once more (offsets are exact, so one extra pass settles it); `rect` of the next outer ancestor moves by the applied change. Not revealing: `pointer_*`, `scroll`, `activate`, text and adjust events, and directional or sequential focus moves that leave `focus_id` unchanged. Windowed `list` nodes and the initial focus on screen load are not covered.

A button may set the `smoothie-control:focus-context` node extension to the ID of sibling text. When the text is present with positive geometry, each scroll ancestor uses the union of the button and text bounds if that rectangle fits its window on both axes. If the context is absent, invalid or too large, that ancestor reveals the button normally. The extension adds no focus stop and does not change activation or pointer scrolling.

**Reading regions.** A vertically scrolling container with `a11y.role: region` and an accessible name enters the focus order when its text extends beyond the visible window. While it has focus, forward and reverse physical navigation scroll by three quarters of the window, leaving overlap between reads. At either extent, the next step in that direction resumes ordinary traversal. Activation on the region itself has no effect, and Back stays available. Pointer scrolling follows the ordinary scroll path.

**Focus follows scroll.** When a dispatched event routes a `scroll` and the focused node's `clip` is empty (it scrolled out of its window), the same scene build gives focus to another focus-order node under the focused node's nearest scroll container whose `clip` is non-empty. A node whose clip equals its bounds (fully visible) beats a partly visible one; among equals the smallest squared distance between `bounds` centers to the old focus wins, ties keep the earlier focus-order index. With no candidate focus is unchanged. A focused node that stays at least partly visible keeps focus. The frame's `focus_id`, the nodes' `interaction.focused` and the key hints use the new focus; hosts read it from the frame.

Both cores implement this identically (`layout/reveal.ts` / `reveal.cpp`; `input/focus.ts` / `input.cpp`); the parity trace includes a long scrolled list stepped through with focus moves and a wheel scroll.
