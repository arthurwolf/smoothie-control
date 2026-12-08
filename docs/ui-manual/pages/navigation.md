---
title: "Navigation and screen lifetime"
section: "Concepts"
description: "Choose push for a real return path and replace for explicit menu graphs."
permalink: /pages/navigation/
---

<figure><img src="{{ '/assets/screenshots/design-blueprint-720p-file-details.png' | relative_url }}" alt="The printer package uses explicit parent and Home controls with replace navigation."><figcaption>The printer package uses explicit parent and Home controls with replace navigation. Captured in headless Chromium from the compiled application; click to enlarge.</figcaption></figure>


## Push and Back

```yaml
id: open_prepare
kind: button
text: Prepare
layout: {height: 48}
events:
  activate:
    - {kind: navigate, target: screens/prepare.yaml, mode: push}
```

A pushed screen retains its parent. On the child, `{kind: back}` returns to the retained parent instance. Back at the root reports `at_root`. The default navigation mode is push, but writing the mode explicitly makes intent clear.

## Replace and explicit parents

```yaml
id: return_home
kind: button
text: Home
events:
  activate:
    - {kind: navigate, target: home.yaml, mode: replace}
```

Replace retires the current screen. It is useful for a fixed menu graph or a long workflow whose history should not grow. The printer demo uses explicit parent and Home routes with replace, so repeated exploration does not exhaust the navigation stack.

![Push retains a parent; replace changes the current slot]({{ '/assets/diagrams/navigation.svg' | relative_url }})

## Pending navigation

A target is loaded and validated before becoming visible. A missing document, invalid theme or timeout must not leave a half-constructed screen active. Back can cancel pending navigation. Requests are correlated with the screen instance that owns them; stale completions are discarded.

## Lifecycle and state

A newly created instance starts with `state_defaults`. Retained parent instances keep their state and editor drafts. A replaced screen reopened later is a new instance. Session state remains across ordinary screen transitions within the runtime. A page title is not a route and a screen ID is not a file path.

Plan return behavior before choosing a navigation mode. A file detail view generally returns to the selected file and saved scroll position. A replaced screen needs deliberate restoration if it should reconstruct filters, selection or drafts. Keep Back and Home recognizable across variants and test a pending load failure as part of the route.

## Avoid these traps

- Do not create a push loop for Home → Prepare → Home. Use Back or replace where appropriate.
- Do not navigate from a failing load handler to the same missing target indefinitely.
- Do not assume a screen's `on_enter` runs only once; Back can make it visible again.
- Keep independent destructive confirmation screens explicit. A dialog reply currently completes a request; it does not automatically dispatch a choice-specific YAML action.
