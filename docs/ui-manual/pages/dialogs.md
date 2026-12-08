---
title: "Confirmations and dialogs"
section: "Tutorials"
description: "Choose a workflow that the current action model can express."
permalink: /pages/dialogs/
---

## Use a confirmation screen for YAML branching

Create a confirmation screen with two explicit buttons. Cancel navigates to the parent. Confirm performs the intended action, then returns or advances according to the workflow. In a local tutorial, use state changes only:

```yaml
schema_version: "0.1"
id: confirm_reset
root:
  id: page
  kind: container
  layout: {direction: column, padding: 16, gap: 12}
  children:
    - {id: question, kind: text, text: Reset local demo presets?}
    - id: confirm
      kind: button
      text: Reset local presets
      events:
        activate:
          - {kind: set_state, scope: session, key: nozzle_target, value: 0}
          - {kind: navigate, target: home.yaml, mode: replace}
    - id: cancel
      kind: button
      text: Keep presets
      events:
        activate:
          - {kind: navigate, target: home.yaml, mode: replace}
```

The wording names both the object and the consequence. A real machine mutation still goes through machine policy and its actual completion path.

## Use a modal for bounded information/input

`show_dialog` can present text, unique choices and optional text/number input. The core captures input while the modal is active. Back cancels only when `cancelable` is true; a noncancelable modal does not fall through to underlying navigation.

```yaml
- kind: show_dialog
  dialog:
    id: label
    text: Enter a local label.
    cancelable: true
    input: {kind: text, max_length: 40}
    choices: [{id: save, label: Save}, {id: cancel, label: Cancel}]
```

## Handle results honestly

The current declarative action model does not attach an action list to a dialog choice or automatically write the reply to a named state key. A plugin can request a dialog and process the terminal response; a host integration can do the same. Do not put a machine request immediately after `show_dialog` and assume it waits for confirmation.

Reserve confirmations for consequential choices. State the affected item and result, and label the affirmative action with its effect. Preserve drafts and focus on cancellation where appropriate. Report submission and completion as separate states when the operation is asynchronous.

## Test cancellation and ownership

Open the modal, press Escape, navigate/retire its owner and test a failed platform open. A display acknowledgement must not be treated as user confirmation. A stale reply cannot complete a newer dialog with the same apparent label.
