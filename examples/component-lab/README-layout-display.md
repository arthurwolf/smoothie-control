# Component lab: layout and display kinds

Two screens compose all 34 library components of the layout/structure and display categories (the six seed kinds are covered by the seed lab):

| File | Kinds |
| --- | --- |
| `layout-display.yaml` | panel, section, fieldset, toolbar, app_bar, bottom_nav, navigation_rail, drawer, sheet, bottom_sheet, spacer, scroll_area, splitter, footer, status_bar, stack |
| `layout-display-2.yaml` | heading, tag, avatar, alert, banner, toast, snackbar, kbd, code, skeleton, empty_state, status_led, rating_display, tooltip, popover, meter, gauge, sparkline, stat, key_value |

Both load with the registry (`decode_screen(bytes, DEFAULT_LIMITS, file, {registry})`). The overlays (drawer, sheet, bottom sheet, toast, snackbar) start closed and open from the buttons at the end of each screen. The sparkline reads its series from the screen state default `lab_series`.

Checked by `packages/core/src/test/080-components-layout-display.test.ts`: every screen decodes and renders without frame problems at the four shipped themes and at 320x240, 466x466 round and 1280x800.
