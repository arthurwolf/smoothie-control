import { describe, expect, it } from "bun:test";
import type { MachineProfile } from "@smoothie-control/contracts";
import { parse_interface_profile } from "../interface_profile";
import { serialize } from "../protocol/gcode_serializer";
import { TelemetryStore } from "../telemetry_store";
import { validate_config } from "../config";
import { config } from "./harness";

const output = (id: string, kind: string, on_code: string, extra: Record<string, unknown> = {}, off_code?: string) =>
 ({ id, kind, unit: kind === "switch" ? "switch" : kind === "heater" ? "celsius" : "pwm", min: 0, max: kind === "switch" ? 1 : 255, write: { on_code, parameter: "S", ...(off_code ? { off_code } : {}) }, ...extra });
const profile = (output_map: unknown[]) => ({ ...config().profile, capabilities: { ...config().profile.capabilities, set_output: true }, output_map }) as unknown as MachineProfile;
const module = (name: string, code: string, pin = "2.4") => `switch.${name}.enable true\nswitch.${name}.input_on_command ${code}\nswitch.${name}.output_pin ${pin}\n`;
const list = (text: string, map: unknown[]) => parse_interface_profile(text, profile(map), "/sd/config");

describe("device list", () => {
 it("should reject a second spindle mapped on the same command", () => {
  for (const kind of ["spindle"]) {
   const one = [output("s0", kind, "M3", { unit: "normalized", max: 1 }, "M5")], two = [...one, output("s1", kind, "M3", { unit: "normalized", max: 1 }, "M5")];
   const check = (map: ReturnType<typeof output>[]) => validate_config({ ...config(), profile: { ...profile(map), units: { ...config().profile.units, s0: "normalized", s1: "normalized" } } });
   expect(check(one).ok).toBe(true);
   expect(check(two)).toMatchObject({ ok: false, error: { message: "Output commands overlap without an evidenced selector" } });
  }
 });
 it("should list two hotends, a bed, a chamber and three fans", () => {
  const found = list("extruder.a.enable true\nextruder.b.enable true\n", [
   output("t0", "heater", "M104", { tool: 0 }), output("t1", "heater", "M104", { tool: 1 }), output("bed", "heater", "M140"), output("chamber", "heater", "M141"),
   output("f0", "fan", "M106", {}, "M107"), output("f1", "fan", "M106.1", {}, "M107.1"), output("f2", "fan", "M106.2", {}, "M107.2"),
  ]);
  expect(found.devices?.map(d => `${d.kind}:${d.id}:${d.role}`)).toEqual(["hotend:t0:hotend", "hotend:t1:hotend", "heater:bed:bed", "heater:chamber:chamber", "fan:f0:", "fan:f1:", "fan:f2:"]);
  expect(found.tool_count).toBe(2);
 });
 it("should count unmapped modules and drop mappings wired to no pin", () => {
  const found = list(module("light", "M355") + module("misc", "M42") + module("fan", "M106", "nc"), [output("f0", "fan", "M106", {}, "M107")]);
  expect(found.devices).toBeUndefined();
  expect(found.unmapped_count).toBe(2);
 });
 it("should treat an M3 module as a spindle unless a switch is mapped on M3", () => {
  const text = module("misc", "M3");
  expect(list(text, []).spindle).toBe(true);
  expect(list(text, [output("mist", "switch", "M3", {}, "M5")]).spindle).toBe(false);
 });
 it("should send only a switch's own codes and reject an unmapped identity", () => {
  const settings = { ...config(), profile: { ...profile([output("light", "switch", "M355", {}, "M356")]), units: { ...config().profile.units, light: "switch" } } };
  const snapshot = new TelemetryStore(settings as never).export_snapshot();
  const text = (id: string, value: number) => {
   const result = serialize(settings as never, { kind: "set_output", output_id: id, value, unit: "switch" }, { ...snapshot, connection_state: "connected", machine_state: "Idle" });
   return result.ok ? result.value[0]!.text : result.error.code;
  };
  expect(text("light", 1)).toBe("M355\n");
  expect(text("light", 0)).toBe("M356\n");
  expect(text("light", 0.5)).toBe("out_of_range");
  expect(text("other", 1)).toBe("unsupported_operation");
 });
});
