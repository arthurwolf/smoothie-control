// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];
const fixture: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: {}, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
};
const voltage = { value: 24.1, unit: "volt", validity: "known", observed_at: 1 } as const;
const current = { ...voltage, unit: "ampere", value: 0 };
const rssi = { ...voltage, unit: "dbm", value: -64 };
const network = { connected: true, ssid: "Workshop", rssi };

it.each(families.filter(family => family !== "universal-large"))(
 "%s keeps controller navigation beside scrolling network readings on short displays", async family => {
  const viewport = {...config().viewport, width:320, height:240, shape:"rect" as const, orientation:"landscape" as const};
  const driver = new Driver({registry:COMPONENT_REGISTRY, viewport, controls:"two_button"});
  try {
   driver.send({kind:"machine_snapshot", snapshot:{...fixture, network}});
   const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "live-network.yaml")));
   for (const [width, height] of [[320,240], [400,180], [640,172], [480,240]] as const) {
    const view = width === 320 ? initial : frame(driver.send({kind:"viewport_changed", viewport:{...viewport, width, height}}));
    const readings = view.nodes.find(n => n.id === "host_network_readings");
    const connection = view.nodes.find(n => n.id === "n6");
    if (!readings || !connection) throw Error("Missing network readings or controller link");
    expect(connection.clip).toEqual(connection.bounds);
    expect(connection.bounds.height).toBeGreaterThanOrEqual(48);
    expect(connection.bounds.x).toBeGreaterThan(readings.bounds.x + readings.bounds.width);
    const effects = driver.send({kind:"machine_snapshot", snapshot:{
     ...fixture, timestamp:driver.now + 1, network:{...network, ssid:"Workshop-upper-floor-printer-bay"},
    }});
    expect(effects.some(e => e.kind === "machine_request")).toBe(false);
    expect(frame(effects).nodes.find(n => n.id === connection.id)?.bounds).toEqual(connection.bounds);
   }
   driver.send({kind:"input", event:{kind:"focus",node_id:"n6",source:"button",timestamp:driver.now+1,repeat:false}});
   const opened = driver.send({kind:"input", event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   expect(opened.some(e => e.kind === "read_content" && e.path.endsWith("connection.yaml"))).toBe(true);
   expect(opened.some(e => e.kind === "machine_request")).toBe(false);
  } finally { driver.runtime.dispose(); }
 });

/** Read the painted text without relying on child positions. */
function texts(view: RenderFrame): (string | undefined)[] {
 return view.nodes.map(n => n.text);
}

it.each(families)("%s distinguishes an unhomed axis from a missing homing report", async family => {
 const small = family === "universal-small";
 const viewport = { ...config().viewport, width: small ? 256 : 1024, height: small ? 144 : 600,
  shape: "rect" as const, orientation: "landscape" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 const axes = { lift: { value: 10, unit: "mm", observed_at: 1000, validity: "known" as const } };
 const snapshot = { ...fixture, axes, machine_axes: axes, configured_axes: { Z: "lift" } };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const initial = frame(await deliver_authored(driver, request_controller_screen(driver, family, "axis-info.yaml")));
  const unknown = "Ref: ?";
  expect(texts(initial)).toContain(unknown);
  for (const [state, label] of [["known_homed", "Homed"], ["known_unhomed", "Unhomed"], ["unknown", unknown]] as const) {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: {
    ...snapshot, timestamp: driver.now + 1, homed: { lift: state, z: "known_homed" },
   } });
   expect(effects.filter(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toEqual([]);
   expect(texts(frame(effects)).filter(text => text === "Homed" || text === "Unhomed" || text === unknown)).toEqual([label]);
  }
 } finally {
  driver.runtime.dispose();
 }
});

for (const page of ["diagnostics", "live-network", "live-power"]) {
 it.each(families)("%s handles current and unavailable host observations in " + page, async family => {
  const small = family === "universal-small";
  const viewport = { ...config().viewport, width: small ? 360 : 800, height: small ? 360 : 480,
   shape: small ? "round" as const : "rect" as const };
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
  /** Inject only host readings. Updating them must never issue a command. */
  function report(changes: Partial<MachineSnapshot>): RenderFrame {
   const effects = driver.send({ kind: "machine_snapshot", snapshot: { ...fixture, ...changes, timestamp: driver.now + 1 } });
   expect(effects.filter(e => e.kind === "machine_request" || e.kind === "diagnostic")).toEqual([]);
   return frame(effects);
  }
  try {
   driver.send({ kind: "machine_snapshot", snapshot: fixture });
   const loaded = frame(await deliver_authored(driver, request_controller_screen(driver, family, page + ".yaml")));
   expect(texts(loaded)).toContain("No reading");
   if (page === "diagnostics") {
    expect(texts(loaded)).toContain("Host SD card");
    expect(texts(loaded)).toContain("Unknown");
    expect(texts(report({ sd_present: false }))).toContain("Missing");
    const present = texts(report({ sd_present: true }));
    expect(present.filter(text => text === "Host SD card")).toHaveLength(1);
    expect(present).toContain("Present");
    expect(present).not.toContain("Ready");
    expect(texts(report({}))).toContain("Unknown");
    expect(texts(report({ sd_present: true }))).toContain("Present");
    if (family === "universal-large") return;
    for (const [width, height] of [[256, 144], [172, 640], [640, 172], [800, 480], [1280, 720]] as const) {
     if (small && width >= 800) continue;
     const resized = driver.send({ kind: "viewport_changed", viewport: { ...config().viewport,
      width, height, orientation: width > height ? "landscape" : "portrait" } });
     expect(resized.some(effect => effect.kind === "machine_request" || effect.kind === "diagnostic")).toBe(false);
     const view = frame(resized);
     expect(texts(view)).toContain("Host SD card");
     expect(texts(view)).toContain("Present");
     expect(texts(view)).not.toContain("Ready");
     if (width >= 800 || width === 256) {
      const links = view.nodes.filter(n => ["Inputs", "Power", "Network"].includes(n.text ?? ""));
      expect(links).toHaveLength(3);
      expect(new Set(links.map(n => n.bounds.y)).size).toBe(1);
      for (const link of links) expect(link.clip).toEqual(link.bounds);
     }
     if (width >= 800) {
      const detect = view.nodes.find(n => n.text === "Detect machine");
      if (!detect) throw Error("Missing machine detection route");
      expect(detect.clip).toEqual(detect.bounds);
     }
    }
   } else if (page === "live-network") {
    const good = texts(report({ network }));
    expect(good).toContain("-64 dBm");
    if (!small) expect(good).toContain("72%");
    for (const changed of [{ ...network, connected: false }, { ...network, ssid: "" },
     { ...network, rssi: { ...rssi, validity: "stale" as const } }, { ...network, rssi: { ...rssi, unit: "volt" } }]) {
     expect(texts(report({ network: changed }))).not.toContain("72%");
    }
   } else {
    const good = texts(report({ power: { state: "on", voltage, current } }));
    expect(good).toContain(small ? "24.1 V" : "24.10");
    expect(good).toContain(small ? "0 A" : "0.00");
    const stale = report({ power: { state: "on", voltage: { ...voltage, validity: "stale" } } });
    expect(stale.nodes.some(n => n.text?.startsWith("Stale"))).toBe(true);
    expect(texts(stale)).not.toContain("24.10");
    expect(texts(report({ power: { state: "on", current: { ...current, value: 0.125 } } }))).toContain("0.125 A");
   }
  } finally {
   driver.runtime.dispose();
  }
 });
}

it.each(families)("%s should suppress uncertain coordinates and restore a reported zero on the configured axis", async family => {
 const viewport = {...config().viewport,width:1024,height:600,shape:"rect" as const};
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport,controls:"two_button"});
 /** The controller keeps its raw number when it cannot identify the current length mode. */
 function reported(validity: "known"|"unknown"|"stale", unit: string): MachineSnapshot {
  const axes = {lift:{value:validity==="known"?0:123.5,unit,validity,observed_at:1000}};
  return {...fixture,axes,machine_axes:axes,configured_axes:{Z:"lift"}};
 }
 try {
  driver.send({kind:"machine_snapshot",snapshot:reported("unknown","controller_length")});
  const initial = await deliver_authored(driver,request_controller_screen(driver,family,"axis-info.yaml"));
  expect(initial.some(e=>e.kind==="machine_request")).toBe(false);
  expect(texts(frame(initial))).toContain("Unit unknown");
  expect(texts(frame(initial)).join(" ")).not.toContain("123.5");
  for (const [validity,unit,message] of [
   ["stale","controller_length","Stale"],["known","mm","0 mm"],
   ["stale","mm","Stale"],["unknown","mm","No reading"],["known","mm","0 mm"],
  ] as const) {
   const effects = driver.send({kind:"machine_snapshot",snapshot:{...reported(validity,unit),timestamp:driver.now+1}});
   expect(effects.filter(e=>e.kind==="machine_request" || e.kind==="diagnostic")).toEqual([]);
   const labels = texts(frame(effects));
   expect(labels).toContain(message);
   expect(labels.join(" ")).not.toContain("123.5");
   if (validity!=="known") expect(labels).not.toContain("0 mm");
  }
 } finally {
  driver.runtime.dispose();
 }
});
