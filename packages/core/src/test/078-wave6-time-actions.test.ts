// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type CoreEffect, type NodeDefinition } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { Driver, frame, screen } from "./runtime_helpers.ts";

/** Components-v0.1 section 10.1 and 10.5: the clock, animate, timers, conditional actions and expression-valued intent fields. */
const set = (key: string, value: unknown, extra: Record<string, unknown> = {}) => ({ kind: "set_state", scope: "screen", key, value, ...extra });
const readout = (key: string) => ({ id: `r_${key}`, kind: "value", bindings: { value: `screen.${key}` } }) as unknown as NodeDefinition;
const clock = { id: "clock", kind: "value", bindings: { value: "time.ms" } } as unknown as NodeDefinition;
const activate = { kind: "activate", source: "button", timestamp: 0, repeat: false } as const;
const press = (driver: Driver) => driver.send({ kind: "input", event: { ...activate, timestamp: driver.now + 1 } });
const rendered = (effects: readonly CoreEffect[]) => effects.some(effect => effect.kind === "render");
const value_of = (effects: readonly CoreEffect[], id: string) => frame(effects).nodes.find(n => n.id === id)?.value;
const button = (events: unknown[]) => ({ id: "go", kind: "button", text: "Go", events: { activate: events } }) as unknown as NodeDefinition;
const make = (children: NodeDefinition[], extra: Record<string, unknown> = {}) => screen("t", children, { initial_focus: "go", state_defaults: { n: 0, flag: 0, toast: 1 }, ...extra } as never);

describe("clock and animate", () => {
 it("should freeze time.ms at the event that built the frame when animate is off", () => {
  const driver = new Driver(); const first = frame(driver.load(make([clock, button([])])));
  expect(first.nodes.find(n => n.id === "clock")?.value).toBe(driver.now);
  expect(rendered(driver.send({ kind: "tick" }, 5000))).toBe(false);
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
 });
 it("should rebuild the frame on ticks at the declared fps and not faster", () => {
  const driver = new Driver(); driver.load(make([clock, button([])], { animate: { fps: 5 } }));
  expect(rendered(driver.send({ kind: "tick" }, 50))).toBe(false);
  const effects = driver.send({ kind: "tick" }, 150);
  expect(rendered(effects)).toBe(true); expect(value_of(effects, "clock")).toBe(driver.now);
  expect(rendered(driver.send({ kind: "tick" }, 199))).toBe(false);
  expect(rendered(driver.send({ kind: "tick" }, 1))).toBe(true);
 });
 it("should cap the request at the configured maximum", () => {
  const driver = new Driver(); driver.load(make([clock, button([])], { animate: { fps: 60 } }));
  driver.send({ kind: "tick" }, 100);
  expect(rendered(driver.send({ kind: "tick" }, 99))).toBe(false);
  expect(rendered(driver.send({ kind: "tick" }, 1))).toBe(true);
  const slow = new Driver({ limits: { ...DEFAULT_LIMITS, max_animation_fps: 2 } }); slow.load(make([clock, button([])], { animate: { fps: 10 } }));
  slow.send({ kind: "tick" }, 499); expect(rendered(slow.send({ kind: "tick" }, 1))).toBe(true);
 });
 it("should honor animate declared on a node", () => {
  const blink = { id: "blink", kind: "value", animate: { fps: 4 }, bindings: { value: "time.ms" } } as unknown as NodeDefinition;
  const driver = new Driver(); driver.load(make([blink, button([])]));
  expect(rendered(driver.send({ kind: "tick" }, 249))).toBe(false); expect(rendered(driver.send({ kind: "tick" }, 1))).toBe(true);
 });
 it("should report the next animation deadline in the snapshot", () => {
  const driver = new Driver(); driver.load(make([clock, button([])], { animate: { fps: 5 } }));
  const deadline = driver.runtime.get_snapshot().next_deadline_ms;
  expect(deadline).toBeDefined(); expect(deadline).toBeLessThanOrEqual(driver.now + 200);
 });
 it("should refuse an invalid animate request at decode", () => {
  for (const fps of [0, -1, 1.5, "fast", Number.NaN]) expect(decode_screen_value(make([clock], { animate: { fps } }) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
});

describe("timers", () => {
 const toast = (delay: number) => make([readout("toast"), button([set("toast", 1), { kind: "start_timer", key: "dismiss", delay_ms: delay, then: [set("toast", 0)] }])]);
 it("should fire a one-shot timer once at its due time and then fall silent", () => {
  const driver = new Driver(); driver.load(toast(500)); press(driver);
  const due = driver.runtime.get_snapshot().next_deadline_ms; expect(due).toBe(driver.now + 500);
  expect(rendered(driver.send({ kind: "tick" }, 499))).toBe(false);
  const effects = driver.send({ kind: "tick" }, 1); expect(value_of(effects, "r_toast")).toBe(0);
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
  expect(rendered(driver.send({ kind: "tick" }, 1000))).toBe(false);
 });
 it("should restart a timer that is started again under the same key", () => {
  const driver = new Driver(); driver.load(toast(500)); press(driver);
  driver.send({ kind: "tick" }, 400); press(driver);
  expect(rendered(driver.send({ kind: "tick" }, 499))).toBe(false);
  expect(value_of(driver.send({ kind: "tick" }, 1), "r_toast")).toBe(0);
 });
 it("should cancel a pending timer", () => {
  const driver = new Driver();
  driver.load(make([readout("toast"), button([set("toast", 1), { kind: "start_timer", key: "dismiss", delay_ms: 500, then: [set("toast", 0)] }, { kind: "cancel_timer", key: "dismiss" }])]));
  press(driver); expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
  expect(rendered(driver.send({ kind: "tick" }, 1000))).toBe(false);
  expect(() => driver.send({ kind: "input", event: { ...activate, timestamp: driver.now + 1 } })).not.toThrow();
 });
 it("should treat cancelling an unknown key as a no-op", () => {
  const driver = new Driver(); driver.load(make([readout("n"), button([{ kind: "cancel_timer", key: "nothing" }, set("n", 4)])]));
  expect(value_of(press(driver), "r_n")).toBe(4);
 });
 it("should repeat on a fixed grid and skip missed intervals without a burst", () => {
  const driver = new Driver();
  driver.load(make([readout("n"), button([{ kind: "start_timer", key: "blink", delay_ms: 100, repeat: true, then: [set("n", { expr: "screen.n + 1" })] }])]));
  press(driver);
  expect(value_of(driver.send({ kind: "tick" }, 100), "r_n")).toBe(1);
  expect(value_of(driver.send({ kind: "tick" }, 100), "r_n")).toBe(2);
  expect(value_of(driver.send({ kind: "tick" }, 950), "r_n")).toBe(3);
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBeGreaterThan(driver.now);
 });
 it("should run due timers in due-time then key order within one tick", () => {
  const driver = new Driver();
  driver.load(make([readout("n"), button([{ kind: "start_timer", key: "b", delay_ms: 10, then: [set("n", 2)] }, { kind: "start_timer", key: "a", delay_ms: 10, then: [set("n", 1)] }, { kind: "start_timer", key: "c", delay_ms: 5, then: [set("n", 9)] }])]));
  press(driver); expect(value_of(driver.send({ kind: "tick" }, 50), "r_n")).toBe(2);
 });
 it("should refuse a ninth distinct timer and accept a restart of an existing key", () => {
  const eight = Array.from({ length: 8 }, (_, i) => ({ kind: "start_timer", key: `k${i}`, delay_ms: 1000 }));
  const driver = new Driver(); driver.load(make([button([...eight, { kind: "start_timer", key: "k0", delay_ms: 5 }])])); press(driver);
  expect(driver.runtime.get_snapshot().last_error).toBeUndefined();
  const over = new Driver(); over.load(make([button([...eight, { kind: "start_timer", key: "k9", delay_ms: 5 }])]));
  expect(() => press(over)).toThrow(/limit_exceeded|Timer table/);
 });
 it("should fail the whole dispatch when the timer table is full and roll back earlier writes of the same chain", () => {
  const eight = Array.from({ length: 8 }, (_, i) => ({ kind: "start_timer", key: `k${i}`, delay_ms: 1000 }));
  const driver = new Driver();
  driver.load(make([readout("n"), button([set("n", 5), ...eight, { kind: "start_timer", key: "k9", delay_ms: 5 }]), { id: "other", kind: "button", text: "y", events: { activate: [set("flag", 1)] } } as unknown as NodeDefinition]));
  expect(() => press(driver)).toThrow(/limit_exceeded/);
  driver.send({ kind: "input", event: { kind: "focus_next", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(value_of(press(driver), "r_n")).toBe(0);
  expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
 });
 it("should reject malformed timers at decode", () => {
  for (const action of [{ kind: "start_timer", key: "", delay_ms: 5 }, { kind: "start_timer", key: "a b", delay_ms: 5 }, { kind: "start_timer", key: "a-b", delay_ms: 5 }, { kind: "start_timer", key: "1a", delay_ms: 5 }, { kind: "start_timer", key: "k".repeat(65), delay_ms: 5 }, { kind: "start_timer", key: "a", delay_ms: 0 }, { kind: "start_timer", key: "a", delay_ms: 1.5 }, { kind: "start_timer", key: "a", delay_ms: 86400001 }, { kind: "start_timer", key: "a", delay_ms: 5, repeat: "yes" }, { kind: "cancel_timer" }, { kind: "start_timer", key: "a", delay_ms: 5, extra: 1 }])
   expect(decode_screen_value(make([button([action])]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
 it("should keep a covered screen's timers frozen until it is on top again", () => {
  const driver = new Driver(); driver.load(toast(100)); press(driver);
  driver.load(screen("other")); driver.send({ kind: "tick" }, 500);
  const back = driver.send({ kind: "input", event: { kind: "back", source: "button", timestamp: driver.now + 1, repeat: false } });
  expect(value_of(back, "r_toast")).toBe(1);
  expect(value_of(driver.send({ kind: "tick" }, 1), "r_toast")).toBe(0);
 });
});

describe("conditional actions", () => {
 it("should run an action only while its condition holds", () => {
  const driver = new Driver();
  driver.load(make([readout("n"), readout("flag"), button([set("n", { expr: "screen.n + 1" }), set("flag", 7, { if: "screen.n > 1" })])]));
  expect(value_of(press(driver), "r_flag")).toBe(0);
  expect(value_of(press(driver), "r_flag")).toBe(7);
 });
 it("should treat an unknown condition as false", () => {
  const driver = new Driver(); driver.load(make([readout("flag"), button([set("flag", 7, { if: "screen.nothing" })])]));
  expect(value_of(press(driver), "r_flag")).toBe(0);
 });
 it("should apply to machine requests and timers", () => {
  const driver = new Driver();
  driver.load(make([button([{ kind: "machine_request", intent: { kind: "stop" }, if: "screen.n == 1" }, { kind: "start_timer", key: "x", delay_ms: 10, if: "false" }])]));
  const effects = press(driver); expect(effects.some(e => e.kind === "machine_request")).toBe(false); expect(driver.runtime.get_snapshot().next_deadline_ms).toBeUndefined();
 });
 it("should reject a malformed condition at decode", () => {
  expect(decode_screen_value(make([button([set("n", 1, { if: "screen.n >" })])]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
  expect(decode_screen_value(make([button([set("n", 1, { if: 5 })])]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
});

describe("expression-valued machine intents", () => {
 const request = (intent: Record<string, unknown>, children: NodeDefinition[] = []) => {
  const driver = new Driver(); driver.load(make([...children, button([{ kind: "machine_request", intent }])]));
  return press(driver).flatMap(effect => effect.kind === "machine_request" ? [effect.intent as unknown as Record<string, unknown>] : []);
 };
 it("should evaluate console_command text", () => {
  expect(request({ kind: "console_command", text: { expr: "concat('M104 S', screen.n + 200)" } })).toEqual([{ kind: "console_command", text: "M104 S200" }]);
 });
 it("should evaluate the new intent fields", () => {
  expect(request({ kind: "set_override", target: "feed", percent: { expr: "100 + 20" } })).toEqual([{ kind: "set_override", target: "feed", percent: 120 }]);
  expect(request({ kind: "set_babystep", axis: "z", delta: { expr: "0.01 * 5" } })).toEqual([{ kind: "set_babystep", axis: "z", delta: 0.05 }]);
  expect(request({ kind: "set_z_offset", value: -0.2 })).toEqual([{ kind: "set_z_offset", value: -0.2 }]);
  expect(request({ kind: "set_tool", tool: { expr: "screen.n + 2" } })).toEqual([{ kind: "set_tool", tool: 2 }]);
  expect(request({ kind: "home", axes: { expr: "split('x,y', ',')" } })).toEqual([{ kind: "home", axes: ["x", "y"] }]);
  expect(request({ kind: "set_work_offset", index: 3, zero_axes: ["x", "y"] })).toEqual([{ kind: "set_work_offset", index: 3, zero_axes: ["x", "y"] }]);
 });
 it("should resolve and validate configured axes before requesting a work origin change", () => {
  expect(request({ kind: "set_work_offset", index: 3, zero_axes: { expr: "split('gantry,lift', ',')" } }))
   .toEqual([{ kind: "set_work_offset", index: 3, zero_axes: ["gantry", "lift"] }]);
  expect(request({ kind: "set_work_offset", index: 3, zero_axes: { expr: "'gantry'" } })).toEqual([]);
 });
 it("should reject unknown targets and fields at decode", () => {
  for (const intent of [{ kind: "set_override", target: "spin", percent: 100 }, { kind: "set_override", target: "feed" }, { kind: "set_babystep", delta: 1 }, { kind: "set_tool", tool: 1, grant_ref: "x" }])
   expect(decode_screen_value(make([button([{ kind: "machine_request", intent }])]) as never, DEFAULT_LIMITS, "").ok).toBe(false);
 });
});

describe("session scope seeding", () => {
 it("should seed session state from session_defaults once", () => {
  const driver = new Driver();
  const effects = driver.load(screen("s1", [{ id: "r", kind: "value", bindings: { value: "session.theme_level" } } as unknown as NodeDefinition], { session_defaults: { theme_level: 4 } } as never));
  expect(value_of(effects, "r")).toBe(4);
 });
});

it('isolates repeated snapshot reads and refreshes the deadline after dispatch', () => {
    const driver = new Driver();
    driver.load(make([clock, button([])], { animate: { fps: 5 } }));
    const first = driver.runtime.get_snapshot();
    const before = first.next_deadline_ms;
    expect(before).toBeDefined();
    Object.assign(first, { next_deadline_ms: -1 });
    expect(driver.runtime.get_snapshot().next_deadline_ms).toBe(before);
    driver.send({ kind: 'tick' }, 200);
    expect(driver.runtime.get_snapshot().next_deadline_ms).toBeGreaterThan(before!);
    driver.runtime.dispose();
    const final = driver.runtime.get_snapshot();
    expect(final.stack_depth).toBe(0);
    Object.assign(final, { stack_depth: 42 });
    driver.runtime.dispose();
    expect(driver.runtime.get_snapshot().stack_depth).toBe(0);
});
