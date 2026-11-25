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

### 2.1 Reserved hint gutter (`content_inset_right`)

While `controls != "none"`, every enabled `button` and `toggle` RenderNode carries `content_inset_right` (px): `snap(cap + 6 + 2)`, where `cap = snap(min(16, max(8, floor(clipped_height - 8))))` is the key-cap size of section 4. The value is constant whether or not a hint is currently shown, so labels never jitter as focus moves. Nodes whose clipped width is below three gutters, disabled nodes, decorations and all other kinds get no field (absent = 0). Hosts keep the node background at full size and lay out text and icon in the width minus the inset (browser: extra right padding and wrap width; ESP32: shrunken content area). Both cores compute it identically (`apply_hint_gutter`); it participates in dirty-region comparison.

## 3. Spatial target

`spatial_target(frame, order, focus, direction)`: candidates are the ids of the focus order (section 7: visible, or scrolled out of a scroll window) other than `focus`.
Use the centers `c = (bounds.x + bounds.width/2, bounds.y + bounds.height/2)` of node `bounds` (not clips).
For `direction` the primary axis delta `p` (up: `fy - cy`; down: `cy - fy`; left: `fx - cx`; right: `cx - fx`) must be `> 1/64`
(strictly; exactly 1/64 does not qualify); the secondary delta `s = |other axis difference|`. Score `p + 2*s`; lowest score wins; ties go to the
earlier index in the focus order (candidates are scanned in order and a candidate replaces the best only when its score is strictly lower).
No focus (or a focus that is not a frame node): `down`/`right` choose the first node of the order, `up`/`left` the last. Returns undefined when nothing qualifies.
The router leaves focus unchanged on undefined. `focus_move` is repeatable: the repeat gate signature is `focus_move:<source>:<direction>`
(delay 350 ms, interval 80 ms, as for `focus_next`).

## 4. Key hints (every focusable node shows how to reach it)

Computed when `controls != none`. The focus is the router's focus if it is in the focus order, otherwise undefined (then the hints show what the first move reaches).
Hint directions are tried in the order below; each target node gets at most ONE hint (first claimed wins), and the focused node itself is never hinted:

- `cross`: `up`, `down`, `left`, `right` each map to `spatial_target`; hint glyph = triangle pointing that way.
- `encoder`: only when the focus order has at least 2 nodes. `next` = `move_focus(order, focus, +1)` gets glyph `cw`, `previous` = `move_focus(order, focus, -1)` gets glyph `ccw`.
- `two_button`: `move_focus(order, focus, +1)` gets glyph `next`.

Placement (one `~hint.<id>` node per hinted target, owner = the target):
- `c = intersect(owner.bounds, owner.clip)`; omit when empty. Size `s = snap(min(16, max(8, floor(c.height - 8))))`.
- Square `bounds = {x: snap(c.x + c.width - 6 - s), y: snap(c.y + c.height/2 - s/2), width: s, height: s}`; `clip = intersect(bounds, owner.clip)`.
- `draw` (local coordinates): first a key cap `rounded_rect {x:0, y:0, width:s, height:s, radius:snap(s/4)}` with color alpha `0x38`, then the glyph primitives with alpha `0xb3`.
  `rounded_rect` outline is not available, so the cap is a fill. Never tinted by focus.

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

For every node that can scroll and has hidden content, emit one `~more.<id>.<side>` decoration per hidden side (`top`, `bottom`, `left`, `right`),
skipping owners whose clip has zero width or height. A node may qualify as both below; the sides are the union.

- Scroll container (`layout.overflow == "scroll"`): the layout reports per box a `scroll` record `{extent_x, extent_y, inner_width, inner_height, offset_x, offset_y}`
  (extent = content end relative to the padded inner origin, never less than the inner size; offset = clamped scroll offset; computed by `layout_tree`, nothing is recomputed by the decorations).
  hidden top = `offset_y > 1/64`; hidden bottom = `extent_y - inner_height - offset_y > 1/64`; hidden left = `offset_x > 1/64`; hidden right = `extent_x - inner_width - offset_x > 1/64`.
- `list` node (windowed), using the resolved `window_start` and `window_size` (default 32): hidden top = `window_start > 0`; hidden bottom = `window_start + window_size < items.length`.
- Geometry, constants: pill length 28, thickness 10, inset 4, travel 4, radius 5, chevron half width 4, half height 2, chevron width 2. `c` = the owner's `clip`; `depth = 14` (inset + thickness).
  `bounds` is the pill's travel region, flush on the clipped edge:
  top `{x: snap(c.x + c.width/2 - 14), y: snap(c.y), width: 28, height: 14}`; bottom `y: snap(c.y + c.height - 14)`, same x/width/height;
  left `{x: snap(c.x), y: snap(c.y + c.height/2 - 14), width: 14, height: 28}`; right `x: snap(c.x + c.width - 14)`, same y/width/height.
  `clip = intersect(bounds, owner.clip)`.
- Blip: `ms = now_ms mod 500` (integer), `phase = ms / 500`, `w = 1 - |2*phase - 1|`, `e = w < 0.5 ? 2*w*w : 1 - 2*(1-w)*(1-w)`, `offset = snap(4 * e)` (phase 0, 0.25, 0.5, 0.75 give offset 0, 2, 4, 2).
  `now_ms` is the event time (`time.ms` of the dispatch that builds the frame). All indicators of a frame share the offset.
- Pill local position `(px, py)` and size: top `(0, snap(4 - offset))` 28 x 10; bottom `(0, offset)` 28 x 10; left `(snap(4 - offset), 0)` 10 x 28; right `(offset, 0)` 10 x 28
  (so the pill rests 4 px inside the edge and moves flush to the edge at offset 4: toward the hidden content).
  Pill primitive `rounded_rect {x:px, y:py, width, height, radius:5}`, color alpha `0x59`, then the chevron `polyline {points, width:2}`, color alpha `0xb3`.
  Center `(cx, cy) = (px + width/2, py + height/2)`; chevron points `P(cx+dx, cy+dy)` for the offsets:
  top `(-4,+2) (0,-2) (+4,+2)`; bottom `(-4,-2) (0,+2) (+4,-2)`; left `(+2,-4) (-2,0) (+2,+4)`; right `(-2,-4) (+2,0) (-2,+4)`.
- A screen whose current frame has any `~more` node requests an animation rate of `min(20, limits.max_animation_fps)` fps (section 10.1 of components-v0.1);
  the screen's own `animate` request is combined by `max` after each is capped by `max_animation_fps`. Hosts raise `max_animation_fps` to 20 (browser) / 20 (firmware).
  The frame interval is `floor(1000/fps)` = 50 ms; ticks rebuild the frame at most once per interval, which is what advances the blip.
- Pointer hit testing and focus ignore them (they are disabled canvases).

## 6. Hit test region

`hit_test` previously restricted pointers to the safe square on round displays. For round viewports whose layout is `chord` (the default)
the usable region is the full circle (center `cx,cy`, radius `snap(min(w,h)/2*0.98)` after insets); the check is `dx*dx + dy*dy <= r*r`. The center and radius are those of `round_geometry` (insets subtracted: `cx = left + w/2`, `cy = top + h/2`, `w`/`h` the inset size). `safe_square` and `fractal` layouts and rectangular viewports keep the safe-rectangle region (half-open edges).

## 7. Verification

- TypeScript unit tests per section; a fixture `contracts/fixtures/components/controls-*.json` per scheme comparing the native frame (decoration
  nodes and `draw`) with TypeScript; the parity trace test must include a scheme change and a scrolled list.
- Browser: the controls card sends exactly the table in section 2; screenshots per scheme.
- ESP32: firmware maps its encoder / buttons to the same events, configures `controls` from the board profile, applies the two-button chord, and raises `max_animation_fps`.

## 7. Focus reveal and scroll-following focus

Hidden entries must be reachable. A long list in a scroll container shows only a window; every key, button, encoder and joystick user steps through all of it, a wheel or swipe user scrolls it, and the two never fight.

**Focus order.** `focus_order` keeps an enabled interactive node when its `clip` has positive width and height, **or** when its `bounds` have positive width and height and one of its ancestors has `layout.overflow == "scroll"` and a `clip` with positive width and height (the node is only scrolled out of the window). Nodes hidden by `overflow: clip`, collapsed to zero size, or inside a zero-size window stay out. Hit testing, key hints (`c` empty is omitted) and scroll-more indicators are unchanged.

**Reveal on focus move.** When a dispatched input is not a `pointer_*` event and it changes the router's `focus_id` to a node, the next scene build reveals that node: after layout, for each ancestor with `overflow == "scroll"`, innermost first, with `rect` the node's `bounds` (shifted by the offsets already applied for inner ancestors in this pass), `window` the ancestor's `bounds` minus its `padding` (width and height = the layout's `inner_width`/`inner_height`) and, per axis (`start`, `size` of `rect`; `w0`, `ws` of `window`; `offset` the current scroll offset; `margin_max = 8`):

- `free = ws - size`; if `free <= 0`: `new = offset + (start - w0)` (align the leading edge).
- otherwise `m = min(margin_max, free/2)`, `low = w0 + m`, `high = w0 + ws - m`; `start < low` gives `new = offset + (start - low)`; `start + size > high` gives `new = offset + (start + size - high)`; otherwise `new = offset` (already comfortably visible).
- `new = snap(clamp(new, 0, extent - inner))`. Clamping makes the first and last entry land flush with the content edge, so the matching scroll-more indicator disappears when nothing more is hidden.

If any offset changed, the scene is laid out once more (offsets are exact, so one extra pass settles it); `rect` of the next outer ancestor moves by the applied change. Not revealing: `pointer_*`, `scroll`, `activate`, text and adjust events, and focus moves that leave `focus_id` unchanged. Windowed `list` nodes and the initial focus on screen load are not covered.

**Focus follows scroll.** When a dispatched event routes a `scroll` and the focused node's `clip` is empty (it scrolled out of its window), the same scene build gives focus to another focus-order node under the focused node's nearest scroll container whose `clip` is non-empty. A node whose clip equals its bounds (fully visible) beats a partly visible one; among equals the smallest squared distance between `bounds` centers to the old focus wins, ties keep the earlier focus-order index. With no candidate focus is unchanged. A focused node that stays at least partly visible keeps focus. The frame's `focus_id`, the nodes' `interaction.focused` and the key hints use the new focus; hosts read it from the frame.

Both cores implement this identically (`layout/reveal.ts` / `reveal.cpp`; `input/focus.ts` / `input.cpp`); the parity trace includes a long scrolled list stepped through with focus moves and a wheel scroll.
