---
title: "Themes and visual tokens"
section: "Concepts"
description: "Use semantic colors and text roles so one screen works across styles."
permalink: /pages/themes/
---

## Complete minimal theme

```yaml
schema_version: "0.1"
id: workshop-dark
colors:
  background: "#111923"
  surface: "#1b2836"
  foreground: "#eef5fa"
  accent: "#57d2bf"
  error: "#ffb4ab"
  disabled: "#8798aa"
text:
  body: {size: 16, weight: 400, line_height: 1.4}
  title: {size: 26, weight: 600, line_height: 1.2}
  metric: {size: 32, weight: 550, line_height: 1.2}
spacing: {small: 4, medium: 8, large: 16}
radii: {control: 8, panel: 12}
borders: {thin: 1, strong: 2}
focus: {color: "#f3bc70", width: 2}
states: {disabled_opacity: 0.55, busy_label: Busy, error_label: Error}
sound: {enabled: false, volume: 0.5}
```

Save it as `themes/workshop.yaml`, include its digest in the manifest, then set `theme: themes/workshop.yaml` in the manifest or screen as appropriate. Colors are literal six/eight-digit hex in themes; they cannot contain actions or permissions.

## Use tokens on nodes

```yaml
style:
  foreground: accent
  background: surface
  border_color: disabled
  border_width: 1
  radius: 8
  text_role: title
```

Color strings resolve named tokens or remain literal colors. Text roles resolve theme metrics. Layout dimensions, padding and radius remain numeric content values; writing `padding: large` or `radius: control` is not supported by the node decoder. The theme dictionaries are not a general expression/interpolation system.

## Inheritance and layering

`extends` is a normalized package-root theme path. Chains must be acyclic, present and within the depth budget. Layers merge token dictionaries over a complete base; valid user overrides are applied by the host. A standalone theme document still must satisfy required fields. Inheritance is not permission to omit the required dictionaries from a decoded file.

## Four default styles

Light uses a light surface; Material, Cyberpunk and Blueprint retain dark surfaces. Their typography and colors are provided in the repository's `themes/` directory. The browser toolbar switches styles immediately and stores appearance through the host. A package-specific theme can deliberately affect the resulting layer; test the actual composition rather than assuming a toolbar choice erases package tokens.

## Optional color tokens, ramps and component overrides

Besides the required tokens, a theme may define optional colors. When one is missing, the core derives it, so a minimal theme keeps working:

| Token | Used for | Fallback when absent |
| --- | --- | --- |
| `surface_variant` | stripes, table heads, filled fields | `raised`, then `surface` |
| `outline` | strong borders and frames | `border`, then `foreground` |
| `on_accent` | text on an accent fill | `background` |
| `success`, `warning`, `info` | status tones | `accent` |
| `heat_cold`, `heat_hot` | ends of temperature scales | `info` or `accent`; `error` |
| `grid` | chart and bed grids | `border`, then `outline` |
| `axis_x`, `axis_y`, `axis_z`, `axis_e` | machine axes | `error`, `success`, `info`, `warning` (each then `accent`) |
| `overlay` | menus, popovers, dialogs | `surface` |
| `scrim` | dimming layer behind sheets | `background` |

The four shipped themes define all of them. Chart series use `accent`, `success`, `warning`, `info`, `error`, `heat_hot`, `heat_cold` and `outline` side by side, so keep those distinct in your own theme.

`ramps` holds named lists of 2 to 64 literal hex stops that the `ramp(name, t)` expression samples from low to high. The shipped themes carry `heat`, `viridis`, `plasma`, `diverging` (below, on and above target, for leveling meshes) and `temperature`.

`components` restyles individual parts of library components for one theme: `components.<kind>.<part>` takes `background`, `foreground`, `border_color`, `border_width`, `radius`, `text_role` and `opacity`, and `variants.<variant>` repeats those fields for one component variant. Node style still wins, and registry defaults apply wherever the theme says nothing. A theme part value also beats the registry's variant value for that part, so a theme that changes a background of a part that has variants lists the variants it means. The four styles use it like this:

- **Light** is flat and clean: one pixel outlines on panels and input fields, a lighter selected-segment tint, no radius changes.
- **Material dark** uses tonal elevation: borderless panels, fields and controls stepped up the surface ladder, larger rounded corners.
- **Cyberpunk dark** uses neon outlines with hard edges: square corners, violet `outline` frames on panels, mint `accent` frames on controls and fields, accent-colored titles. There is no glow or blur because the renderers have none.
- **Blueprint dark** is line art: transparent fills, thin `outline` borders, square corners, drafting-grid colors for grids and tracks, and the monospaced `mono` text role for numeric read-outs and axis names.

Review overrides against contrast: text parts need 4.5:1 and other parts 3:1 against what is behind them. The test `packages/core/src/test/090-theme-components.test.ts` checks this for every component in all four themes.

## Review a theme

Check body text, values, disabled controls, focused controls, busy/error labels and monochrome icons. Keep contrast readable and add shape/text cues for status. Test images whose background assumes a particular color. Browser fonts and native font availability differ; color-token parity does not imply pixel-identical text.

## Compare actual rendered styles

<div class="gallery">
<figure><img src="{{ '/assets/screenshots/design-light-esp-round.png' | relative_url }}" alt="Light theme on the actual round browser panel"><figcaption>Light · identical logical geometry, local demo content.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/design-material-esp-round.png' | relative_url }}" alt="Material theme on the actual round browser panel"><figcaption>Material · identical logical geometry, local demo content.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/design-cyberpunk-esp-round.png' | relative_url }}" alt="Cyberpunk theme on the actual round browser panel"><figcaption>Cyberpunk · identical logical geometry, local demo content.</figcaption></figure>
<figure><img src="{{ '/assets/screenshots/design-blueprint-esp-round.png' | relative_url }}" alt="Blueprint theme on the actual round browser panel"><figcaption>Blueprint · identical logical geometry, local demo content.</figcaption></figure>
</div>
