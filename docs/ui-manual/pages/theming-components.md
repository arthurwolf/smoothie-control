---
title: "Theming components"
section: "Component library guides"
description: "Restyle library component parts from a theme, use ramps and the optional color tokens, and build a new theme."
permalink: /pages/theming-components/
---

A library component carries no colors of its own in your screen. Its template names **parts** (`root`, `label`, `track`), and each part gets its look from a stack of layers, one of which is the theme. This page covers that stack and how to change it. The token list and the four shipped styles are summarised in [Themes and visual tokens](../themes/#optional-color-tokens-ramps-and-component-overrides); this page goes deeper and is the one to read when you write a theme.

## Resolution order

For every field of every part, the first layer that has a value wins:

1. **The node's own `style`.** Only the root of a component instance takes an authored `style`; the other generated nodes are not addressable from your screen.
2. **The theme's `components.<kind>.<part>.variants.<variant>`**, when the instance has a variant.
3. **The theme's `components.<kind>.<part>`.**
4. **The registry default** of the part, where the variant's override beats the part default.
5. **The core colors** of the theme, and a transparent background. Generated library nodes start with a transparent background rather than the theme surface, so a part with no background shows what is behind it.

Layers 2 and 3 therefore beat the registry's own variant value for that part. A theme that changes a part's background should also list the variants it means to change, otherwise a variant default in the registry (such as `filled`) is replaced as well.

Canvases inside components read the same layers through `part:<name>` colors, for example `part:needle.foreground`, which is why a theme can recolor the needle of a gauge or the line of a chart without any change to the component. See [Canvas draw reference](../canvas/#color-words).

## Part style fields

`components.<kind>.<part>` takes these fields and nothing else:

| Field | Value |
| --- | --- |
| `background`, `foreground`, `border_color` | A color token name (`accent`, `surface_variant`, `outline`) or a literal `#rrggbb` / `#rrggbbaa`. |
| `border_width` | Pixels, or a name from the theme's `borders` (`thin`, `strong`). |
| `radius` | Pixels, or a name from the theme's `radii` (`control`, `panel`). |
| `text_role` | A name from the theme's `text` roles. |
| `opacity` | 0 to 1. |
| `variants` | A mapping of variant name to the same fields (without a nested `variants`). |

A node `style` takes only literal values for `border_width` and `radius`: writing `radius: control` in a node is not supported, while a **theme part** may use the names. This is the practical difference between the two layers: the theme is where you speak in tokens, and the screen is where you give a one-off exception in pixels.

Names of kinds and parts match `[a-z][a-z0-9_]{0,39}`. A theme can restyle at most 256 kinds and at most 32 parts of one kind. A registry entry itself may declare up to 48 parts, so a component with more than 32 parts cannot be restyled completely by one theme.

The theme validator checks names and shapes but not whether the kind or part exists, so a theme can list components that an older host's registry does not have. A typo is therefore silent, so check part names against the "Theme parts and tokens" table on the component's page.

## A worked restyle

Make every chip square with an accent outline in one theme only. First read the part table on the [chip](../components/chip/) page: parts `root`, `icon`, `label`, `close`; variants `filled`, `tonal`, `outlined`. Then, in the theme file:

```yaml
components:
  chip:
    root:
      radius: 0
      border_width: thin
      border_color: accent
      variants:
        filled: {border_color: accent}
        tonal: {border_color: accent}
        outlined: {border_width: strong, border_color: accent}
    label:
      text_role: body
```

- `radius: 0` and `border_width: thin` apply to the three variants unless a variant entry overrides them.
- The registry's `outlined` variant sets `background: transparent`; because the theme does not mention `background`, that survives.
- The `filled` variant keeps its solid tone background from the registry. We only added the border.
- Nothing in any screen changed.

To make one instance different in every theme, set `style` on that node instead; it wins over the theme.

## Optional color tokens

Besides the six required tokens, a theme may define optional ones. When one is missing the first present fallback is used, and finally a core default, so a minimal theme keeps working. This is the same table as on [Themes](../themes/#optional-color-tokens-ramps-and-component-overrides), kept here for reference in order of fallback.

| Token | Fallbacks, in order |
| --- | --- |
| `surface_variant` | `raised`, `surface` |
| `outline` | `border`, `foreground` |
| `on_accent` | `background` |
| `success`, `warning`, `info` | `accent` |
| `heat_cold` | `info`, `accent` |
| `heat_hot` | `error` |
| `grid` | `border`, `outline` |
| `axis_x` | `error` |
| `axis_y` | `success`, `accent` |
| `axis_z` | `info`, `accent` |
| `axis_e` | `warning`, `accent` |
| `overlay` | `surface` |
| `scrim` | `background` |

Choose these as a set. A temperature chart draws its series in `accent`, `success`, `warning`, `info`, `error`, `heat_hot`, `heat_cold` and `outline` side by side; if your fallbacks collapse several to `accent`, the lines look identical.

## Ramps

`ramps` holds named color scales for the `ramp(name, t)` [expression](../expressions/#colors):

```yaml
ramps:
  heat: ["#3b6a9c", "#5a9acb", "#8fd0ee", "#cdeefc", "#ffffff"]
  diverging: ["#6fa6ff", "#a9cdf5", "#9db3c9", "#ffc29a", "#ff8a80"]
```

Each ramp has 2 to 64 literal `#rrggbb` or `#rrggbbaa` stops, from low to high; a theme has at most 32 ramps. `ramp` clamps `t` to 0..1 and blends the two stops around it. The shipped themes define five, which the library components reference by name:

| Ramp | Used for |
| --- | --- |
| `heat` | Temperature and intensity: toolpath density, thermal views. |
| `viridis` | General sequential scalar data. |
| `plasma` | Feed, power and load. |
| `diverging` | Below, on and above a target: leveling meshes, offsets. |
| `temperature` | Hotend and bed scales. |

A theme that omits a ramp a component asks for makes the `ramp` call unknown, and the draw item using it is dropped. Define all five (copy them from a shipped theme) in any theme that is meant for the whole library.

Pick ramp stops for the theme's background. Blueprint's `heat` begins at a mid blue and ends at white, while a light theme's ramp must stay readable on a pale surface.

## Make a new theme

1. Copy the closest shipped theme from `themes/` (`light.yaml`, `material-dark.yaml`, `cyberpunk-dark.yaml`, `blueprint-dark.yaml`) to your package, for example `themes/workshop.yaml`. Or write `extends: themes/material-dark.yaml` and override only what you change; `components` and `ramps` merge key by key over the parent, so you can override one part and keep the rest.
2. Set the six required colors, the text roles, `spacing`, `radii`, `borders` and the other required dictionaries (see [Themes](../themes/#complete-minimal-theme)).
3. Add the optional tokens you want to differ from the fallbacks. At minimum choose `outline`, `on_accent`, `success`, `warning`, `info` and the four axis colors.
4. Add the five ramps.
5. Add `components` overrides last, starting with the parts people see most: `root` of `card`, `panel`, `button`-like components, and the `track`/`fill` parts of progress and slider controls.
6. Include the theme's digest in the manifest and set `theme:` in the manifest or screen.
7. Check contrast. Text parts need 4.5:1 and every other part 3:1 against what is behind it. The repository test `packages/core/src/test/090-theme-components.test.ts` computes this for every library component in the four shipped themes; extend its list when you ship a fifth theme.
8. Look at the component laboratory and the gallery in a dark and a light variant, on a round and a rectangular viewport, and in the narrowest layout.

Theme resolution merges in this order: the parent theme (`extends`), then the package theme, then the user override from the host. Each layer can override single parts.

## What the renderers do with it

Both renderers draw the resolved colors; neither has a glow, blur or shadow, so a theme cannot ask for them. Cyberpunk achieves its neon look with hard-edged outlines in `outline` and `accent`.

## Limits

| Limit | Value |
| --- | --- |
| Kinds in `components` | 256 |
| Parts per kind in a theme | 32 (a registry entry may declare 48) |
| Name format | `[a-z][a-z0-9_]{0,39}` |
| Ramps | 32, each 2 to 64 stops |
| Opacity | 0 to 1 |

A theme file is data: it contains no expressions, actions or permissions.
