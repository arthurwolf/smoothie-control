---
title: "Timers, animation and the time root"
section: "Component library guides"
description: "How content reads the clock, opts into animation frames and schedules actions with start_timer and cancel_timer."
permalink: /pages/timers-animation/
---

Content has three time tools, and all three are driven by the host's `tick` event, never by a thread or a callback of their own:

1. the read-only `time` root in [expressions](../expressions/),
2. `animate: {fps}` on a screen or node, which asks the runtime to rebuild frames on a schedule,
3. the `start_timer` and `cancel_timer` [actions](../actions/), which run an action list after a delay.

Nothing in the content language sleeps or blocks. A screen is a pure function of its state, the machine snapshot and the clock; the clock only changes when a host delivers an event.

## The time root

| Path | Value |
| --- | --- |
| `time.ms` | Integer milliseconds of the event being handled. Monotonic. The origin is chosen by the host, so never print it as a date. |
| `time.s` | `time.ms / 1000` as a binary64 quotient, not rounded. |
| `time.frame` | The number of the frame being built; it increases once per produced frame. |

The three values are frozen for a whole transaction, so one frame never sees two different clocks. A host or fixture that supplies no clock makes all three unknown; write `time.ms ?? 0` when a screen must survive that. `time` has no other members. It is available in every expression scope.

Reading `time` does not make anything update. A binding that mentions `time.s` shows the value of the last rebuild until something causes another one. Use `animate` to cause rebuilds.

```yaml
id: heartbeat
kind: canvas
layout: {width: 24, height: 24}
a11y: {label: Connection activity}
animate: {fps: 2}
draw:
  - {kind: circle, x: 12, y: 12, radius: 8, color: success, if: "=time.ms % 1000 < 500"}
  - {kind: circle, x: 12, y: 12, radius: 8, color: disabled, if: "=time.ms % 1000 >= 500"}
```

## Animation with `animate`

```yaml
animate: {fps: 10}
```

`animate` is accepted on the screen and on any node, with an integer `fps` from 1 to 60. It is a request, not a promise:

- The effective rate is the **largest** `fps` requested by the screen and its visible nodes, limited to the host's `max_animation_fps`.
- The runtime rebuilds and renders a frame on a `tick` when `now_ms - last_frame_ms >= floor(1000 / fps)`, in whole milliseconds. With no `animate` anywhere, ticks produce no frame (timers still fire).
- Each animated frame re-evaluates the bindings and draw lists and diffs the scene; it is not a per-node redraw.

Per-host limit of `max_animation_fps`:

| Host | Limit |
| --- | --- |
| Core default and conformance fixtures | 10 |
| Browser application (`web/src/application.ts`) | 20 |
| ESP32 firmware | 20 |

On the ESP32 an animated screen keeps the display refresh and the CPU awake. Use animation for blinking, shimmer and progress effects, choose a small `fps`, and prefer a state change that is seen once. See [Browser and ESP32 differences](../host-differences/) for the dirty-region repaint, which helps only between consecutive frames of the same screen.

### Waking a sleeping host

`get_snapshot().next_deadline_ms` is the earliest of the next timer due time and the next animation frame, or absent when neither exists. A host that sleeps between events must wake at that time and send a `tick`:

- The ESP32 main loop uses it to compute its wait.
- The browser uses a deadline scheduler plus a 250 ms heartbeat watchdog, so a throttled background tab recovers.
- A host that ticks at a fixed rate may ignore it.

You do not use `next_deadline_ms` in content; it matters when writing a host or a test driver.

## Timers

```yaml
events:
  activate:
    - {kind: set_state, scope: screen, key: saved, value: true}
    - kind: start_timer
      key: saved_toast
      delay_ms: 2000
      then:
        - {kind: set_state, scope: screen, key: saved, value: false}
```

`start_timer` fields:

| Field | Meaning |
| --- | --- |
| `key` | 1 to 64 characters, `^[A-Za-z_][A-Za-z0-9_.]*$` (no hyphen). Identifies the timer. |
| `delay_ms` | Integer 1 to 86400000 (24 hours). |
| `repeat` | `true` runs `then` every `delay_ms`; default one shot. |
| `then` | The actions to run when the timer fires (at most 64). Timers started from inside `then` may nest at most two levels. |
| `if` | An event-scope expression; false or unknown skips the action silently. |

`cancel_timer {key, if?}` removes a timer. Cancelling a key that does not exist does nothing. Starting a key that exists **replaces** it: a new due time and a new `then`, so a toast timer restarts when the toast is shown again.

### Rules

- **Only on a tick.** Timers fire only when the host sends a `tick`. For every timer of the *top* screen whose due time has passed, in order of due time then key (bytewise), the timer fires.
- **One shot** timers are removed before their actions run, so a `then` can start the same key again.
- **Repeat** timers move to the next due time that is still in the future: a late tick skips the missed intervals and never fires a burst.
- **Per screen.** Timers belong to the screen instance that started them. A screen covered by a pushed screen is frozen: its timers keep their absolute due times and fire on the first tick after it is on top again if overdue. Leaving a screen with `back` or `replace` discards its timers.
- **At most 8 keys** per screen (`max_timers`). Starting a ninth key fails the *entire* input dispatch with `limit_exceeded` and rolls it back: state writes made earlier in the same action chain are discarded and none of its timers remain. Restarting an existing key is always allowed.
- **Actions in `then`** run under the normal per-dispatch action budget (`max_actions_per_dispatch`, 64) and in the event scope; `pointer` is unknown there.
- **Plugin views cannot start timers.** A plugin-owned view gets `permission_denied`, as it does for `set_state`.

### Patterns

**Auto-dismiss.** Show something by setting state in the same action chain that starts the timer (as above), and bind `visible` to that state.

**Confirm window.** A two-tap control sets an `armed` state key to true and starts a 3000 ms timer that sets it back to false; the second tap inside the window acts. The library's machine components keep their two-tap arming in state without a timeout (none of the registry templates starts a timer); add a timer in your screen if you want the arming to expire. See [Machine components guide](../machine-components/).

**Polling the user's attention.** Do not poll the machine with a timer: telemetry is the host's job and arrives in the `machine` snapshot. Timers are for the screen's own behavior.

**Sampling a value.** To refresh a displayed sample less often than the animation, keep a separate repeating timer that copies a value into `screen` state, and bind the display to that state.

## What does not exist

- No wall-clock date or time of day in the content language (`time` is a monotonic counter). The library `clock` component draws only the text you bind to it and never counts by itself.
- No per-node dirty animation: every animated frame re-renders the whole canvas or screen it belongs to.
- No easing or tweening primitives. Compute positions from `time.s` with `sin`, `mod`, `mix` and `map`.
- No timer persistence. Timers end with their screen and with the session.
