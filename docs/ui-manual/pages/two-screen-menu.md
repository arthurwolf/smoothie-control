---
title: "Build a two-screen menu"
section: "Tutorials"
description: "Open a second screen, return with Back, and understand what stays alive."
permalink: /pages/two-screen-menu/
---

This small menu has one trip: **Workshop → Prepare → Back → Workshop**. Opening Prepare keeps the Workshop screen in memory, so Back returns to the same screen instance. No machine connection is needed.

## Try the finished menu

1. [Download the Navigation package]({{ '/assets/downloads/navigation.zip' | relative_url }}) and extract it.
2. In the [browser preview](http://127.0.0.1:18474/), open **Setup → Package setup** and import the extracted folder containing `package.yaml`.
3. Press **Prepare**, then **Back**. You should return to Workshop.
4. Repeat using keyboard focus and activation. The route should behave the same way.

The two YAML files below show how the route works. For package creation and manifest inventory, follow [your first screen]({{ '/pages/first-screen/' | relative_url }}).

## Home screen

Save `home.yaml`:

```yaml
schema_version: "0.1"
id: home
root:
  id: page
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - {id: title, kind: text, text: Workshop}
    - id: prepare
      kind: button
      text: Prepare
      layout: {height: 48}
      events:
        activate:
          - {kind: navigate, target: prepare.yaml, mode: push}
```

## Child screen

Save `prepare.yaml`:

```yaml
schema_version: "0.1"
id: prepare
root:
  id: page
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - {id: title, kind: text, text: Preparation tools}
    - {id: note, kind: text, text: Local navigation tutorial}
    - id: back
      kind: button
      text: Back
      layout: {height: 48}
      events: {activate: [{kind: back}]}
```

## Package and test

Inventory both screen files, set `entry_screen: home.yaml`, and import the complete folder. Press Prepare, then Back. Repeat with keyboard focus. A retained parent should be restored; Back at the entry screen has no parent.

## Change to an explicit menu graph

If you replace instead of push, the child must return using an explicit navigate target; Back cannot recover a replaced parent. The thirty-four-screen demo chooses this model to keep navigation bounded during indefinite exploration. Pick one model deliberately for each workflow.

For the illustrated comparison, read [navigation and screen lifetime]({{ '/pages/navigation/' | relative_url }}). Use **push + Back** for a temporary visit with a real return path. Use **replace + an explicit destination** when each screen should retire the previous one.
