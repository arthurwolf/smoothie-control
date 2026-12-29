// External
import { expect, it } from "bun:test";
// Ours
import { COMPONENT_REGISTRY } from "@smoothie-control/contracts";
import { config, Driver, frame, screen } from "./runtime_helpers";
import { DISPLAY_PRESETS } from "../../../browser-platform/src/display_presets";

for (const {id, width, height, shape} of DISPLAY_PRESETS) {
 it.each([true, false])("shows both completion choices before scrolling and opens the selected route (repeat=%s) on " + id, async repeat => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {
   ...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape",
  }});
  try {
   driver.load(screen("origin", [], {session_defaults: {filename: "Calibration cube", progress: 100}}));
   const path = "complete.yaml";
   const read = driver.send({kind:"navigate", target:path, mode:"push"}).find(effect => effect.kind === "read_content");
   if (!read) throw Error("Missing completion page");
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/complete.yaml", import.meta.url)).bytes();
   const loaded = driver.send({kind:"content_loaded", key:read.key, path, bytes});
   const view = frame(loaded);
   const choices = [["compact-16", "standard-17", "wide-28"], ["compact-17", "standard-18", "wide-29"]].map(ids => {
    const matches = view.nodes.filter(node => ids.includes(node.id) && node.kind === "button" && node.interaction.enabled);
    expect(matches).toHaveLength(1);
    const node = matches[0]!;
    expect(node.bounds.width).toBeGreaterThan(0);
    expect(node.bounds.height).toBeGreaterThan(0);
    expect(node.clip).toEqual(node.bounds);
    return node.id;
   });
   const node_id = choices[repeat ? 0 : 1]!;
   const focused = driver.send({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now+1, repeat:false}});
   expect(frame(focused).nodes.find(node => node.id === node_id)?.interaction.focused).toBe(true);
   const activated = driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}});
   expect(activated.filter(effect => effect.kind === "read_content").map(effect => effect.path))
    .toEqual([repeat ? "print-confirm.yaml" : "files.yaml"]);
   expect([...loaded,...focused,...activated].filter(effect =>
    ["machine_request","plugin_request","setting_write"].includes(effect.kind))).toEqual([]);
  } finally { driver.runtime.dispose(); }
 });

 it.each(["running", "paused"] as const)("reviews, returns and confirms a %s simulated job on " + id, async demo_print => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {
   ...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape",
  }});
  try {
   driver.load(screen("origin", [], {session_defaults: {demo_print, filename: "Benchy", chosen_filename: "Bracket", progress: 50}}));
   const route = demo_print === "running" ? "printing.yaml" : "paused.yaml";
   let effects = driver.send({kind:"navigate", target:route, mode:"push"});
   /** Follow the demo's actual navigation and reject any controller traffic. */
   async function open_demo(path: string): Promise<ReturnType<typeof frame>> {
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const read = effects.find(effect => effect.kind === "read_content");
    if (!read) throw Error("Missing demo navigation to " + path);
    expect(read.path).toBe(path);
    const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
    effects = driver.send({kind:"content_loaded", key:read.key, path, bytes});
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    return frame(effects);
   }
   /** Select a single authored action across compact, standard and wide variants. */
   function choose(view: ReturnType<typeof frame>, ids: string[]): void {
    const matches = view.nodes.filter(node => ids.includes(node.id) && node.interaction.enabled);
    expect(matches).toHaveLength(1);
    const node_id = matches[0]!.id;
    const focused = driver.send({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now+1, repeat:false}});
    expect(focused.some(effect => effect.kind === "machine_request")).toBe(false);
    const shown = frame(focused).nodes.find(node => node.id === node_id);
    expect(shown?.clip.height).toBeGreaterThan(0);
    expect(shown?.clip).toEqual(shown?.bounds);
    effects = driver.send({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}});
   }
   for (const confirm of [false, true]) {
    const job = await open_demo(route);
    expect(job.nodes.some(node => node.id === "operator-Stop")).toBe(false);
    choose(job, ["compact-18", "standard-19", "wide-30"]);
    const review = await open_demo("stop-confirm.yaml");
    expect(review.nodes.some(node => node.id === "operator-Stop")).toBe(false);
    expect(review.nodes.some(node => node.text?.includes("Benchy"))).toBe(true);
    choose(review, confirm ? ["compact-16", "standard-17", "wide-28"] : ["compact-17", "standard-18", "wide-29"]);
   }
   const home = await open_demo("home.yaml");
   expect(home.nodes.some(node => node.id.endsWith("_running") || node.id.endsWith("_paused"))).toBe(false);
  } finally { driver.runtime.dispose(); }
 });
}

it("keeps completed-job values honest when the filename or progress is missing on every preset", async () => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/complete.yaml", import.meta.url)).bytes();
 const fixtures = [
  {session:{filename:"Calibration cube",progress:100},expected:["Calibration cube","100 %"],absent:["File name unavailable","Progress unavailable"]},
  {session:{progress:null},expected:["File name unavailable","Progress unavailable"],absent:["Calibration cube","100 %"]},
  {session:{filename:"Wide mounting bracket",progress:101},expected:["Wide mounting bracket","Progress unavailable"],absent:["Calibration cube","100 %"]},
 ];
 for (const preset of DISPLAY_PRESETS) {
  for (const fixture of fixtures) {
   const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:preset.width,height:preset.height,shape:preset.shape}});
   try {
    driver.load(screen("origin",[],{session_defaults:fixture.session}));
    const read=driver.send({kind:"navigate",target:"complete.yaml",mode:"push"}).find(effect=>effect.kind==="read_content");
    if (!read) throw new Error("Missing completed-job screen request");
    const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes});
    expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
    const visible=frame(effects).nodes.filter(node=>node.clip.height>0).map(node=>node.text??"").join(" ");
    for (const value of fixture.expected) expect(visible).toContain(value);
    for (const value of fixture.absent) expect(visible).not.toContain(value);
   } finally { driver.runtime.dispose(); }
  }
 }
});

it.each([[800,420],[800,480],[1024,600],[1100,420],[1280,480],[1800,420],[1800,659],[1800,660],[1920,720]])(
 "keeps the paused filename and both dashboard rows in view at %i × %i", async (width,height) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height}});
 try {
  driver.load(screen("origin", [], {session_defaults:{filename:"Calibration cube",demo_print:"paused",progress:50}}));
  const read = driver.send({kind:"navigate",target:"home.yaml",mode:"push"}).find(effect=>effect.kind==="read_content");
  if (!read) throw Error("Missing dashboard");
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/home.yaml",import.meta.url)).bytes();
  const view = frame(driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes}));
  const status = "binding-a77d1fba4166c67c";
  const roomy = config().viewport.shape !== "round" && width >= 1100 && height >= 420;
  expect(view.nodes.find(n=>n.id===status)?.text).toBe(roomy ? "Calibration cube paused" : "Calibration cube paused · 50 %");
  const progress = view.nodes.find(n=>n.id==="home_print_progress");
  expect(Boolean(progress)).toBe(roomy);
  if (progress) {
   expect(progress.draw?.length).toBeGreaterThan(0);
   expect(progress.clip).toEqual(progress.bounds);
  }
  expect(view.nodes.find(n=>n.id===status)?.clip).toEqual(view.nodes.find(n=>n.id===status)?.bounds);
  const controls = width >= 1100 ? ["wide-38_paused","wide-39","wide-40","wide-41"]
    : ["standard-27_paused","standard-28","standard-29","standard-30"];
  for (const id of [status,...controls]) {
   const node = view.nodes.find(n=>n.id===id);
   expect(node?.clip.height).toBeGreaterThan(0);
   expect(node?.clip).toEqual(node?.bounds);
  }
 } finally { driver.runtime.dispose(); }
});

it.each([480, 800])("rejects stale Finish and Pause controls at width %i", async width => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/printing.yaml", import.meta.url)).bytes();
 for (const demo_print of ["running", "paused", "idle"]) {
  for (const progress of [0, 50]) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width, height: 480 } });
   try {
    driver.load(screen("origin", [], { session_defaults: { demo_print, progress, filename: "Bracket" } }));
    const read = driver.send({ kind: "navigate", target: "printing.yaml", mode: "push" }).find(effect => effect.kind === "read_content");
    if (!read) throw new Error("Missing demo print route");
    const opened = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
    const nodes = frame(opened).nodes;
    if (width === 800) {
     const ring = nodes.find(node => node.kind === "canvas" && node.id === "binding-81093af475f8fb50");
     const active = demo_print === "running" || demo_print === "paused";
     expect(Boolean(ring?.draw?.some(item => item.kind === "text" && item.text === progress + "%"))).toBe(active);
    }
    const compact = width < 800;
    const finish_id = compact ? "compact-15" : "standard-16";
    const advance_id = compact ? "compact-14" : "standard-15";
    for (const [id,label] of [
     [finish_id,"Finish demo print"],
     [compact ? "compact-16" : "standard-17","Pause"],
     [advance_id,"Advance to 50%"],
    ] as const) {
     const control = nodes.find(node => node.id === id);
     expect(control?.text).toBe(label);
     expect(control?.interaction.enabled).toBe(demo_print === "running" && (id !== advance_id || progress < 50));
    }
    expect(opened.some(effect => effect.kind === "machine_request")).toBe(false);
    const finish = nodes.find(node => node.id === finish_id);
    if (!finish) throw new Error("Missing Finish control");
    const x = finish.bounds.x + finish.bounds.width / 2;
    const y = finish.bounds.y + finish.bounds.height / 2;
    expect(x).toBeGreaterThan(finish.clip.x);
    expect(y).toBeGreaterThan(finish.clip.y);
    expect(x).toBeLessThan(finish.clip.x + finish.clip.width);
    expect(y).toBeLessThan(finish.clip.y + finish.clip.height);
    const tapped = (["pointer_down", "pointer_up"] as const).flatMap(kind => driver.send({
     kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
    }));
    expect(tapped.some(effect => effect.kind === "machine_request")).toBe(false);
    const routes = tapped.flatMap(effect => effect.kind === "read_content" ? [effect.path] : []);
    expect(routes).toEqual(demo_print === "running" ? ["complete.yaml"] : []);
    if (demo_print === "paused") {
     const home = driver.send({ kind: "navigate", target: "home.yaml", mode: "replace" }).find(effect => effect.kind === "read_content");
     if (!home) throw new Error("Missing Home read after stale Finish");
     const dashboard = await Bun.file(new URL("../../../../demos/3d-printer/home.yaml", import.meta.url)).bytes();
     const restored = frame(driver.send({ kind: "content_loaded", key: home.key, path: home.path, bytes: dashboard }));
     const roomy = config().viewport.shape !== "round" && width >= 1100;
     expect(restored.nodes.some(node => node.text === (roomy ? "Bracket paused" : `Bracket paused · ${progress} %`))).toBe(true);
     expect(restored.nodes.some(node => node.id === "home_print_progress")).toBe(roomy);
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 }
});

it("keeps demo print identity and progress honest across idle, active and invalid states", async () => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/printing.yaml", import.meta.url)).bytes();
 const viewports = [
  { width: 256, height: 144, shape: "rect" },
  { width: 299, height: 299, shape: "round" },
  { width: 360, height: 360, shape: "round" },
  { width: 800, height: 480, shape: "rect" },
 ];
 for (const viewport of viewports) {
  async function render(demo_print: string, progress: number | null, filename?: string) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, ...viewport } });
   driver.load(screen("origin", [], { session_defaults: { demo_print, progress, filename } }));
   const read = driver.send({ kind: "navigate", target: "printing.yaml", mode: "push" }).find(effect => effect.kind === "read_content");
   if (!read) throw new Error("Missing demo print route");
   const effects = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const nodes = frame(effects).nodes;
   driver.runtime.dispose();
   return nodes;
  }
  const idle = await render("idle", null, "Calibration cube");
  expect(idle.some(node => node.text === "No active demo print")).toBe(true);
  expect(idle.some(node => node.text?.includes("Calibration cube"))).toBe(false);
  const running = await render("running", 0, "Bracket");
  expect(running.some(node => node.text?.includes("Running · Bracket"))).toBe(true);
  expect(running.some(node => /0\s*%\s*complete/.test(node.text ?? "")) || running.some(node =>
   node.kind === "canvas" && node.draw?.some(item => item.kind === "text" && item.text === "0%"))).toBe(true);
  const paused = await render("paused", 50, "Bracket");
  expect(paused.some(node => node.text?.includes("Paused · Bracket"))).toBe(true);
  for (const progress of [null, -1, 101]) {
   const invalid = await render("running", progress);
   expect(invalid.filter(node => node.text?.includes("Progress unavailable"))).toHaveLength(1);
   expect(invalid.some(node => node.text?.includes("Calibration cube"))).toBe(false);
  }
  const unknown = await render("starting", 20, "Bracket");
  expect(unknown.some(node => node.text === "Print state unavailable")).toBe(true);
  expect(unknown.some(node => node.text?.includes("Bracket"))).toBe(false);
 }
});

it("shows selected demo job facts without inventing target values or material", async () => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/print-confirm.yaml", import.meta.url)).bytes();
 const fixtures = [
  { demo_print: "idle", chosen_filename: "Bracket", chosen_duration: "42 min", nozzle: 0, bed: 60 },
  { demo_print: "idle", chosen_filename: "Bracket", chosen_duration: null, nozzle: null, bed: 0 },
  { demo_print: "running", filename: "Benchy", chosen_filename: "Bracket", chosen_duration: "42 min", nozzle: 210, bed: 60 },
  { demo_print: "paused", filename: "Benchy", chosen_filename: "Bracket", chosen_duration: "42 min", nozzle: 210, bed: 60 },
 ];
 for (const { id, width, height, shape } of DISPLAY_PRESETS) {
  for (const fixture of fixtures) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width, height, shape } });
   try {
    driver.load(screen("origin", [], { session_defaults: fixture }));
    const read = driver.send({ kind: "navigate", target: "print-confirm.yaml", mode: "push" }).find(effect => effect.kind === "read_content");
    if (!read) throw new Error("Missing print review route");
    const effects = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const visible = frame(effects).nodes.filter(node => node.clip.height > 0).map(node => node.text ?? "").join(" ");
    expect(visible).not.toContain("PLA");
    if (fixture.demo_print === "idle") {
     expect(visible).toContain(fixture.chosen_filename ?? "File name unavailable");
     if (fixture.chosen_duration) expect(visible).toContain(fixture.chosen_duration);
     else expect(visible).toContain("Estimate unavailable");
     if (fixture.nozzle === 0) expect(visible).toContain("0 °C");
     if (fixture.nozzle === null) expect(visible).toContain("No target");
     if (fixture.bed === 60) expect(visible).toContain("60 °C");
    } else {
     expect(visible).toContain(`Benchy · ${fixture.demo_print === "paused" ? "Paused" : "Running"}`);
     expect(visible).not.toContain("Nozzle target");
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 }
});

it("keeps filament targets and state distinct on every display preset", async () => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/filament.yaml", import.meta.url)).bytes();
 const fixtures = [
  { session: { demo_print: "idle", nozzle: 0, filament: "Loaded" }, expected: ["0 °C", "Loaded"] },
  { session: { demo_print: "idle", nozzle: null }, expected: ["No target", "Unknown", "Check filament state before unloading"] },
  { session: { demo_print: "paused", filename: "Benchy", progress: null, nozzle: 210, filament: "Unloaded" }, expected: ["Paused", "Benchy", "Progress unavailable", "210 °C"] },
 ];
 for (const { id, width, height, shape } of DISPLAY_PRESETS) {
  for (const fixture of fixtures) {
   const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width, height, shape } });
   try {
    driver.load(screen("origin", [], { session_defaults: fixture.session }));
    const read = driver.send({ kind: "navigate", target: "filament.yaml", mode: "push" }).find(effect => effect.kind === "read_content");
    if (!read) throw new Error("Missing filament route");
    const effects = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const nodes = frame(effects).nodes;
    const visible = nodes.filter(node => node.clip.height > 0).map(node => node.text ?? "").join(" ");
    for (const text of fixture.expected) expect(visible).toContain(text);
    if ((fixture.session.filament ?? "Unknown") === "Unknown") {
     expect(nodes.find(node => node.a11y.label === "Unload filament")?.interaction.enabled).toBe(true);
    }
    if (fixture.session.filament === "Unloaded") {
     expect(nodes.find(node => node.a11y.label === "Unload filament")?.interaction.enabled).toBe(false);
    }
   } finally {
    driver.runtime.dispose();
   }
  }
 }
});

it("keeps the active file paused through Stop review, Back and Home re-entry", async () => {
 for (const progress of [0, 50]) {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 480, height: 480 } });
  try {
   driver.load(screen("origin", [], { session_defaults: { demo_print: "running", progress, filename: "Bracket" } }));
   let effects = driver.send({ kind: "navigate", target: "printing.yaml", mode: "push" });
   for (const [path, id, label] of [
    ["printing.yaml", "compact-16", "Pause"], ["paused.yaml", "compact-18", "Stop…"], ["stop-confirm.yaml", "compact-17", "Stay paused"],
    ["paused.yaml", "compact-20", "Back"], ["home.yaml", "compact-20_paused", "Paused"], ["paused.yaml", "compact-16", "Resume"],
   ] as const) {
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
    const read = effects.find(effect => effect.kind === "read_content");
    if (!read) throw new Error("Missing demo navigation to " + path);
    expect(read.path).toBe(path);
    const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
    const nodes = frame(driver.send({ kind: "content_loaded", key: read.key, path, bytes })).nodes;
    if (path === "home.yaml") expect(nodes.some(node => node.text === `Bracket paused · ${progress} %`)).toBe(true);
    const control = nodes.find(node => node.id === id && node.interaction.enabled);
    if (!control) throw new Error("Missing " + label + " on " + path + " among " + nodes.map(node => node.text).filter(Boolean).join(", "));
    expect(control.text).toBe(label);
    if (path === "stop-confirm.yaml") expect(control.a11y.label).toBe(label);
    driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, timestamp: driver.now + 1, source: "button", repeat: false } });
    effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   }
   expect(effects.find(effect => effect.kind === "read_content")?.path).toBe("printing.yaml");
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  } finally {
   driver.runtime.dispose();
  }
 }
});

it.each(["home.yaml", "print-confirm.yaml", "filament.yaml", "homing.yaml"])("shows the current demo context on %s", async path => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width:480, height:480}});
 try {
  driver.load(screen("origin", [], {session_defaults:{nozzle:235, bed:80, chosen_filename:"Calibration cube", x:0, y:0, z:0}}));
  const read = driver.send({kind:"navigate",target:path,mode:"push"}).find(effect=>effect.kind==="read_content");
  if (!read) throw new Error("Missing demo request");
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/"+path,import.meta.url)).bytes();
  const shown = frame(driver.send({kind:"content_loaded",path,key:read.key,bytes}));
  const visible = shown.nodes.filter(node=>node.clip.height>0).map(node=>node.text).join(" ");
  if (path==="home.yaml") {
   expect(visible).toContain("No job");
   expect(visible).toContain("235");
   expect(visible).toContain("80");
  } else if (path==="print-confirm.yaml") {
   expect(visible).toContain("Calibration cube");
  expect(visible).toContain("Nozzle 235 °C");
  expect(visible).toContain("Bed 80 °C");
   expect(visible).toContain("Preheat presets");
  } else if (path==="filament.yaml") {
   expect(visible).toContain("235");
   expect(visible.indexOf("235")).toBeLessThan(visible.indexOf("Load filament"));
  } else {
   expect(visible).toContain("No simulated reference yet");
   const action = shown.nodes.find(node=>node.id==="compact-16");
   if (!action) throw new Error("Missing reference action");
   expect(action.a11y.label).toBe("Simulate reference X");
   driver.send({kind:"input",event:{kind:"focus",node_id:action.id,source:"button",timestamp:driver.now+1,repeat:false}});
   const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
   expect(frame(effects).nodes.some(node=>node.text==="Last simulated reference · X")).toBe(true);
  }
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["Unknown", "Unloaded", "Loaded"])("preserves the paused file through filament setup with %s filament", async filament => {
 const driver = new Driver({ registry: COMPONENT_REGISTRY, viewport: { ...config().viewport, width: 480, height: 480 } });
 try {
  driver.load(screen("origin", [], { session_defaults: {
   demo_print: "paused", filename: "Bracket", progress: 50, status: "Paused", nozzle: 210, filament,
  } }));
  let effects = driver.send({ kind: "navigate", target: "paused.yaml", mode: "push" });
  /** Resolve forward reads and cached history returns through the same engine. */
  async function arrive(path: string): Promise<ReturnType<typeof frame>["nodes"]> {
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   const read = effects.find(effect => effect.kind === "read_content");
   if (read) {
    expect(read.path).toBe(path);
    const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
    effects = driver.send({ kind: "content_loaded", key: read.key, path, bytes });
    expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   }
   return frame(effects).nodes;
  }
  /** Activate a specific enabled control, including its focus transition. */
  function press(nodes: ReturnType<typeof frame>["nodes"], id: string): void {
   const control = nodes.find(node => node.id === id && node.interaction.enabled);
   if (!control) throw new Error("Missing enabled demo control " + id);
   const focused = driver.send({ kind: "input", event: { kind: "focus", node_id: control.id, timestamp: driver.now + 1, source: "button", repeat: false } });
   expect(focused.some(effect => effect.kind === "machine_request")).toBe(false);
   effects = driver.send({ kind: "input", event: { kind: "activate", timestamp: driver.now + 1, source: "button", repeat: false } });
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  }
  press(await arrive("paused.yaml"), "compact-17");
  let menu = await arrive("filament.yaml");
  expect(menu.some(node => node.text?.includes("Bracket"))).toBe(true);
  expect(menu.some(node => node.text?.includes("50 %"))).toBe(true);
  expect(menu.some(node => node.text?.includes("Paused"))).toBe(true);
  expect(menu.some(node => node.text === "Previous screen")).toBe(false);
  expect(menu.find(node => node.id === "compact-15")?.interaction.enabled).toBe(filament !== "Unloaded");
  if (filament !== "Unloaded") {
   press(menu, "compact-15");
   let guide = await arrive("filament-guide.yaml");
   expect(guide.find(node => node.id === "filament_unload_confirmation")?.interaction.enabled).toBe(filament === "Loaded");
   if (filament === "Loaded") {
    press(guide, "filament_unload_confirmation");
    guide = frame(effects).nodes;
    const done = guide.find(node => node.id === "filament_unload_confirmation");
    expect(done?.text).toBe("Demo filament unloaded");
    expect(done?.interaction.enabled).toBe(false);
   }
   press(guide, "compact-16");
   menu = await arrive("filament.yaml");
   expect(menu.find(node => node.id === "compact-15")?.interaction.enabled).toBe(filament === "Unknown");
  }
  expect(menu.some(node => node.text?.includes("Bracket"))).toBe(true);
  expect(menu.some(node => node.text?.includes("50 %"))).toBe(true);
  expect(menu.some(node => node.text?.includes("Paused"))).toBe(true);
  press(menu, "compact-19");
  press(await arrive("paused.yaml"), "compact-16");
  expect(effects.find(effect => effect.kind === "read_content")?.path).toBe("printing.yaml");
 } finally {
  driver.runtime.dispose();
 }
});

it.each(["round", "rect"] as const)("keeps example heights and the four-corner guard on a %s panel", async shape => {
 const bytes = await Bun.file(new URL("../../../../demos/3d-printer/mesh.yaml", import.meta.url)).bytes();
 for (const complete of [false, true]) {
  const driver = new Driver({ registry: COMPONENT_REGISTRY, controls: "two_button",
   viewport: { ...config().viewport, width: 360, height: 360, shape } });
  try {
   driver.load(screen("origin", [], { session_defaults: {
    checked_rear_left: true, checked_rear_right: true, checked_front_left: true, checked_front_right: complete,
   } }));
   const read = driver.send({ kind: "navigate", target: "mesh.yaml", mode: "push" }).find(effect => effect.kind === "read_content");
   if (!read) throw new Error("Missing mesh route");
   const loaded = driver.send({ kind: "content_loaded", key: read.key, path: read.path, bytes });
   expect(loaded.some(effect => effect.kind === "machine_request")).toBe(false);
   const nodes = frame(loaded).nodes;
   const cells = nodes.filter(node => node.id.startsWith("demo_bed_mesh.") && node.text).map(node => node.text);
   expect(cells).toEqual(["mm","Left","Mid","Right","Rear","+0.02","+0.01","+0.03","Mid","0.00","−0.01","+0.01","Front","−0.02","0.00","+0.02"]);
   expect(nodes.find(node => node.id === "mesh_corner_count.text")?.text).toBe(complete ? "4/4 corners" : "3/4 corners");
   const accept = nodes.find(node => node.id === "leveling_confirmation");
   if (!accept) throw new Error("Missing mesh confirmation");
   expect(accept.interaction.enabled).toBe(complete);
   const x = accept.bounds.x + accept.bounds.width / 2;
   const y = accept.bounds.y + accept.bounds.height / 2;
   const effects = (["pointer_down","pointer_up"] as const).flatMap(kind => driver.send({
    kind: "input", event: { kind, id: 1, x, y, source: "touch", timestamp: driver.now + 1, repeat: false },
   }));
   expect(effects.some(effect => effect.kind === "machine_request" || effect.kind === "read_content")).toBe(false);
   // The press frame precedes the state transition on release.
   if (complete) expect(frame([...effects].reverse()).nodes.find(node => node.id === accept.id)?.interaction.enabled).toBe(false);
  } finally {
   driver.runtime.dispose();
  }
 }
});

it.each([[256,144],[360,360],[640,172],[172,640],[480,320],[800,480],[1280,720]])(
 "opens a demo file for review without machine commands at %i × %i", async (width,height) => {
 const driver = new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,
  shape:width===height?"round":"rect",orientation:width<height?"portrait":"landscape"}});
 try {
  const request = driver.send({kind:"start",interface_id:"demo",entry_screen:"files.yaml"}).find(e=>e.kind==="read_content");
  if (!request) throw Error("Missing demo files route");
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/files.yaml",import.meta.url)).bytes();
  const files = frame(driver.send({kind:"content_loaded",path:request.path,key:request.key,bytes}));
  const row = files.nodes.find(n=>["standard-17","wide-28","compact-16"].includes(n.id));
  if (!row) throw Error("Missing Benchy row");
  expect(row.text).toBe("Benchy · 1 h 25 min");
  driver.send({kind:"input",event:{kind:"focus",node_id:row.id,source:"button",timestamp:driver.now+1,repeat:false}});
  const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
  expect(effects.some(e=>e.kind==="machine_request")).toBe(false);
  expect(effects.find(e=>e.kind==="read_content")?.path).toBe("file-details.yaml");
 } finally { driver.runtime.dispose(); }
});

it.each(DISPLAY_PRESETS)("returns from the simulated bed map on $id without sending machine commands", async ({ width, height, shape }) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {
  ...config().viewport, width, height, shape, orientation: height > width ? "portrait" : "landscape",
 }});
 try {
  driver.load(screen("origin", []));
  /** Check every transition, including focus and content load, for controller traffic. */
  function local(event: Parameters<Driver["send"]>[0]): ReturnType<Driver["send"]> {
   const effects = driver.send(event);
   expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
   return effects;
  }
  /** Resolve the route requested by the saved screen, including its return arguments. */
  async function arrive(effects: ReturnType<Driver["send"]>, path: string): Promise<ReturnType<typeof frame>> {
   const read = effects.find(effect => effect.kind === "read_content");
   if (!read) throw new Error("Missing demo route " + path);
   expect(read.path).toBe(path);
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
   return frame(local({kind:"content_loaded", key:read.key, path, bytes}));
  }
  /** Focus the authored control before activation so scrolling layouts are exercised. */
  function press(view: ReturnType<typeof frame>, ids: string[]): ReturnType<Driver["send"]> {
   const matches = view.nodes.filter(node => ids.includes(node.id) && node.interaction.enabled);
   expect(matches).toHaveLength(1);
   const node_id = matches[0]!.id;
   const focused = frame(local({kind:"input", event:{kind:"focus", node_id, source:"button", timestamp:driver.now+1, repeat:false}}));
   expect(focused.nodes.find(node => node.id === node_id)?.clip.height).toBeGreaterThan(0);
   return local({kind:"input", event:{kind:"activate", source:"button", timestamp:driver.now+1, repeat:false}});
  }
  const back = ["standard-17", "wide-28", "compact-17"];
  const open = ["standard-36", "wide-47", "compact-20"];
  const direct = await arrive(local({kind:"navigate", target:"absolute-move.yaml", mode:"push"}), "absolute-move.yaml");
  const menu = await arrive(press(direct, back), "move.yaml");
  const map = await arrive(press(menu, open), "absolute-move.yaml");
  expect(map.nodes.filter(node => node.id === "absolute_work_area")).toHaveLength(1);
  const fields = ["absolute_target_x", "absolute_target_y"];
  expect(map.nodes.some(node => fields.includes(node.id))).toBe(false);
  const edit = frame(press(map, ["standard-18", "wide-29", "compact-18"]));
  for (const id of fields) {
   expect(edit.nodes.filter(node => node.id === id)).toHaveLength(1);
  }
  const returned = press(edit, back);
  expect(returned.some(effect => effect.kind === "read_content")).toBe(false);
  expect(frame(returned).nodes.some(node => open.includes(node.id))).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it.each(["menu", "history"])("keeps a single motion return for %s", async return_path => {
 const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width: 800, height: 480}});
 try {
  driver.load(screen("origin", [{kind: "button", id: "open_motion", text: "Motion", events: {
   activate: [{kind: "navigate", target: "motion.yaml", mode: "push", arguments: {return_path}}],
  }}]));
  const activate = (node_id: string) => {
   driver.send({kind: "input", event: {kind: "focus", node_id, source: "button", timestamp: driver.now + 1, repeat: false}});
   return driver.send({kind: "input", event: {kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false}});
  };
  const read = activate("open_motion").find(effect => effect.kind === "read_content");
  if (!read) throw new Error("Missing Motion route");
  const bytes = await Bun.file(new URL("../../../../demos/3d-printer/motion.yaml", import.meta.url)).bytes();
  const view = frame(driver.send({kind: "content_loaded", key: read.key, path: read.path, bytes}));
  expect(view.nodes.some(node => node.id === "operator-Back")).toBe(false);
  const back = view.nodes.find(node => node.id === "standard-23");
  if (!back) throw new Error("Missing authored Back control");
  expect(back.clip).toEqual(back.bounds);
  const effects = activate(back.id);
  expect(effects.some(effect => effect.kind === "machine_request")).toBe(false);
  if (return_path === "menu") expect(effects.find(effect => effect.kind === "read_content")?.path).toBe("settings.yaml");
  else expect(frame(effects).nodes.some(node => node.id === "open_motion")).toBe(true);
 } finally { driver.runtime.dispose(); }
});

it.each(["files", "mesh", "paused", "preheat", "prepare", "print-confirm", "printing", "settings", "stop-confirm", "temperature"])(
 "%s retains its authored return without adding a second Back action", async name => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport, width: 800, height: 480}});
  try {
   driver.load(screen("origin"));
   const path = name + ".yaml";
   const read = driver.send({kind: "navigate", target: path, mode: "push"}).find(effect => effect.kind === "read_content");
   if (!read) throw new Error("Missing demo route " + path);
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/" + path, import.meta.url)).bytes();
   const view = frame(driver.send({kind: "content_loaded", key: read.key, path, bytes}));
   const exits = view.nodes.filter(node => node.kind === "button" && node.text === "Back");
   expect(exits).toHaveLength(1);
   if (!exits[0]) throw new Error("Missing exit in " + name);
   expect(exits[0].id).not.toBe("operator-Back");
   expect(exits[0].clip).toEqual(exits[0].bounds);
  } finally { driver.runtime.dispose(); }
 });

const chooser_sizes = [[256,144],[360,360],[480,480],[640,172],[172,640],[800,480],[1024,600],[1280,720]] as const;
it.each(chooser_sizes.flatMap(([width,height]) =>
 (["main","archive","direct"] as const).map(origin => [width,height,origin] as const)))(
 "preserves demo file choice at %i × %i from %s", async (width,height,origin) => {
 const driver = new Driver({registry: COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,
  shape:width===360?"round":"rect",orientation:width<height?"portrait":"landscape"}});
 try {
  driver.load(screen("origin", [], {session_defaults:{sample_boat:origin==="archive"?"archive":"main"}}));
  let effects = driver.send({kind:"navigate",target:origin==="direct"?"file-details.yaml":"files.yaml",mode:"push"});
  /** Follow only the expected local demo navigation. */
  async function load(path: string): Promise<ReturnType<typeof frame>> {
   const read = effects.find(effect=>effect.kind==="read_content");
   if (!read) throw Error("Missing read for "+path);
   expect(read.path).toBe(path);
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/"+path,import.meta.url)).bytes();
   effects = driver.send({kind:"content_loaded",path,key:read.key,bytes});
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
   return frame(effects);
  }
  /** Use authored IDs so localization cannot change which control the test operates. */
  function press(view: ReturnType<typeof frame>, ids: string[]): string {
   const node = view.nodes.find(n=>ids.includes(n.id));
   if (!node?.interaction.enabled) throw Error("Missing enabled control "+ids.join("/"));
   const focused = driver.send({kind:"input",event:{kind:"focus",node_id:node.id,source:"button",timestamp:driver.now+1,repeat:false}});
   expect(focused.some(effect=>effect.kind==="machine_request")).toBe(false);
   effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
   return node.id;
  }
  const choices = ["standard-18","wide-29","pick_another"];
  const boat_ids = ["standard-17","wide-28","compact-16"];
  if (origin==="direct") {
   press(await load("file-details.yaml"),["sample_missing.action"]);
  }
  let files = await load("files.yaml");
  if (origin==="archive") {
   press(files,["sample_folder_tabs.tab.1"]);
   files = frame(effects);
  }
  const boat = press(files,boat_ids);
  const details = await load("file-details.yaml");
  expect(details.nodes.some(n=>n.text?.includes("Benchy"))).toBe(true);
  expect(details.nodes.some(n=>n.text==="Printer controls")).toBe(false);
  expect(details.nodes.some(n=>n.text==="Back"&&n.interaction.enabled)).toBe(true);
  expect(details.nodes.some(n=>n.text==="Home"&&n.interaction.enabled)).toBe(true);
  if(width>=800&&height>=420){
   expect(details.nodes.some(n=>n.text==="Est. time")).toBe(true);
   expect(details.nodes.some(n=>n.text==="1 h 25 min")).toBe(true);
  }
  if(width>=800&&width<1100&&height>=420){
   expect(details.nodes.some(n=>n.id==="selected_file_facts")).toBe(true);
   expect(details.nodes.some(n=>n.id==="selected_file_actions")).toBe(true);
   expect(details.nodes.some(n=>n.text==="Material")).toBe(true);
   expect(details.nodes.some(n=>n.text==="PLA")).toBe(true);
   const management_id=origin==="archive"?"restore_file":"archive_file";
   for(const id of ["standard-17","standard-18",management_id,"remove_sample"]){
    const target=details.nodes.find(n=>n.id===id);
    if(!target)throw new Error(`${width}×${height}: missing ${id} in the file actions pane`);
    expect(target.interaction.enabled).toBe(true);
    expect(target.clip).toEqual(target.bounds);
   }
  }
  press(details,["standard-17","wide-28","compact-15"]);
  press(await load("print-confirm.yaml"),["standard-18","wide-29","compact-17"]);
  const restored = frame(effects);
  const choice = restored.nodes.find(n=>choices.includes(n.id));
  expect(choice?.text).toBe("Choose another file");
  if (height===480) expect(choice?.clip).toEqual(choice?.bounds);
  press(restored,choices);
  expect(effects.some(effect=>effect.kind==="read_content")).toBe(false);
  const list = frame(effects);
  expect(list.focus_id).toBe(boat);
  expect(list.nodes.some(node=>node.id==="sample_folder_tabs.tab_active."+(origin==="archive"?"1":"0"))).toBe(true);
  expect(list.nodes.find(node=>node.id===boat)?.text).toContain("Benchy");
 } finally { driver.runtime.dispose(); }
});

it.each([0,50])("keeps the active file at %i percent after Resume and Back on the short bar", async progress => {
 const driver = new Driver({registry: COMPONENT_REGISTRY,viewport:{...config().viewport,width:640,height:172}});
 try {
  driver.load(screen("origin",[],{session_defaults:{
   demo_print:"paused",filename:"Benchy",chosen_filename:"Bracket",progress,
  }}));
  let effects = driver.send({kind:"navigate",target:"paused.yaml",mode:"push"});
  for(const [path,id] of [["paused.yaml","compact-16"],["printing.yaml","compact-20"],["home.yaml","compact-15_running"]] as const){
   const read = effects.find(effect=>effect.kind==="read_content");
   if (!read) throw Error("Missing "+path);
   expect(read.path).toBe(path);
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/"+path,import.meta.url)).bytes();
   effects = driver.send({kind:"content_loaded",path,key:read.key,bytes});
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
   const view = frame(effects);
   if(path==="home.yaml"){
    const status = view.nodes.find(node=>node.id==="binding-801591071e17e8e5");
    expect(status?.text).toBe("Benchy · "+progress+" %");
    expect(status?.clip).toEqual(status?.bounds);
   }
   const action = view.nodes.find(node=>node.id===id);
   if(!action?.interaction.enabled)throw Error("Missing "+path+" control "+id);
   expect(action.clip).toEqual(action.bounds);
   const x=action.bounds.x+action.bounds.width/2, y=action.bounds.y+action.bounds.height/2;
   effects = (["pointer_down","pointer_up"] as const).flatMap(kind=>driver.send({
    kind:"input",event:{kind,id:1,x,y,source:"touch",timestamp:driver.now+1,repeat:false},
   }));
   expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
  }
  expect(effects.find(effect=>effect.kind==="read_content")?.path).toBe("printing.yaml");
 }finally{driver.runtime.dispose();}
});

for(const {id,width,height,shape} of DISPLAY_PRESETS){
 it("keeps Reference separate from dashboard navigation on "+id,async ()=>{
  const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width,height,shape,
   orientation:height>width?"portrait":"landscape"}});
  try{
   driver.load(screen("origin",[],{session_defaults:{x:12,y:14,z:18}}));
   const read=driver.send({kind:"navigate",target:"homing.yaml",mode:"push"}).find(e=>e.kind==="read_content");
   if(!read)throw Error("Missing simulated axis reference route");
   const bytes=await Bun.file(new URL("../../../../demos/3d-printer/homing.yaml",import.meta.url)).bytes();
   const effects=driver.send({kind:"content_loaded",path:read.path,key:read.key,bytes});
   expect(effects.some(e=>e.kind==="machine_request")).toBe(false);
   const view=frame(effects);
   expect(view.nodes.find(n=>n.id==="n2")?.text).toBe("Reference axes");
   const compact=width<800||height<=200||shape==="round";
   const wide=width>=1100&&height>=420;
   const prefix=compact?"compact-":wide?"wide-":"standard-";
   const first=compact?15:wide?27:16;
   for(const [index,axes] of ["X Y Z","X","Y","Z"].entries()){
    const node_id=prefix+(first+index);
    const button=view.nodes.find(n=>n.id===node_id);
    expect(button?.asset?.path).toBe("icons/focus-2.png");
    expect(button?.text).toBe("Reference "+axes.replaceAll(" ",""));
    const focus=driver.send({kind:"input",event:{kind:"focus",node_id,timestamp:driver.now+1,source:"button",repeat:false}});
    const press=driver.send({kind:"input",event:{kind:"activate",timestamp:driver.now+1,source:"button",repeat:false}});
    expect([...focus,...press].some(e=>e.kind==="machine_request"||e.kind==="read_content")).toBe(false);
    expect(frame(press).nodes.some(n=>n.text==="Last simulated reference · "+axes)).toBe(true);
   }
  }finally{driver.runtime.dispose();}
 });
}

for (const {id,width,height,shape} of DISPLAY_PRESETS) {
 if (width < 800 || shape !== "rect") continue;
 it.each(["load","unload"])("should expose the %s confirmation without scrolling on " + id, async operation => {
  const driver = new Driver({registry: COMPONENT_REGISTRY, viewport: {...config().viewport,width,height,shape}});
  try {
   driver.load(screen("origin", [{kind:"button",id:"guide",text:"Filament",events:{
    activate:[{kind:"navigate",target:"filament-guide.yaml",mode:"push",arguments:{operation,return_path:"history"}}],
   }}],{session_defaults:{filament:operation==="load"?"Unloaded":"Loaded"}}));
   /** Simulate a physical button without allowing an external command. */
   function press(node_id: string): ReturnType<Driver["send"]> {
    const focus = driver.send({kind:"input",event:{kind:"focus",node_id,source:"button",timestamp:driver.now+1,repeat:false}});
    expect(focus.some(e=>e.kind==="machine_request")).toBe(false);
    const effects = driver.send({kind:"input",event:{kind:"activate",source:"button",timestamp:driver.now+1,repeat:false}});
    expect(effects.some(e=>e.kind==="machine_request")).toBe(false);
    return effects;
   }
   const read = press("guide").find(e=>e.kind==="read_content");
   if (!read || read.path!=="filament-guide.yaml") throw Error("Missing filament guide");
   const bytes = await Bun.file(new URL("../../../../demos/3d-printer/filament-guide.yaml",import.meta.url)).bytes();
   const opened = driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes});
   expect(opened.some(e=>e.kind==="machine_request")).toBe(false);
   const target = "filament_"+operation+"_confirmation";
   const control = frame(opened).nodes.find(n=>n.id===target);
   if (!control) throw Error(target);
   expect(control.interaction.enabled).toBe(true);
   expect(control.clip.height).toBeCloseTo(control.bounds.height,1);
   expect(control.clip.width).toBeCloseTo(control.bounds.width,1);
   const done = frame(press(target)).nodes.find(n=>n.id===target);
   expect(done?.interaction.enabled).toBe(false);
   expect(done?.text).toBe(operation==="load"?"Demo filament loaded":"Demo filament unloaded");
  } finally {
   driver.runtime.dispose();
  }
 });
}

it("keeps compact filament state and unload availability truthful", async () => {
 const bytes=await Bun.file(new URL("../../../../demos/3d-printer/filament-guide.yaml",import.meta.url)).bytes();
 const presets=DISPLAY_PRESETS.filter(preset=>(preset.width===256&&preset.height===144)||(preset.width===640&&preset.height===172));
 const fixtures:Array<{filament?:string|null;expected:string}>=[
  {expected:"Filament unknown · load first"},
  {filament:null,expected:"Filament unknown · load first"},
  {filament:"Unloaded",expected:"Filament empty · load first"},
  {filament:"Loaded",expected:"Filament · Loaded"},
 ];
 for(const preset of presets){
  for(const fixture of fixtures){
   const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:preset.width,height:preset.height,shape:preset.shape}});
   try{
    driver.load(screen("origin",[{kind:"button",id:"guide",text:"Unload filament",events:{activate:[{kind:"navigate",target:"filament-guide.yaml",mode:"push",arguments:{operation:"unload",return_path:"history"}}]}}],{session_defaults:{filament:fixture.filament}}));
    driver.send({kind:"input",event:{kind:"focus",node_id:"guide",source:"button",timestamp:driver.now+1,repeat:false}});
    const read=driver.send({kind:"input",event:{kind:"activate",node_id:"guide",source:"button",timestamp:driver.now+1,repeat:false}}).find(effect=>effect.kind==="read_content");
    if(!read)throw new Error("Missing compact filament guide request");
    expect(read.screen_arguments).toMatchObject({operation:"unload",return_path:"history"});
    const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes});
    expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
    const nodes=frame(effects).nodes;
    const summary=nodes.find(node=>node.id.startsWith("filament_guide_summary")&&node.text!==undefined);
    expect(summary?.text).toBe(fixture.expected);
    expect(summary?.clip.height).toBeGreaterThan(0);
   }finally{driver.runtime.dispose();}
  }
 }
});

it("shows the reason unload is unavailable on every display preset", async () => {
 const bytes=await Bun.file(new URL("../../../../demos/3d-printer/filament-guide.yaml",import.meta.url)).bytes();
 const fixtures:Array<{filament?:string|null;blocked:boolean}>=[
  {blocked:true},
  {filament:null,blocked:true},
  {filament:"Unloaded",blocked:true},
  {filament:"Loaded",blocked:false},
 ];
 for(const preset of DISPLAY_PRESETS){
  for(const fixture of fixtures){
   const driver=new Driver({registry:COMPONENT_REGISTRY,viewport:{...config().viewport,width:preset.width,height:preset.height,shape:preset.shape}});
   try{
    driver.load(screen("origin",[{kind:"button",id:"guide",text:"Unload filament",events:{activate:[{kind:"navigate",target:"filament-guide.yaml",mode:"push",arguments:{operation:"unload",return_path:"history"}}]}}],{session_defaults:{filament:fixture.filament}}));
    driver.send({kind:"input",event:{kind:"focus",node_id:"guide",source:"button",timestamp:driver.now+1,repeat:false}});
    const read=driver.send({kind:"input",event:{kind:"activate",node_id:"guide",source:"button",timestamp:driver.now+1,repeat:false}}).find(effect=>effect.kind==="read_content");
    if(!read)throw new Error("Missing unload guide request");
    expect(read.screen_arguments).toMatchObject({operation:"unload",return_path:"history"});
    const effects=driver.send({kind:"content_loaded",key:read.key,path:read.path,bytes});
    expect(effects.some(effect=>effect.kind==="machine_request")).toBe(false);
    const visible=frame(effects).nodes.some(node=>node.text?.includes("load first")&&node.clip.height>0);
    expect(visible).toBe(fixture.blocked);
   }finally{driver.runtime.dispose();}
  }
 }
});
