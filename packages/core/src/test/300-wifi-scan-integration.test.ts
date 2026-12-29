// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { authored_screen_bytes, config, Driver, frame, screen } from "./runtime_helpers";

const sizes = [
 [800, 480, "rect"], [1100, 420, "rect"], [320, 240, "rect"],
 [360, 360, "round"], [256, 144, "rect"], [359, 359, "round"], [640, 172, "rect"],
] as const;

for (const shared of [false, true]) {
 const path = shared ? "shared/device-v1/responsive/wifi-networks.yaml" : "wifi-networks.yaml";
 for (const [width, height, shape] of sizes) {
  it(`distinguishes missing scan data at ${width} × ${height} on ${path}`, async () => {
   const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width, height, shape}});
   try {
    driver.load(screen("origin", [
     {kind:"button", id:"wifi_password", text:"Password"},
     {kind:"button", id:"wifi_connect", text:"Connect"},
    ]));
    for (const [secure, ssid, clears] of [[true, "Atelier", false], [true, "Étage", true], [false, "Atelier", true]] as const) {
     driver.send({kind:"host_root_changed", root:"settings", value:{wifi:{ssid:"Atelier"}}});
     const read = driver.send({kind:"navigate", target:path, mode:"push"}).find(effect => effect.kind === "read_content");
     if (!read) throw new Error("Missing scan picker");
     const bytes = shared ? await authored_screen_bytes(read) :
      await Bun.file(new URL("../../../../demos/3d-printer/wifi-networks.yaml", import.meta.url)).bytes();
     frame(driver.send({kind:"content_loaded", path, key:read.key, bytes}));
     if (secure && ssid === "Atelier") {
      for (const observation of [{}, {scanning:false, networks:[]}]) {
       const empty = frame(driver.send({kind:"host_root_changed", root:"network", value:observation}));
       expect(empty.nodes.find(node => node.id === "networks_empty.title")?.text).toBe("No networks listed");
      }
      for (const observation of [{scanning:true}, {scanning:false, scan_error:"Adapter unavailable"}]) {
       const busy_or_failed = frame(driver.send({kind:"host_root_changed", root:"network", value:observation}));
       expect(busy_or_failed.nodes.some(node => node.id === "networks_empty.title")).toBe(false);
      }
     }
     const networks = Array.from({length:16}, (_, index) => ({ssid:"Fixture " + index}));
     const unknown = frame(driver.send({kind:"host_root_changed", root:"network", value:{networks}}));
     for (const [index, item] of networks.entries()) {
      const row = unknown.nodes.find(node => node.id === "network_slot_" + index);
      expect(row?.text).toBe(item.ssid + "  Signal unknown · Security unknown");
      expect(row?.interaction.enabled).toBe(false);
     }
     if (width === 800) {
      const first = unknown.nodes.find(node => node.id === "network_slot_0");
      if (!first) throw new Error("Missing first scan result");
      const {x,y,width:w,height:h} = first.clip;
      expect(w * h).toBeGreaterThan(0);
      for (const kind of ["pointer_down", "pointer_up"] as const) {
       const effects = driver.send({kind:"input", event:{kind,id:1,x:x+w/2,y:y+h/2,
        source:"pointer",timestamp:driver.now+1,repeat:false}});
       expect(effects.some(effect => effect.kind === "setting_write" || effect.kind === "machine_request")).toBe(false);
      }
      expect(driver.runtime.get_snapshot().screen_path).toBe(path);
     }
     const observed = frame(driver.send({kind:"host_root_changed", root:"network", value:{networks:[
      {ssid,secure}, {ssid,secure:false,rssi:0}, {ssid,secure:true,rssi:-47}, {ssid,secure:null,rssi:null},
     ]}}));
     expect(observed.nodes.find(node => node.id === "network_slot_0")?.text)
      .toBe(ssid + "  Signal unknown · " + (secure ? "secured" : "open"));
     expect(observed.nodes.find(node => node.id === "network_slot_1")?.text).toBe(ssid + "  0 dBm · open");
     expect(observed.nodes.find(node => node.id === "network_slot_2")?.text).toBe(ssid + "  -47 dBm · secured");
     expect(observed.nodes.find(node => node.id === "network_slot_3")?.interaction.enabled).toBe(false);
     driver.send({kind:"input",event:{kind:"focus",node_id:"network_slot_0",source:"encoder",timestamp:driver.now+1,repeat:false}});
     const effects = driver.send({kind:"input",event:{kind:"activate",source:"encoder",timestamp:driver.now+1,repeat:false}});
     expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
     const writes = effects.flatMap(effect => effect.kind === "setting_write" ? [[effect.key, effect.value]] : []);
     expect(writes).toEqual(clears ? [["wifi.password",""],["wifi.ssid",ssid]] : [["wifi.ssid",ssid]]);
     expect(driver.runtime.get_snapshot().screen_id).toBe("origin");
     expect(frame(effects).focus_id).toBe(secure ? "wifi_password" : "wifi_connect");
    }
   } finally { driver.runtime.dispose(); }
  });
 }
}
