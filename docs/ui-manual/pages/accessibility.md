---
title: "Accessible panel authoring"
section: "Guides"
description: "Readable labels and predictable focus matter on every input device."
permalink: /pages/accessibility/
---

<figure><img src="{{ '/assets/screenshots/design-blueprint-esp-round.png' | relative_url }}" alt="Text labels remain beside icons and contrast follows the Blueprint theme."><figcaption>Text labels remain beside icons and contrast follows the Blueprint theme. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Names, descriptions and reasons

```yaml
a11y:
  label: Open nozzle temperature settings
  description: Adjust a local target before applying it.
  disabled_reason: Select a machine profile first.
```

Use labels that name the action or quantity. A description adds context. A disabled reason explains a blocked action; it does not itself disable the node. Pair it with an actual enable condition.

The browser bridge exposes roles, names, descriptions, disabled/busy state and focus. An image or icon receives image semantics. A drawing command inside a canvas is not a separately accessible control; provide a meaningful canvas label or use ordinary nodes.

## Focus is a route

Keep reading order and focus order aligned. If a responsive root moves controls, retain semantic IDs and a sensible `focus_order`. `initial_focus` must exist and be focusable in every root. Hiding the focused control causes the runtime to remove invalid focus; authors should avoid making the operator repeatedly rediscover their position.

## Contrast and meaning

Do not use color alone to indicate a fault, selected item or completion. Keep text and symbols readable across all four themes. Dark themes should retain dark surfaces rather than introducing white boxes. An icon should reinforce a clear label, not replace unfamiliar machine terminology.

## Touch and narrow screens

Choose target sizes for the actual panel and viewing distance. A 256 × 144 geometry preset can expose clipping but cannot prove comfortable physical touch. Keep persistent return controls and avoid crowded critical actions. Provide scroll affordances through layout rather than shrinking every control indefinitely.

Measure the active hit area and gaps on the target panel, particularly at clipped round edges. Check a full task in the expected lighting, viewing position and grip, including gloves if applicable. Give essential gestures a visible alternative and keep feedback understandable with reduced motion.

Check target separation while neighboring controls are active. Look for clipped hit regions on round displays and verify high-consequence actions remain easy to distinguish under glare, vibration or gloves. Treat mobile platform dimensions as reference points and choose physical targets through panel-specific testing.

## Practical review

1. Read the page with images mentally removed: is every action understandable?
2. Navigate the full route with keyboard/controller focus.
3. Disable a control and check that the reason is readable.
4. Switch themes and narrow/round geometry.
5. Inspect actual assistive-technology behavior on the browser and actual physical controls on the embedded target.
