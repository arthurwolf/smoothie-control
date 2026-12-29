// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type JsonValue } from "@smoothie-control/contracts";
import { config, Driver, frame } from "./runtime_helpers";

it("keeps controller choices local until Save and distinguishes incompatible HTTP drafts", async () => {
 const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/controller-profile.yaml", import.meta.url)).bytes();
 const driver = new Driver({ registry: COMPONENT_REGISTRY, capabilities: { target_pi: true },
  viewport: { ...config().viewport, width: 800, height: 480 } });
 try {
  const path = "controller-profile.yaml";
  const request = driver.send({ kind: "start", interface_id: "fixture-revision", entry_screen: path }).find(effect => effect.kind === "read_content");
  if (!request) throw Error("Controller setup did not request the screen");
  const initial = frame(driver.send({ kind: "content_loaded", path, key: request.key, bytes }));
  expect(initial.nodes.some(node => node.id === "profile_baud")).toBe(true);
  const connected = frame(driver.send({kind: "host_root_changed", root: "live", value: {controller_profile: {endpoint: "/dev/fixture",firmware_version:"fixture-2"}}}));
  expect(connected.nodes.find(node => node.id === "profile_connection_warning")?.text)
   .toBe("Changing the connection does not stop a running job.");
  expect(connected.nodes.find(node => node.id === "profile_endpoint_label.text")?.text).toBe("Serial device");
  expect(connected.nodes.find(node => node.id === "profile_usb_label.text")?.text).toBe("USB serial");
  expect(connected.nodes.find(node => node.id === "profile_active_firmware")?.text).toBe("Required firmware: fixture-2");
  expect(connected.nodes.find(node => node.id === "profile_axes_label.text")?.text).toBe("Configured axes");
  expect(connected.nodes.some(node => node.id === "profile_installation_label.text")).toBe(false);
  /** Select a control through physical focus and activation without a connected controller. */
  function activate(node_id: string) {
   driver.send({ kind: "input", event: { kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false } });
   expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
   return driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } });
  }
  activate("profile_allow_job_cancel.trigger");
  const opted_in = activate("profile_allow_job_cancel.hit.1");
  const scanned = activate("profile_scan");
  expect(scanned.filter(effect=>effect.kind==="setting_write" || effect.kind==="machine_request"))
   .toEqual([{kind:"setting_write",key:"controller_profile.scan",value:true}]);
  const scanning = frame(driver.send({kind:"host_root_changed",root:"live",value:{
   controller_profile:{endpoint:"/dev/fixture",firmware_version:"fixture-2"},serial_scan_busy:true,serial_scan_result:"Scanning serial ports…"}}));
  expect(scanning.nodes.find(node=>node.id==="profile_scan")?.interaction.enabled).toBe(false);
  const detected = frame(driver.send({kind:"host_root_changed",root:"live",value:{
   controller_profile:{endpoint:"/dev/fixture",firmware_version:"fixture-2"},serial_scan_result:"/dev/ttyACM2 · USB board-42"}}));
  expect(detected.nodes.find(node=>node.id==="profile_scan_result")?.text).toBe("/dev/ttyACM2 · USB board-42");
  expect(opted_in.some(effect => effect.kind === "machine_request" || effect.kind === "setting_write")).toBe(false);
  const serial_save = activate("profile_save").find(effect => effect.kind === "setting_write");
  expect(String(serial_save?.value).split("\n")[2]).toBe("/dev/fixture");
  expect(String(serial_save?.value).split("\n")[4]).toBe("");
  expect(String(serial_save?.value).split("\n").slice(9)).toEqual(["off", "on", "fixture-2"]);
  activate("profile_allow_job_cancel.trigger");
  activate("profile_allow_job_cancel.hit.0");
  const network = activate("profile_transport.button.1");
  expect(frame(network).nodes.some(node=>node.id==="profile_scan" || node.id==="profile_scan_result")).toBe(false);
  expect(network.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
  expect(frame(network).nodes.some(node => node.id === "profile_http_version")).toBe(true);
  expect(frame(network).nodes.find(node => node.id === "profile_http_version.message")?.text)
   .toBe("HTTP requires Smoothieware V2");
  const blocked = frame(network).nodes.find(node => node.id === "profile_save");
  expect(blocked?.interaction.enabled).toBe(false);
  if (!blocked || blocked.clip.width <= 0 || blocked.clip.height <= 0) throw Error("Save target not visible");
  for (const kind of ["pointer_down", "pointer_up"] as const) {
   const effects = driver.send({kind:"input", event:{kind,id:1,source:"touch",timestamp:driver.now+1,repeat:false,
    x:blocked.clip.x+blocked.clip.width/2,y:blocked.clip.y+blocked.clip.height/2}});
   expect(effects.filter(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toEqual([]);
  }
  expect(frame(network).nodes.some(node => node.id === "profile_baud")).toBe(false);
  expect(frame(network).nodes.find(node => node.id === "profile_endpoint_label.text")?.text).toBe("HTTP origin");
  expect(frame(network).nodes.some(node => node.id === "profile_usb_label.text")).toBe(false);
  expect(frame(network).nodes.some(node => node.id === "profile_installation_format")).toBe(false);
  const version = activate("profile_generation.button.1");
  expect(version.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
  expect(frame(version).nodes.some(node => node.id === "profile_http_version")).toBe(false);
  expect(frame(version).nodes.find(node => node.id === "profile_save")?.interaction.enabled).toBe(true);
  expect(frame(version).nodes.some(node => node.id === "profile_installation_id")).toBe(true);
  expect(frame(version).nodes.find(node => node.id === "profile_installation_label.text")?.text).toBe("Installation ID");
  expect(frame(version).nodes.find(node => node.id === "profile_installation_format")?.text).toBe("32 lowercase hex digits");
  const save = activate("profile_save");
  expect(save.some(effect => effect.kind === "setting_write" && effect.key === "controller_profile.save" &&
   String(effect.value).startsWith("v2\nhttp\n"))).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each([
 [800, 480, "rect"], [172, 640, "rect"], [640, 172, "rect"], [360, 360, "round"],
] as const)("keeps supported serial rates and exact entry local on %i × %i %s", async (width, height, shape) => {
 const path = "controller-profile.yaml";
 const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/controller-profile.yaml", import.meta.url)).bytes();
 const viewport = { ...config().viewport, width, height, shape, orientation: height > width ? "portrait" as const : "landscape" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, capabilities: { target_pi: true }, viewport });
 const key = () => ({ source: "keyboard" as const, repeat: false, timestamp: driver.now + 1 });
 /** Exercise physical focus separately from activation. */
 function activate(node_id: string) {
  driver.send({ kind: "input", event: { kind: "focus", node_id, ...key() } });
  expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
  return driver.send({ kind: "input", event: { kind: "activate", ...key() } });
 }
 try {
  const request = driver.send({ kind: "start", interface_id: "fixture-revision", entry_screen: path }).find(effect => effect.kind === "read_content");
  if (!request) throw Error("Controller setup did not request the screen");
  driver.send({ kind: "content_loaded", path, key: request.key, bytes });
  const connected = frame(driver.send({kind: "host_root_changed", root: "live", value: {controller_profile: {endpoint: "/dev/fixture"}}}));
  expect(connected.nodes.find(node => node.id === "profile_connection_warning")?.text)
   .toBe("Changing the connection does not stop a running job.");
  const opened = frame(activate("rate_options.face"));
  const rates = ["9600", "19200", "38400", "57600", "115200", "230400", "460800", "921600"];
  expect(opened.nodes.filter(node => node.id.startsWith("rates.row_text.")).map(node => node.text)).toEqual(rates);
  for (const [index, rate] of rates.entries()) {
   const picked = activate("rates.hit." + index);
   expect(picked.some(effect => effect.kind === "machine_request" || effect.kind === "setting_write")).toBe(false);
   expect(frame(picked).nodes.find(node => node.id === "profile_baud")?.value).toBe(rate);
  }
  activate("rate_options.face");
  driver.send({ kind: "input", event: { kind: "focus", node_id: "profile_baud", ...key() } });
  driver.send({ kind: "input", event: { kind: "text", text: "57600", edit_mode: "replace", ...key() } });
  const committed = driver.send({ kind: "input", event: { kind: "key", key: "Enter", modifiers: [], pressed: true, ...key() } });
  expect(committed.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
  expect(frame(committed).nodes.some(node => node.id === "profile_travel")).toBe(false);
  const live = {controller_profile:{endpoint:"/dev/fixture"}, pi_travel:{revision:"12", pending:false, writable:false}};
  const uncertain = frame(driver.send({kind:"host_root_changed",root:"live",value:{
   ...live, machine_request_result:{delivery:"outcome_unknown",ok:false},
  }}));
  expect(uncertain.nodes.find(n=>n.id==="profile_request_unknown.message")?.text)
   .toBe("Latest request: outcome unknown. Check the controller before retrying.");
  expect(uncertain.nodes.some(n=>n.id==="profile_request_result")).toBe(false);
  expect(uncertain.nodes.find(n=>n.id==="profile_link_state.label")?.text).toBe("Controller link");
  const states: Record<string, JsonValue>[] = [{controller_profile_pending:true}, {controller_profile_applying:true}, {controller_profile_save:{type:"saving"}}, {}];
  for (const busy of states) {
   const updated = driver.send({kind:"host_root_changed", root:"live", value:{...live, ...busy}});
   expect(updated.some(effect => effect.kind === "machine_request" || effect.kind === "setting_write")).toBe(false);
   const travel = frame(updated).nodes.find(node => node.id === "profile_travel");
   expect(travel?.interaction.enabled).toBe(Object.keys(busy).length === 0);
  }
  for (const [error,text] of [
   ["firmware_version_mismatch","Firmware version differs from the saved version."],
   ["firmware_identity_mismatch","Check the Smoothieware generation."],
  ] as const) {
   const update = driver.send({kind:"host_root_changed",root:"live",value:{...live,controller_identity:{status:"rejected",error}}});
   expect(frame(update).nodes.find(n=>n.id==="profile_identity_status")?.text).toBe(text);
   expect(update.some(e=>e.kind==="machine_request" || e.kind==="setting_write")).toBe(false);
  }
  const queued = frame(driver.send({kind:"host_root_changed",root:"live",value:{
   ...live,controller_profile_pending:true,
   controller_profile_save:{type:"saved",endpoint:"/dev/ttyACM1",usb_serial:"board-two"}}}));
  expect(queued.nodes.find(n=>n.id==="profile_active_status")?.text).toContain("/dev/fixture");
  expect(queued.nodes.find(n=>n.id==="profile_next_connection")?.text)
   .toBe("Next connection: /dev/ttyACM1 · USB board-two");
  const network_target = frame(driver.send({kind:"host_root_changed",root:"live",value:{
   ...live,controller_profile_pending:true,controller_profile_save:{type:"saved",endpoint:"http://panel.local",
    installation_id:"626f1b82d25d354c2080f7ca681e0855"}}}));
  expect(network_target.nodes.find(n=>n.id==="profile_next_connection")?.text)
   .toBe("Next connection: http://panel.local · Installation 626f1b82d25d354c2080f7ca681e0855");
  const cleared = frame(driver.send({kind:"host_root_changed",root:"live",value:live}));
  expect(cleared.nodes.some(n=>n.id==="profile_next_connection")).toBe(false);
  const opening = activate("profile_travel");
  const read = opening.find(effect => effect.kind === "read_content");
  if (!read) throw Error("Controller setup did not request Machine travel");
  expect(read.path).toBe("shared/device-v1/responsive/pi-travel.yaml");
  const travel_bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/pi-travel.yaml", import.meta.url)).bytes();
  const arrived = driver.send({kind:"content_loaded", path:read.path, key:read.key, bytes:travel_bytes});
  expect(frame(arrived).nodes.some(node => node.id === "pi_travel_save")).toBe(false);
  const returning = activate("pi_travel_back");
  expect([...opening, ...arrived, ...returning].some(effect =>
   effect.kind === "machine_request" || effect.kind === "setting_write")).toBe(false);
  expect(frame(returning).nodes.find(node => node.id === "profile_baud")?.value).toBe("57600");
  driver.send({ kind: "viewport_changed", viewport: { ...viewport, width: 480, height: 480, shape: "rect", orientation:"landscape" } });
  activate("profile_transport.button.1");
  const restored = frame(activate("profile_transport.button.0"));
  expect(restored.nodes.find(node => node.id === "profile_baud")?.value).toBe("57600");
  const save = activate("profile_save");
  expect(save.flatMap(effect => effect.kind === "setting_write" ? [String(effect.value).split("\n")[3]] : [])).toEqual(["57600"]);
 } finally {
  driver.runtime.dispose();
 }
});

for (const [file, prefix, title] of [
 ["controller-profile", "profile", "Controller setup"],
 ["ethernet", "ethernet", "Ethernet"],
 ["raspberry-login", "login", "Panel login"],
] as const) {
 it.each([[256,144,"rect"], [172,640,"rect"], [360,360,"round"], [800,480,"rect"]] as const)(
  file + " names the unavailable task and keeps both exits accessible on %i × %i %s",
  async (width, height, shape) => {
   const path = "shared/device-v1/responsive/" + file + ".yaml";
   const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities:{target_pi:false}, viewport:{
    ...config().viewport, width, height, shape, orientation:height > width ? "portrait" : "landscape",
   }});
   try {
    driver.load({schema_version:"0.1", id:"origin", root:{kind:"container", id:"setup_origin", children:[]}});
    const read = driver.send({kind:"navigate", target:path, mode:"push"}).find(e => e.kind === "read_content");
    if (!read) throw Error("Missing device screen " + file);
    const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/" + file + ".yaml", import.meta.url)).bytes();
    const loaded = driver.send({kind:"content_loaded", path, key:read.key, bytes});
    expect(loaded.some(e => e.kind === "machine_request" || e.kind === "setting_write")).toBe(false);
    const view = frame(loaded);
    const base = prefix + "_unavailable_";
    for (const [part, text] of [["title",title], ["description","Raspberry Pi only"]]) {
     const node = view.nodes.find(n => n.id === base + "message." + part);
     if (!node) throw Error("Missing " + part);
     expect(node.text).toBe(text);
     expect(node.bounds.height).toBeGreaterThan(0);
     expect(node.clip).toEqual(node.bounds);
    }
    for (const action of ["stop", "back"]) {
     const node_id = base + action;
     const effects = driver.send({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now+1, repeat:false}});
     expect(effects.some(e => e.kind === "machine_request" || e.kind === "setting_write")).toBe(false);
     expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
    }
    const returned = driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}});
    expect(returned.some(e => e.kind === "machine_request" || e.kind === "setting_write")).toBe(false);
    expect(frame(returned).nodes.some(node => node.id === "setup_origin")).toBe(true);
   } finally { driver.runtime.dispose(); }
  });
}

it.each([[256,144],[172,640],[240,240],[320,240],[360,360],[480,320],[640,172],[800,480]] as const)(
 "should expose serial discovery without connecting or enrolling at %i × %i", async (width,height) => {
  const driver = new Driver({registry:COMPONENT_REGISTRY,capabilities:{target_pi:true},viewport:{
   ...config().viewport,width,height,shape:width===height?"round":"rect",orientation:height>width?"portrait":"landscape",
  }});
  try {
   const path = "controller-profile.yaml";
   const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/" + path,import.meta.url)).bytes();
   const request = driver.send({kind:"start",interface_id:"printer",entry_screen:path}).find(e=>e.kind==="read_content");
   if (!request) throw Error("Controller setup missing");
   driver.send({kind:"content_loaded",path,key:request.key,bytes});
   const focused = frame(driver.send({kind:"input",event:{kind:"focus",node_id:"profile_scan",
    source:"button",timestamp:driver.now+1,repeat:false}}));
   const button = focused.nodes.find(node=>node.id==="profile_scan");
   expect(button?.interaction.enabled).toBe(true);
   expect(button?.clip.height).toBeGreaterThan(0);
   expect(button?.clip.width).toBeGreaterThan(0);
   const actions = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   expect(actions.filter(e=>e.kind==="setting_write" || e.kind==="machine_request"))
    .toEqual([{kind:"setting_write",key:"controller_profile.scan",value:true}]);
   for (const serial_scan_result of ["No matching serial ports","/dev/serial0\n/dev/ttyACM0 · USB test-board"]) {
    const effects = driver.send({kind:"host_root_changed",root:"live",value:{serial_scan_result}});
    expect(effects.some(e=>e.kind==="setting_write" || e.kind==="machine_request")).toBe(false);
    expect(frame(effects).nodes.find(node=>node.id==="profile_scan_result")?.text).toBe(serial_scan_result);
    expect(frame(effects).nodes.some(node=>node.id==="profile_use_usb")).toBe(false);
   }
   const choice = {endpoint:"/dev/serial/by-id/usb-Smoothie-board42-if00",usb_serial:"board42"};
   const profile = {endpoint:"/dev/ttyACM4",usb_serial:"old",allow_job_pause:"on",allow_software_stop:"on",allow_job_cancel:"on"};
   const scan = driver.send({kind:"host_root_changed",root:"live",value:{
    controller_profile:profile,serial_scan_choice:choice,serial_scan_result:"/dev/ttyUSB1 · USB board42\n"+choice.endpoint}});
   expect(scan.some(e=>e.kind==="setting_write" || e.kind==="machine_request")).toBe(false);
   driver.send({kind:"input",event:{kind:"focus",node_id:"profile_endpoint",source:"keyboard",timestamp:driver.now+1,repeat:false}});
   driver.send({kind:"input",event:{kind:"text",text:"/dev/ttyUSB5",edit_mode:"replace",source:"keyboard",timestamp:driver.now+1,repeat:false}});
   driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,source:"keyboard",timestamp:driver.now+1,repeat:false}});
   const fill = frame(driver.send({kind:"input",event:{kind:"focus",node_id:"profile_use_usb",
    source:"button",timestamp:driver.now+1,repeat:false}})).nodes.find(n=>n.id==="profile_use_usb");
   expect(fill?.clip.height).toBeGreaterThan(0);
   expect(fill?.clip.width).toBeGreaterThan(0);
   const changed = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   expect(changed.some(e=>e.kind==="setting_write" || e.kind==="machine_request")).toBe(false);
   const updated = frame(changed);
   expect(updated.nodes.some(n=>n.id==="profile_endpoint" || n.id==="profile_usb")).toBe(false);
   expect(updated.nodes.find(n=>n.id==="profile_selected_endpoint")?.text).toBe("Selected: "+choice.endpoint);
   expect(updated.nodes.find(n=>n.id==="profile_selected_serial")?.text).toBe("USB serial: "+choice.usb_serial);
   expect(updated.nodes.find(n=>n.id==="profile_use_usb")?.text).toBe("Use manual entry");
   driver.send({kind:"input",event:{kind:"focus",node_id:"profile_save",source:"button",timestamp:driver.now+1,repeat:false}});
   const saved = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   const values = String(saved.find(e=>e.kind==="setting_write")?.value).split("\n");
   expect(values[2]).toBe(choice.endpoint);
   expect(values[4]).toBe(choice.usb_serial);
   expect(values.slice(7,11)).toEqual(["off","","off","off"]);
   expect(saved.some(e=>e.kind==="machine_request")).toBe(false);
   const retired = frame(driver.send({kind:"host_root_changed",root:"live",value:{controller_profile:profile}}));
   expect(retired.nodes.some(n=>n.id==="profile_scan_result")).toBe(false);
   expect(retired.nodes.find(n=>n.id==="profile_use_usb")?.text).toBe("Use manual entry");
   expect(retired.nodes.find(n=>n.id==="profile_selected_endpoint")?.text).toBe("Selected: "+choice.endpoint);
   driver.send({kind:"input",event:{kind:"focus",node_id:"profile_use_usb",source:"button",timestamp:driver.now+1,repeat:false}});
   const manual = frame(driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}}));
   expect(manual.nodes.find(n=>n.id==="profile_endpoint")?.text).toBe("/dev/ttyUSB5");
   expect(manual.nodes.find(n=>n.id==="profile_usb")?.text).toBe("old");
   driver.send({kind:"input",event:{kind:"focus",node_id:"profile_save",source:"button",timestamp:driver.now+1,repeat:false}});
   const restored = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   const manual_fields = String(restored.find(e=>e.kind==="setting_write")?.value).split("\n");
   expect(manual_fields[2]).toBe("/dev/ttyUSB5");
   expect(manual_fields[4]).toBe("old");
   expect(manual_fields.slice(7,11)).toEqual(["off","","off","off"]);
   for (const [error, message] of [
    ["console_unknown", "Serial connection blocked · System console status unavailable"],
    ["invalid_transport", "Invalid or reserved port · Check the saved connection"],
    ["transport_busy", "Controller port in use"],
    ["installation_identity_unverified", "Configuration read blocked · Check the installation ID"],
    ["transport_unavailable", "Controller unavailable · Check the saved address or cable"],
   ] as const) {
    const effects = driver.send({kind:"host_root_changed",root:"live",value:{
     controller_profile:{endpoint:error==="installation_identity_unverified"?"http://printer.local":"/dev/serial0"},
     controller_identity:{status:error==="installation_identity_unverified"?"rejected":"unavailable",error},
    }});
    expect(effects.some(e=>e.kind==="setting_write" || e.kind==="machine_request")).toBe(false);
    expect(frame(effects).nodes.find(node=>node.id==="profile_identity_status")?.text).toBe(message);
   }
  } finally { driver.runtime.dispose(); }
 });

it.each(["USB serial","generation","transport","firmware"])("should retire saved controls after a change of %s", async change => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,capabilities:{target_pi:true}});
 const path = "controller-profile.yaml";
 const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/" + path,import.meta.url)).bytes();
 const key = () => ({source:"keyboard" as const,repeat:false,timestamp:driver.now+1});
 /** Trigger a real form choice through the focused control. */
 function activate(node_id: string) {
  driver.send({kind:"input",event:{kind:"focus",node_id,...key()}});
  expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
  return driver.send({kind:"input",event:{kind:"activate",...key()}});
 }
 /** Inspect the form sent to the host without writing operator storage. */
 function fields(): string[] {
  return String(activate("profile_save").find(e=>e.kind==="setting_write")?.value).split("\n");
 }
 try {
  driver.send({kind:"host_root_changed",root:"live",value:{controller_profile:{
   endpoint:"/dev/ttyACM0",generation:"v1",transport:"Serial",usb_serial:"board-one",
   allow_job_pause:"on",allow_software_stop:"on",allow_job_cancel:"on"}}});
  const read = driver.send({kind:"start",interface_id:"printer",entry_screen:path}).find(e=>e.kind==="read_content");
  if (!read) throw Error("Controller form missing");
  driver.send({kind:"content_loaded",path,key:read.key,bytes});
  expect(fields().slice(7)).toEqual(["on","","on","on",""]);
  if (change==="USB serial" || change==="firmware") {
   driver.send({kind:"input",event:{kind:"focus",node_id:change==="firmware"?"profile_firmware_version":"profile_usb",...key()}});
   driver.send({kind:"input",event:{kind:"text",text:change==="firmware"?"build-2":"board-two",edit_mode:"replace",...key()}});
   driver.send({kind:"input",event:{kind:"key",key:"Enter",modifiers:[],pressed:true,...key()}});
  } else {
   activate("profile_"+change+".button.1");
   activate("profile_"+change+".button.0");
  }
  const changed = fields();
  expect(changed[4]).toBe(change==="USB serial"?"board-two":"board-one");
  expect(changed.slice(7)).toEqual(["off","","off","off",change==="firmware"?"build-2":""]);
 } finally { driver.runtime.dispose(); }
});

for (const [width, height] of [[320, 240], [800, 480]] as const) {
 for (const action of ["switch", "disconnect"] as const) {
  it(`should offer only the reviewed ${action} action and Keep connection at ${width} × ${height}`, async () => {
   const bytes = await Bun.file(new URL("../../../../examples/shared-screens/device-v1/responsive/controller-profile.yaml", import.meta.url)).bytes();
   const driver = new Driver({registry: COMPONENT_REGISTRY, capabilities: {target_pi: true},
    viewport: {...config().viewport, width, height}});
   const path = "controller-profile.yaml";
   const message = "Last job state: running. Monitoring will stop. The machine may keep running.";
   const is_switch = action === "switch";
   const selected = is_switch ? "profile_confirm_connect" : "profile_confirm_disconnect";
   const other = is_switch ? "profile_confirm_disconnect" : "profile_confirm_connect";
   try {
    const read = driver.send({kind:"start", interface_id:"fixture-revision", entry_screen:path}).find(e => e.kind === "read_content");
    if (!read) throw Error("Controller setup did not request its content");
    driver.send({kind:"content_loaded", path, key:read.key, bytes});
    const live = {controller_profile:{endpoint:"/dev/fixture"}, controller_profile_pending:is_switch};
    for (const keep of [true, false]) {
     const view = frame(driver.send({kind:"host_root_changed", root:"live",
      value:{...live, profile_review_action:action, profile_review_message:message}}));
     expect(view.nodes.find(n => n.id === "profile_review_warning")?.text).toBe(message);
     expect(view.nodes.some(n => n.id === other)).toBe(false);
     const node_id = keep ? "profile_keep_connection" : selected;
     driver.send({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now + 1, repeat:false}});
     expect(driver.runtime.get_snapshot().focus_id).toBe(node_id);
     const effects = driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now + 1, repeat:false}});
     expect(effects.filter(e => e.kind === "setting_write" || e.kind === "machine_request")).toEqual([
      {kind:"setting_write", key:keep ? "controller_profile.keep" : "controller_profile.confirm", value:keep || is_switch},
     ]);
     const retired = frame(driver.send({kind:"host_root_changed", root:"live", value:live}));
     expect(retired.nodes.some(n => n.id === selected || n.id === "profile_keep_connection")).toBe(false);
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}
