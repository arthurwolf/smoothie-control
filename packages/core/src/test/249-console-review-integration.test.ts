// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY, type MachineSnapshot } from "@smoothie-control/contracts";
import { config, Driver, frame, deliver_authored, request_controller_screen } from "./runtime_helpers";

const families = ["cnc", "printer", "laser", "lathe", "marlin", "plotter", "prusa",
 "smoothie-glcd", "universal", "universal-large", "universal-small"];
const snapshot: MachineSnapshot = {
 session_id: 1, connection_state: "connected", machine_state: "Idle", timestamp: 1000,
 capabilities: { console: true }, axes: {}, outputs: {}, temperatures: {}, alarms: [], job: { state: "idle" },
};

it.each(families)("%s previews exactly the committed console line and clears it on a controller change", async family => {
 const small = family === "universal-small";
 const viewport = { ...config().viewport, width: small ? 360 : 800, height: small ? 360 : 480,
  shape: small ? "round" as const : "rect" as const };
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport, controls: "two_button" });
 /** Timestamp each synthetic key independently. */
 function key() {
  return { source: "keyboard" as const, repeat: false, timestamp: driver.now + 1 };
 }
 try {
  driver.send({ kind: "machine_snapshot", snapshot });
  const opened = frame(await deliver_authored(driver, request_controller_screen(driver, family, "console.yaml")));
  const terminal = opened.nodes.find(n => n.id === "terminal");
  expect(terminal?.style.background?.toLowerCase()).toBe("#000000");
  expect(terminal?.style.foreground?.toLowerCase()).toBe("#ffffff");
  expect(opened.nodes.some(n => n.id === "review_line")).toBe(false);
  const line = "M117 " + "Test  ".repeat(20) + "OK";
  expect(line.length).toBe(127);
  driver.send({ kind: "input", event: { kind: "focus", node_id: "console_text", ...key() } });
  const typed = driver.send({ kind: "input", event: { kind: "text", text: line, edit_mode: "replace", ...key() } });
  const reviewed = driver.send({ kind: "input", event: { kind: "key", key: "Enter", modifiers: [], pressed: true, ...key() } });
  expect([...typed, ...reviewed].some(e => e.kind === "machine_request" || e.kind === "diagnostic")).toBe(false);
  const view = frame(reviewed);
  expect(view.nodes.find(n => n.id === "review_line")?.text).toBe(line);
  const send = view.nodes.find(n => n.id === (family === "universal-large" ? "n24" : "n8"));
  if (!send) throw new Error("Missing console send button");
  driver.send({ kind: "input", event: { kind: "focus", node_id: send.id, ...key() } });
  const sent = driver.send({ kind: "input", event: { kind: "activate", ...key() } });
  expect(sent.flatMap(e => e.kind === "machine_request" ? [e.intent] : [])).toEqual([{ kind: "console_command", text: line }]);
  const request = sent.find(e => e.kind === "machine_request");
  if (!request) throw new Error("Missing console request");
  expect(frame(sent).nodes.find(n => n.id === "console_log")?.text).toContain("Waiting for reply");
  const reply = "X:12.500 Y:0.000\nok";
  const answered = driver.send({ kind: "machine_completed", key: request.key, delivery_state: "acknowledged",
    result: { ok: true, value: { console_reply: reply } } });
  expect(frame(answered).nodes.find(n => n.id === "console_log")?.text).toBe(`> ${line}\n${reply}`);
  expect(frame(answered).nodes.find(n => n.id === send.id)?.interaction.enabled).toBe(false);
  expect(frame(answered).nodes.find(n => n.id === "console_text")?.value).toBe("");
  const changed = driver.send({ kind: "machine_snapshot", snapshot: { ...snapshot, session_id: 2, timestamp: 2000 } });
  expect(changed.some(e => e.kind === "machine_request")).toBe(false);
  expect(frame(changed).nodes.some(n => n.id === "review_line" || n.text === line || n.id === send.id)).toBe(false);
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["acknowledged", "not_sent", "outcome_unknown"] as const)(
 "keeps a second draft when the previous command is %s", async delivery_state => {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: config().viewport, controls: "two_button" });
  const key = () => ({ source: "keyboard" as const, repeat: false, timestamp: driver.now + 1 });
  /** Edit and review a line without activating Send. */
  function review(text: string): void {
   driver.send({ kind: "input", event: { kind: "focus", node_id: "console_text", ...key() } });
   driver.send({ kind: "input", event: { kind: "text", text, edit_mode: "replace", ...key() } });
   driver.send({ kind: "input", event: { kind: "key", key: "Enter", modifiers: [], pressed: true, ...key() } });
  }
  try {
   driver.send({ kind: "machine_snapshot", snapshot });
   await deliver_authored(driver, request_controller_screen(driver, "cnc", "console.yaml"));
   review("M114");
   driver.send({ kind: "input", event: { kind: "focus", node_id: "n8", ...key() } });
   const request = driver.send({ kind: "input", event: { kind: "activate", ...key() } })
    .find(effect => effect.kind === "machine_request");
   if (!request) throw new Error("Missing console request");
   review("M105");
   const effects = driver.send({ kind: "machine_completed", key: request.key, delivery_state,
    result: delivery_state === "acknowledged" ? { ok: true, value: { console_reply: "ok" } }
     : { ok: false, error: { code: "permission_denied", message: "Denied", retryable: false } } });
   const nodes = frame(effects).nodes;
   expect(nodes.find(n => n.id === "console_text")?.value).toBe("M105");
   expect(nodes.find(n => n.id === "review_line")?.text).toBe("M105");
   expect(nodes.find(n => n.id === "console_log")?.text).toBe("> M114\n" +
    ({ acknowledged: "ok", not_sent: "Not sent", outcome_unknown: "Outcome unknown" })[delivery_state]);
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  } finally {
   driver.runtime.dispose();
  }
 });

it.each(families)("%s retains the four newest exchanges with their original outcomes", async family => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, controls:"two_button",
  viewport:{...config().viewport,width:family==="universal-large"?1024:320,height:family==="universal-large"?600:240}});
 const key = () => ({source:"keyboard" as const, repeat:false, timestamp:driver.now+1});
 const history: string[] = [];
 try {
  driver.send({kind:"machine_snapshot",snapshot});
  await deliver_authored(driver,request_controller_screen(driver,family,"console.yaml"));
  for (const [index, command] of ["M115","M105","M119","M114","M105"].entries()) {
   if (index === 4 && family !== "universal-large") {
    const scrolled = frame(driver.send({kind:"input",event:{
     kind:"scroll",node_id:"terminal",source:"pointer",timestamp:driver.now+1,repeat:false,dx:0,dy:600,
    }}));
    expect(scrolled.nodes.find(n=>n.id==="console_previous_3")?.clip.height).toBeGreaterThan(0);
   }
   driver.send({kind:"input",event:{kind:"focus",node_id:"console_text",...key()}});
   driver.send({kind:"input",event:{kind:"text",text:command,edit_mode:"replace",...key()}});
   driver.send({kind:"input",event:{kind:"key",key:"Enter",pressed:true,modifiers:[],...key()}});
   driver.send({kind:"input",event:{kind:"focus",node_id:family==="universal-large"?"n24":"n8",...key()}});
   const sent=driver.send({kind:"input",event:{kind:"activate",...key()}});
   const requests=sent.filter(e=>e.kind==="machine_request");
   expect(requests.map(e=>e.intent)).toEqual([{kind:"console_command",text:command}]);
   const delivery_state=index===1?"not_sent":index===2?"outcome_unknown":"acknowledged";
   const reply="Response "+index;
   const answered=driver.send({kind:"machine_completed",key:requests[0]!.key,delivery_state,
    result:delivery_state==="acknowledged"?{ok:true,value:{console_reply:reply}}:
     {ok:false,error:{code:"timeout",message:"Synthetic failure",retryable:false}}});
   const nodes=frame(answered).nodes;
   const latest = nodes.find(n=>n.id==="console_log");
   expect(latest?.clip.height).toBeGreaterThan(0);
   expect(latest?.clip.y).toBe(latest?.bounds.y);
   history.unshift("> "+command+"\n"+({acknowledged:reply,not_sent:"Not sent",outcome_unknown:"Outcome unknown"})[delivery_state]);
   expect(nodes.filter(n=>n.id==="console_log"||n.id.startsWith("console_previous_")).map(n=>n.text)).toEqual(history.slice(0,4));
   expect(nodes.find(n=>n.id==="console_text")?.clip.height).toBeGreaterThan(0);
  }
 } finally { driver.runtime.dispose(); }
});
