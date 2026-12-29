// External
import { describe, expect, it } from "bun:test";
// Ours
import { Driver, frame, screen } from "./runtime_helpers.ts";

const activate = (driver:Driver) => driver.runtime.dispatch({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false},now_ms:driver.now+1});
const set_button = (actions:readonly object[]) => ({id:"b",kind:"button",text:"Go",events:{activate:actions}} as never);
const text_of = (effects:ReturnType<Driver["send"]>, id:string) => frame(effects).nodes.find(node => node.id === id)?.text;

describe("set_setting action and host-owned roots", () => {
  it("should write settings optimistically and emit one setting_write effect per executed action", () => {
    const driver = new Driver();
    driver.load(screen("s", [{id:"shown",kind:"value",bindings:{value:"settings.a.b"}} as never, set_button([{kind:"set_setting",key:"a.b",value:3},{kind:"set_setting",key:"a.c",value_expr:"settings.a.b + 1"}])], {initial_focus:"b"}));
    const result = activate(driver);
    expect(result.ok).toBe(true);
    if (!result.ok) return;
    expect(result.value.filter(effect => effect.kind === "setting_write")).toEqual([{kind:"setting_write",key:"a.b",value:3},{kind:"setting_write",key:"a.c",value:4}]);
    expect(result.value.some(effect => effect.kind === "machine_request")).toBe(false);
    expect(text_of(result.value, "shown")).toBe("3");
  });
  it("should replace a non-object intermediate with an object when writing a deeper key", () => {
    const driver = new Driver();
    driver.load(screen("s", [{id:"shown",kind:"value",bindings:{value:"settings.a.b"}} as never, set_button([{kind:"set_setting",key:"a.b",value:true}])], {initial_focus:"b"}));
    driver.send({kind:"host_root_changed",root:"settings",value:{a:5}});
    const result = activate(driver);
    expect(result.ok && text_of(result.value, "shown")).toBe("true");
  });
  it("should let the authoritative host reply revert an optimistic write and report setting_rejected", () => {
    const driver = new Driver();
    driver.load(screen("s", [{id:"shown",kind:"value",bindings:{value:"settings.x"}} as never, set_button([{kind:"set_setting",key:"x",value:99}])], {initial_focus:"b"}));
    driver.send({kind:"host_root_changed",root:"settings",value:{x:10}});
    activate(driver);
    const effects = driver.send({kind:"host_root_changed",root:"settings",value:{x:10},rejected:[{key:"x",message:"out of range"}]});
    expect(text_of(effects, "shown")).toBe("10");
    expect(effects.find(effect => effect.kind === "diagnostic")).toEqual({kind:"diagnostic",error:{code:"setting_rejected",message:"x: out of range",retryable:false}});
  });
  it("should restore the saved numeric value after refusing a submitted edit", () => {
    const driver = new Driver();
    driver.load(screen("settings", [{
      id:"brightness",kind:"number_input",min:5,max:100,step:5,
      bindings:{value:"settings.display.brightness ?? 80"},
      events:{change:[{kind:"set_setting",key:"display.brightness",value:{expr:"screen.draft_brightness"}}]},
    }], {initial_focus:"brightness"}));
    const host_value = (brightness:number) => ({display:{brightness}});
    const edit = (text:string) => driver.send({kind:"input",event:{
      kind:"text",source:"keyboard",text,edit_mode:"replace",timestamp:driver.now+1,repeat:false,
    }});
    const value = (effects:ReturnType<Driver["send"]>) =>
      frame(effects).nodes.find(node=>node.id==="brightness")?.value;

    driver.send({kind:"host_root_changed",root:"settings",value:host_value(80)});
    edit("75");
    const written=activate(driver);
    if (!written.ok) throw new Error(written.error.message);
    expect(written.value).toContainEqual({kind:"setting_write",key:"display.brightness",value:75});
    expect(value(written.value)).toBe(75);
    const denied=driver.send({kind:"host_root_changed",root:"settings",value:host_value(80),
      rejected:[{key:"display.brightness",message:"Fixture denied write"}]});
    expect(value(denied)).toBe(80);

    edit("70");
    const refresh=driver.send({kind:"host_root_changed",root:"settings",value:host_value(85)});
    expect(refresh.some(effect=>effect.kind==="setting_write")).toBe(false);
    const next=activate(driver);
    if (!next.ok) throw new Error(next.error.message);
    expect(next.value).toContainEqual({kind:"setting_write",key:"display.brightness",value:70});
    expect(value(driver.send({kind:"host_root_changed",root:"settings",value:host_value(70)}))).toBe(70);
    driver.runtime.dispose();
  });
  it("should flip a settings-bound toggle on every activation, not only the first", () => {
    const driver = new Driver();
    driver.load(screen("s", [{id:"t",kind:"toggle",text:"Wi-Fi",bindings:{value:"settings.wifi.enabled"},events:{change:[{kind:"set_setting",key:"wifi.enabled",value_expr:"screen.draft_t"}]}} as never], {initial_focus:"t"}));
    driver.send({kind:"host_root_changed",root:"settings",value:{wifi:{enabled:false}}});
    const writes:unknown[] = [];
    for (let tap = 0; tap < 4; tap++) {
      const result = activate(driver);
      expect(result.ok).toBe(true);
      if (result.ok) writes.push(...result.value.filter(effect => effect.kind === "setting_write").map(effect => (effect as {value:unknown}).value));
    }
    expect(writes).toEqual([true,false,true,false]);
  });
  it("should fail an unknown root or non-object value without changing state", () => {
    const driver = new Driver();
    driver.load(screen("s", [{id:"shown",kind:"value",bindings:{value:"network.state"}} as never]));
    driver.send({kind:"host_root_changed",root:"network",value:{state:"connected"}});
    for (const event of [{kind:"host_root_changed",root:"machine",value:{}},{kind:"host_root_changed",root:"settings",value:[1]},{kind:"host_root_changed",root:"network",value:"x"}]) {
      const result = driver.runtime.dispatch({...event,now_ms:driver.now + 1} as never);
      expect(result.ok).toBe(false);
      if (!result.ok) expect(result.error.code).toBe("invalid_content");
    }
    expect(text_of(driver.send({kind:"host_root_changed",root:"live",value:{}}), "shown")).toBe("connected");
  });
  it("should deny set_setting on a plugin-owned view", () => {
    const driver = new Driver();
    driver.load(screen("s", []));
    driver.send({kind:"plugin_scene",session_id:5,screen:screen("guest", [set_button([{kind:"set_setting",key:"a",value:1}])], {initial_focus:"b"}),scene_revision:1});
    const result = activate(driver);
    expect(result.ok).toBe(false);
    if (!result.ok) expect(result.error.code).toBe("permission_denied");
  });
  it("should deny set_setting through the plugin action lane", () => {
    const driver = new Driver();
    driver.load(screen("s", []));
    const result = driver.runtime.dispatch({kind:"plugin_action",key:{session_id:1,request_id:1},plugin_session_id:5,action:{kind:"set_setting",key:"a",value:1},now_ms:driver.now + 1} as never);
    expect(result.ok).toBe(false);
    if (!result.ok) expect(result.error.code).toBe("permission_denied");
  });
});

describe("text_input secret and charset", () => {
  it("should not expose an unlabeled secret value as its accessibility label", () => {
    const driver = new Driver();
    const nodes = frame(driver.load(screen("s", [
      {id:"secret",kind:"text_input",secret:true,value:"sensitive-value"} as never,
      {id:"plain",kind:"text_input",value:"visible-value"} as never,
    ]))).nodes;
    expect(nodes.find(node => node.id === "secret")?.a11y.label).toBe("secret");
    expect(nodes.find(node => node.id === "plain")?.a11y.label).toBe("visible-value");
  });
  it("should expose secret, charset and the entry-screen label on the rendered node", () => {
    const driver = new Driver();
    const effects = driver.load(screen("s", [{id:"pw",kind:"text_input",secret:true,charset:"password",a11y:{label:"Wi-Fi password"},placeholder:"Password"} as never,{id:"plain",kind:"text_input"} as never]));
    const nodes = frame(effects).nodes;
    const secret = nodes.find(node => node.id === "pw");
    const plain = nodes.find(node => node.id === "plain");
    expect(secret?.secret).toBe(true);
    expect(secret?.charset).toBe("password");
    expect(secret?.a11y.label).toBe("Wi-Fi password");
    expect(plain?.secret).toBeUndefined();
    expect(plain?.charset).toBeUndefined();
  });
});
