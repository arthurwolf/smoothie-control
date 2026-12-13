import { describe, expect, it } from "bun:test";
import { serialize } from "../protocol/gcode_serializer";
import { TelemetryStore } from "../telemetry_store";
import { config } from "./harness";

describe("work coordinate systems G54 to G59.3", () => {
 it("should read each reported system back as its index", () => {
  const codes = ["G54", "G55", "G56", "G57", "G58", "G59", "G59.1", "G59.2", "G59.3"];
  for (const [position, code] of codes.entries()) {
   const store = new TelemetryStore(config());
   store.observe(`[GC:G0 ${code} G21]`, "modal_state", 1);
   expect(store.export_snapshot().work_offset?.value).toBe(position + 1);
  }
 });
 it("should select and zero systems 7 to 9 and reject 10", () => {
  const base = config();
  const settings = { ...base, profile: { ...base.profile, capabilities: { ...base.profile.capabilities, work_offset: true } } };
  const state = { ...new TelemetryStore(settings).export_snapshot(), connection_state: "connected" as const, machine_state: "Idle", timestamp: 1, job: { state: "idle" as const, paused: false } };
  const text = (intent: Record<string, unknown>) => {
   const result = serialize(settings, intent as never, state);
   return result.ok ? result.value.map(line => line.text).join("") : result.error.code;
  };
  for (const [index, code] of [[7, "G59.1"], [8, "G59.2"], [9, "G59.3"]] as const) {
   expect(text({ kind: "set_work_offset", index })).toBe(`${code}\n`);
   expect(text({ kind: "set_work_offset", index, zero_axes: ["linear"] })).toBe(`G10 L20 P${index} X0\n`);
  }
  expect(text({ kind: "set_work_offset", index: 10 })).toBe("out_of_range");
 });
});
