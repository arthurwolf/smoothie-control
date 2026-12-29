// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, load_controller_screen } from "./runtime_helpers";

const destination = "shared/machine-v1/information/live-job-time.yaml";
const elapsed = { validity: "known", value: 0, unit: "second", observed_at: 1000 } as const;
const remaining = { ...elapsed, value: 3909 };
const progress = { ...elapsed, unit: "byte" };
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [],
 job: { state: "running", elapsed_s: elapsed, remaining_s: remaining, progress,
  total: { ...progress, value: 1500000 }, percent: { ...elapsed, unit: "percent" } },
};

for (const [family, width, height, shape, paired] of [
 ["printer", 480, 320, "rect", true], ["cnc", 360, 360, "round", true],
 ["universal-small", 360, 360, "round", true], ["universal-small", 320, 240, "rect", true],
 ["universal-large", 600, 400, "rect", true], ["universal-large", 1024, 600, "rect", true],
 ["laser", 640, 172, "rect", false], ["universal-small", 256, 144, "rect", false],
 ["printer", 240, 240, "round", false], ["plotter", 480, 200, "rect", false],
] as const) {
 it(`${family} qualifies each reported duration and byte count at ${width} × ${height}`, async () => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width, height, shape } });
  const rail = family === "universal-large" && width >= 700;
  const [used, left, done, total] = rail ? ["n25", "n28", "n32", "n35"] :
   height <= 159 ? ["n8", "n11", "n15", "n18"] : ["n9", "n12", "n16", "n19"];
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   const opening = await load_controller_screen(driver, family, "live-job-time.yaml", destination);
   expect(opening.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
   const { nodes } = frame(opening);
   const countdown = nodes.filter(node => node.id.endsWith(".time_clock"));
   expect(countdown.map(node => node.text)).toEqual(paired ? ["1:05:09"] : []);
   if (paired) {
    expect(countdown[0]?.clip).toEqual(countdown[0]?.bounds);
    expect(nodes.find(node => node.id === "job_countdown.elapsed")?.text).toBe("Elapsed 0:00:00");
    expect(nodes.some(node => node.id === used || node.id === left)).toBe(false);
   } else {
    expect(nodes.find(node => node.id === used)?.text).toBe("0m 00s");
    expect(nodes.find(node => node.id === left)?.text).toBe("65m 09s");
   }
   expect(nodes.find(node => node.id === done)?.text).toBe("0 B");
   expect(nodes.find(node => node.id === total)?.text).toBe("1.5 MB");
   if (rail) expect(nodes.find(node => node.id === "n15")?.text).toBe("0%");
   const invalid = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 1001, job: {
    ...snapshot.job, remaining_s: { ...remaining, value: null }, progress: { ...progress, unit: "percent" },
    total: { ...progress, value: -1 }, percent: { ...progress, value: 45 },
   } } }, 5000);
   expect(invalid.some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
   const fallback = frame(invalid).nodes;
   expect(fallback.some(node => node.id.endsWith(".time_clock") || node.id === "n15-progress")).toBe(false);
   expect(fallback.find(node => node.id === used)?.text).toBe("0m 00s");
   for (const id of [left, done, total]) expect(fallback.find(node => node.id === id)?.text).toBe("No reading");
   if (rail) expect(fallback.find(node => node.id === "n15")?.text).toBe("No reading");
   const stale = frame(driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, timestamp: 1002, job: {
    ...snapshot.job, state: "paused", elapsed_s: { ...elapsed, validity: "stale" },
    progress: { ...progress, value: 1200 }, total: { ...progress, validity: "stale" },
   } } })).nodes;
   expect(stale.find(node => node.id === used)?.text).toBe("Stale");
   expect(stale.find(node => node.id === left)?.text).toBe("65m 09s");
   expect(stale.find(node => node.id === done)?.text).toBe("1.2 kB");
   expect(stale.find(node => node.id === total)?.text).toBe("Stale");
  } finally { driver.runtime.dispose(); }
 });
}

it("keeps the last reported job time while a refresh is pending or refused", async () => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport: { ...config().viewport, width: 800, height: 480 } });
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  await load_controller_screen(driver, "printer", "live-job-time.yaml", destination);
  driver.send({ kind: "input", event: { kind: "focus", node_id: "n20", source: "button", timestamp: driver.now + 1, repeat: false } });
  const sent = driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  const requests = sent.filter(effect => effect.kind === "machine_request");
  expect(requests.map(request => request.intent.kind)).toEqual(["refresh_status"]);
  const pending = frame(sent).nodes.find(node => node.id === "n20");
  expect(pending?.text).toBe("Checking…");
  expect(pending?.interaction.enabled).toBe(false);
  const denied = driver.send({ kind: "machine_completed", key: requests[0]!.key, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } } });
  expect(denied.some(effect => effect.kind === "machine_request")).toBe(false);
  const result = frame(denied).nodes;
  expect(result.find(node => node.id === "n20")?.text).toBe("Not sent");
  expect(result.find(node => node.id === "n20")?.interaction.enabled).toBe(true);
  expect(result.find(node => node.id === "job_countdown.time_clock")?.text).toBe("1:05:09");
 } finally { driver.runtime.dispose(); }
});
