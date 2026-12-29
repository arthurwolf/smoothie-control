// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const interfaces = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa", "smoothie-glcd", "universal", "universal-large"];
const destination = "shared/machine-v1/information/live-job-time.yaml";

// Use distinct elapsed and remaining values so swapped fields cannot pass.
const clock_boundaries = [
 [59,"0:59","0:00:59",3600,"60:00","1:00:00"],
 [60,"1:00","0:01:00",308,"5:08","0:05:08"],
 [308,"5:08","0:05:08",60,"1:00","0:01:00"],
 [3600,"60:00","1:00:00",59,"0:59","0:00:59"],
] as const;

/** Verify the two separate time readings without advancing the machine clock locally. */
function check_clock_boundaries(driver:Driver, snapshot:MachineSnapshot, compact:boolean):void {
 for (const [seconds,short_used,used,left,short_left,remaining] of clock_boundaries) {
  const elapsed_s = {value:seconds,unit:"second",validity:"known",observed_at:1000} as const;
  const job = {...snapshot.job,elapsed_s,remaining_s:{...elapsed_s,value:left}};
  const updated = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,job}});
  expect(updated.filter(effect=>effect.kind==="machine_request" || effect.kind==="diagnostic")).toEqual([]);
  const texts = frame(updated).nodes.map(node=>node.text);
  expect(texts).toContain(compact ? short_used : "Elapsed "+used);
  expect(texts).toContain(compact ? short_left : remaining);
 }
 driver.send({kind:"machine_snapshot",snapshot});
}

const playback = [...interfaces, "universal-small"].map(family => ({
 family, width: family === "universal-small" ? 360 : family === "universal-large" ? 600 : 800,
}));

it.each(playback.filter(({family}) => family !== "universal-large"))(
 "$family shows the complete Cancel control at 360 × 360 with both times reported", async ({family}) => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: {...config().viewport, shape: "rect", width: 360, height: 360}});
  const elapsed = {value: 1810, unit: "second", validity: "known", observed_at: 1000} as const;
  const snapshot: MachineSnapshot = {
   session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
   capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
   job: {state: "running", path: "/sd/demo.gcode", elapsed_s: elapsed, remaining_s: {...elapsed, value: 3909},
    percent: {...elapsed, value: 32, unit: "percent"}},
  };
  try {
   driver.send({kind: "machine_snapshot", snapshot});
   const effects = await load_controller_screen(driver, family, "job.yaml", "shared/machine-v1/common/job.yaml");
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const nodes = frame(effects).nodes;
   for (const text of ["30:10", "65:09", "Pause", "Tune", "Cancel job…"]) {
    const node = nodes.find(item => item.text === text)!;
    expect(node.clip).toEqual(node.bounds);
    expect(node.bounds.height).toBeGreaterThan(0);
   }
  } finally { driver.runtime.dispose(); }
 });

it.each(playback)("$family keeps playback controls separate from the reported countdown at $width px", async ({family, width}) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, shape: "rect", width, height: 480 } });
 const elapsed = { value: 1810, unit: "second", validity: "known", observed_at: 1000 } as const;
 const remaining = { ...elapsed, value: 3909 };
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: { state: "running", path: "/sd/demo.gcode", elapsed_s: elapsed, remaining_s: remaining },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const result = await load_controller_screen(driver, family, "job.yaml", "shared/machine-v1/common/job.yaml");
  const nodes = frame(result).nodes;
  const compact = family === "universal-small";
  expect(nodes.map(node => node.text)).toContain(compact ? "65:09" : "1:05:09");
  expect(nodes.map(node => node.text)).toContain(compact ? "30:10" : "Elapsed 0:30:10");
  check_clock_boundaries(driver,snapshot,compact);
  const pause = nodes.find(node => node.id === "operator_pause");
  const tune = nodes.find(node => node.a11y.label === "Tune");
  const cancel = nodes.find(node => node.a11y.label === "Cancel job…");
  if (!pause || !tune || !cancel) throw Error("Missing playback controls");
  expect(pause.interaction.enabled).toBe(false);
  expect(tune.clip.y).toBe(pause.clip.y);
  expect(tune.clip.height).toBeGreaterThanOrEqual(48);
  expect(pause.clip.height).toBeGreaterThanOrEqual(48);
  expect(cancel.clip.y).toBeGreaterThan(tune.clip.y + tune.clip.height);
  for (const job of [
   { ...snapshot.job, remaining_s: { ...remaining, validity: "stale" } },
   { ...snapshot.job, state: "paused" },
   { state: "running", elapsed_s: elapsed },
  ] as const) {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job } });
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const texts = frame(effects).nodes.map(node => node.text);
   expect(texts).not.toContain("1:05:09");
   expect(texts).toContain("Elapsed");
   const clock = frame(effects).nodes.find(node => node.id.endsWith(".time") && node.text?.startsWith("30"));
   expect(clock?.text).toBe(family === "universal-large" ? "30m 10s" : "30:10");
   expect(clock?.clip).toEqual(clock?.bounds);
  }
  for (const [reading, expected] of [
   [{...elapsed, value: 0}, family === "universal-large" ? "0m 00s" : "0:00"],
   [{...elapsed, validity: "stale"}, "Stale"],
   [{...elapsed, value: -1}, "No reading"],
   [{...elapsed, unit: "mm"}, "No reading"],
   [undefined, undefined],
  ] as const) {
   const job = reading === undefined ? {state: "paused"} as const : {state: "paused", elapsed_s: reading} as const;
   const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, job}}, 5000);
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const clocks = frame(effects).nodes.filter(node => node.id.endsWith(".time"));
   expect(clocks.map(node => node.text)).toEqual(expected === undefined ? [] : [expected]);
   for (const clock of clocks) expect(clock.clip).toEqual(clock.bounds);
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each(interfaces)("%s shows a countdown only for a running job with both durations known", async family => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
  viewport: { ...config().viewport, width: 800, height: 480 } });
 const elapsed = { value: 1810, unit: "second", validity: "known", observed_at: 1000 } as const;
 const remaining = { ...elapsed, value: 3909 };
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: { state: "running", elapsed_s: elapsed, remaining_s: remaining },
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const result = await load_controller_screen(driver, family, "live-job-time.yaml", destination);
  expect(result.some(e => e.kind === "machine_request")).toBe(false);
  const texts = frame(result).nodes.map(n => n.text);
  expect(texts).toContain("1:05:09");
  expect(texts).toContain("Elapsed 0:30:10");
  expect(texts).toContain("Refresh");
  check_clock_boundaries(driver,snapshot,false);
  // Change only one measurement at a time. Neither half of a stale pair
  // should survive as a running countdown, even when its value is numeric.
  const countdown = (nodes: ReturnType<typeof frame>["nodes"]): Array<string | undefined> =>
   nodes.filter(node => node.id.endsWith(".time_clock")).map(node => node.text);
  expect(countdown(frame(result).nodes)).toEqual(["1:05:09"]);
  for (const field of ["elapsed_s", "remaining_s"] as const) {
   const measurement = field === "elapsed_s" ? elapsed : remaining;
   for (const invalid of [
    { ...measurement, validity: "stale" }, { ...measurement, unit: "mm" },
    { ...measurement, value: -1 }, undefined,
   ] as const) {
    const job = invalid === undefined
     ? { state: "running", ...(field === "elapsed_s" ? { remaining_s: remaining } : { elapsed_s: elapsed }) }
     : { ...snapshot.job, [field]: invalid };
    const withdrawn = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job } });
    const fallback = frame(withdrawn).nodes;
    expect(countdown(fallback)).toEqual([]);
    const [elapsed_id, remaining_id] = family === "universal-large" ? ["n25", "n28"] : ["n9", "n12"];
    const unavailable = invalid?.validity === "stale" ? "Stale" : "No reading";
    expect(fallback.find(node => node.id === elapsed_id)?.text)
     .toBe(field === "elapsed_s" ? unavailable : "30m 10s");
    expect(fallback.find(node => node.id === remaining_id)?.text)
     .toBe(field === "remaining_s" ? unavailable : "65m 09s");
    const restored = driver.send({ kind: "machine_snapshot", snapshot });
    expect(countdown(frame(restored).nodes)).toEqual(["1:05:09"]);
    expect([...withdrawn, ...restored].filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   }
  }
  for (const [job,expected] of [
   [{ ...snapshot.job, remaining_s: { ...remaining, validity: "stale" } }, "Stale"],
   [{ state: "running", elapsed_s: elapsed }, "No reading"],
   [{ ...snapshot.job, state: "paused" }, "Est. left"],
   [{ ...snapshot.job, remaining_s: { ...remaining, value: 0 } }, "0:00:00"],
  ] as const) {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, job } });
   expect(effects.some(e => e.kind === "machine_request")).toBe(false);
   const readings = frame(effects).nodes.map(n => n.text);
   expect(readings).not.toContain("1:05:09");
   expect(readings).toContain(expected);
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["cnc", "universal-small"])("%s distinguishes zero from invalid durations on the long bar", async family => {
 const viewport = {...config().viewport, shape: "rect" as const, width: 640, height: 172, orientation: "landscape" as const};
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport});
 const elapsed = {value: 0, unit: "second", validity: "known", observed_at: 1000} as const;
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
  job: {state: "running", elapsed_s: elapsed, remaining_s: {...elapsed, value: 308}},
 };
 try {
  driver.send({kind: "machine_snapshot", snapshot});
  const loaded = await load_controller_screen(driver, family, "live-job-time.yaml", destination);
  const nodes = frame(loaded).nodes;
  for (const [id, text] of [["n9", "0m 00s"], ["n12", "5m 08s"]] as const) {
   const value = nodes.find(node => node.id === id);
   if (!value) throw Error("Missing duration " + id);
   expect(value.text).toBe(text);
   expect(value.clip).toEqual(value.bounds);
  }
  const job = {...snapshot.job, elapsed_s: {...elapsed, value: -1}, remaining_s: {...elapsed, unit: "mm"}};
  const effects = driver.send({kind: "machine_snapshot", snapshot: {...snapshot, job, timestamp: 1001}});
  expect(effects.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
  const invalid = frame(effects).nodes;
  for (const id of ["n9", "n12"]) expect(invalid.find(node => node.id === id)?.text).toBe("No reading");
 } finally {
  driver.runtime.dispose();
 }
});
