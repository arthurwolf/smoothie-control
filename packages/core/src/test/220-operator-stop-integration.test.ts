// External
import { expect, it } from "bun:test";
// Ours
import { operator_displays } from "./operator_displays";
import { COMPONENT_REGISTRY, type MachineSnapshot, type RenderFrame } from "@smoothie-control/contracts";
import { deliver_authored, Driver, frame, supported_size } from "./runtime_helpers";

const families = [
 "cnc", "laser", "lathe", "marlin", "plotter", "printer", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small",
];
const cases = families.flatMap(family => operator_displays
 .filter(({display}) => supported_size(family, display.width, display.height))
 .map(({id,display}) => [family,id,display] as const));

/** Short displays omit icons. Follow the authored IDs preserved by the navigation rail. */
function stop_button(render: RenderFrame, id: string): RenderFrame["nodes"][number] {
 const buttons = render.nodes.filter(node => node.id === id && node.kind === "button" && node.interaction.enabled);
 expect(buttons).toHaveLength(1);
 return buttons[0]!;
}

/** Family-local variants retain their own button IDs, including the 144p text-only row. */
function stop_ids(family: string, viewport: {width:number; height:number}): {review:string; send:string} {
 const short = viewport.height <= 159;
 if (family === "universal-large") return {review:viewport.width < 700 ? "n83" : "n99", send:"n12"};
 const review = family.startsWith("universal") ? (short ? "n82" : "n83") : (short ? "n78" : "n79");
 return {review, send:family === "universal-small" ? (short ? "n11" : "n12") : "operator_stop"};
}

for (const [family, width, height, shape] of [
 ["printer", 800, 480, "rect"], ["universal-large", 1024, 600, "rect"],
 ["universal-small", 360, 360, "round"], ["universal-small", 256, 144, "rect"],
] as const) {
 it(`${family} keeps a lost Stop reply visible through a refused retry at ${width} × ${height}`, async () => {
  const viewport = {...operator_displays[0]!.display, width, height, shape};
  const driver = new Driver({registry: COMPONENT_REGISTRY, controls: "two_button", viewport,
   capabilities: {target_pi: true}});
  try {
   const snapshot: MachineSnapshot = {
    session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
    capabilities: {stop: true}, axes: {}, outputs: {}, temperatures: {}, job: {state: "running"}, alarms: [],
   };
   driver.send({kind: "machine_snapshot", snapshot});
   const read = driver.send({kind: "start", interface_id: family, entry_screen: "stop.yaml"})
    .find(e => e.kind === "read_content");
   if (!read) throw new Error("Missing Stop review");
   const loaded = await deliver_authored(driver, read);
   const warning = "previous_stop.message";
   expect(frame(loaded).nodes.some(node => node.id === warning)).toBe(false);
   const lost = driver.send({kind: "host_root_changed", root: "live",
    value: {stop_request_result: {delivery: "outcome_unknown", ok: false}}});
   expect(lost.some(e => e.kind === "machine_request")).toBe(false);
   const prior = frame(lost);
   expect(prior.nodes.find(n => n.id === warning)?.text).toBe("Earlier Stop unconfirmed · check machine");
   const send = stop_button(prior, stop_ids(family, viewport).send);
   driver.send({kind: "input", event: {kind: "focus", node_id: send.id,
    timestamp: driver.now + 1, source: "button", repeat: false}});
   const sent = driver.send({kind: "input", event: {kind: "activate",
    timestamp: driver.now + 1, source: "button", repeat: false}});
   const requests = sent.filter(e => e.kind === "machine_request");
   expect(requests.map(e => e.intent.kind)).toEqual(["stop"]);
   const denied = frame(driver.send({kind: "machine_completed", key: requests[0]!.key,
    delivery_state: "not_sent", result: {ok: false, error: {
     code: "permission_denied", message: "Synthetic refusal", retryable: false,
    }}}));
   expect(denied.nodes.some(n => n.text === "Stop request not sent")).toBe(true);
   expect(denied.nodes.some(n => n.id === warning)).toBe(true);
   const idle = frame(driver.send({kind: "machine_snapshot", snapshot: {
    ...snapshot, machine_state: "Idle", timestamp: 1001, job: {state: "idle"},
   }}));
   expect(idle.nodes.some(n => n.id === warning)).toBe(true);
  } finally { driver.runtime.dispose(); }
 });
}

it.each(cases)("%s on %s reports the latest Software Stop delivery", async (family, _id, viewport) => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button", viewport });
 const snapshot: MachineSnapshot = {
  session_id: 1, connection_state: "connected", machine_state: "Run", timestamp: 1000,
  capabilities: { stop: true }, axes: {}, outputs: {}, temperatures: {},
  job: { state: "running" }, alarms: [],
 };
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const content = driver.send({ kind: "start", interface_id: family, entry_screen: "stop.yaml" })
   .find(effect => effect.kind === "read_content");
  if (!content) throw new Error("Missing Software Stop source request");
  const initial = frame(await deliver_authored(driver, content));
  const stop = stop_button(initial, stop_ids(family, viewport).send);
  expect(stop.a11y.label).toBe("Send stop now");
  expect(stop.text).toBe("Send stop");
  driver.send({ kind: "input", event: { kind: "focus", node_id: stop.id, timestamp: driver.now + 1, source: "button", repeat: false } });
  /** Simulate one explicit operator attempt and capture its service request. */
  const submit = () => {
   const effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   const requests = effects.filter(effect => effect.kind === "machine_request");
   expect(requests.map(request => request.intent.kind)).toEqual(["stop"]);
   return requests[0]!.key;
  };
  const older = submit();
  const newest = submit();
  const denied = frame(driver.send({
   kind: "machine_completed", key: newest, delivery_state: "not_sent",
   result: { ok: false, error: { code: "permission_denied", message: "Synthetic refusal", retryable: false } },
  }));
  const refusal = denied.nodes.find(node => node.text === "Stop request not sent");
  expect(refusal?.bounds.height).toBeGreaterThan(0);
  expect(refusal?.clip.height).toBe(refusal?.bounds.height);
  const late = frame(driver.send({ kind: "machine_completed", key: older, delivery_state: "acknowledged", result: { ok: true, value: null } }));
  expect(late.nodes.some(node => node.text === "Stop request not sent")).toBe(true);

  const unknown = frame(driver.send({
   kind: "machine_completed", key: submit(), delivery_state: "outcome_unknown",
   result: { ok: false, error: { code: "timeout", message: "Synthetic reply loss", retryable: false } },
  }));
  expect(unknown.nodes.some(node => node.text === "Stop not confirmed · check machine")).toBe(true);
  const acknowledged = frame(driver.send({
   kind: "machine_completed", key: submit(), delivery_state: "acknowledged", result: { ok: true, value: null },
  }));
  expect(acknowledged.nodes.some(node => node.text === "Stop accepted · check motion and outputs")).toBe(true);
  expect(acknowledged.nodes.some(node => node.text === "Reported machine state: Run")).toBe(true);
  const previous = submit();
  const changed = driver.send({kind:"machine_snapshot",snapshot:{...snapshot,session_id:2,timestamp:1001}});
  expect(changed.some(effect => effect.kind === "machine_request")).toBe(false);
  const stale = driver.send({kind:"machine_completed",key:previous,delivery_state:"acknowledged",result:{ok:true,value:null}});
  expect(stale.some(effect => effect.kind === "machine_request")).toBe(false);
  const current = frame(stale.some(effect => effect.kind === "render") ? stale : changed);
  expect(current.nodes.some(node => node.text === "Stop not confirmed · check machine")).toBe(true);
  expect(current.nodes.some(node => node.text === "Stop accepted · check motion and outputs")).toBe(false);
  expect(stop_button(current, stop_ids(family, viewport).send).interaction.enabled).toBe(true);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(cases)("%s on %s separates Stop review from touch confirmation", async (family, _id, viewport) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport});
 try {
  driver.send({kind:"machine_snapshot", snapshot:{
   session_id:1, connection_state:"connected", machine_state:"Run", timestamp:1000, capabilities:{stop:true},
   axes:{}, outputs:{}, temperatures:{}, job:{state:"running", path:"/sd/fixture.nc"}, alarms:[],
  }});
  const read = driver.send({kind:"start", interface_id:family, entry_screen:"job.yaml"}).find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing job request");
  const initial = frame(await deliver_authored(driver, read));
  const review = stop_button(initial, stop_ids(family, viewport).review);
  expect(review.text).toBe("Stop…");
  expect(review.a11y.label).toBe("Stop…");
  const {x,y,width,height} = review.clip;
  expect(width * height).toBeGreaterThan(0);
  const effects = (["pointer_down","pointer_up"] as const).flatMap(kind => driver.send({
   kind:"input", event:{kind,id:1,x:x+width/2,y:y+height/2,source:"touch",timestamp:driver.now+1,repeat:false},
  }));
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  const target = effects.find(effect => effect.kind === "read_content");
  if (!target) throw new Error("Stop tap did not open review");
  expect(target.path).toMatch(/^(shared\/machine-v1\/common\/)?stop\.yaml$/);
  const opened = await deliver_authored(driver, target);
  expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
  const send = stop_button(frame(opened), stop_ids(family, viewport).send);
  expect(send.text).toBe("Send stop");
  expect(send.clip.width * send.clip.height).toBeGreaterThan(0);
  const confirmed = (["pointer_down","pointer_up"] as const).flatMap(kind => driver.send({
   kind:"input", event:{kind,id:2,x:send.clip.x+send.clip.width/2,y:send.clip.y+send.clip.height/2,
    source:"touch",timestamp:driver.now+1,repeat:false},
  }));
  expect(confirmed.filter(effect => effect.kind === "machine_request").map(effect => effect.intent.kind)).toEqual(["stop"]);
 } finally {
  driver.runtime.dispose();
 }
});
