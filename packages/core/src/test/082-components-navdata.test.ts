// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type RenderFrame } from "@smoothie-control/contracts";
import { decode_screen, read_restricted_yaml } from "../index.ts";
import { THEME_NAMES, VIEWPORTS, draw_of, entries, example_node, find_node, frame_problems, matrix_problems, registry, registry_issues, render_node, render_nodes, themes, type Node } from "./components_helpers.ts";
import { Driver, frame, required } from "./runtime_helpers.ts";

/** The 20 kinds of this batch (Navigation + Data, spec section 8). */
const NAVIGATION = ["tabs", "accordion", "stepper", "breadcrumbs", "pagination", "carousel", "timeline", "tree_view", "wizard", "page_indicator"] as const;
const DATA = ["data_table", "table", "definition_list", "line_chart", "bar_chart", "pie_chart", "donut_chart", "histogram", "progress_steps", "timeline_chart"] as const;
const BATCH = [...NAVIGATION, ...DATA];
/** The composed lab screens (examples/component-lab) that between them use every kind of the batch. */
const LAB_SCREENS = ["navdata.yaml", "navdata-2.yaml"] as const;
/** Kinds whose examples draw no text on purpose (pure drawings). */
const TEXTLESS = new Map<string, readonly ("minimal" | "complete")[]>([["page_indicator", ["minimal", "complete"]], ["line_chart", ["minimal"]], ["bar_chart", ["minimal"]], ["pie_chart", ["minimal"]]]);

describe("navigation and data batch: registry", () => {
 it("should define every kind of the batch in its category without registry issues", () => {
  expect(BATCH.length).toBe(20);
  const mine = registry_issues.filter(issue => BATCH.includes(issue.kind as never));
  expect(mine.map(i => `${i.kind} ${i.code} ${i.path} ${i.message}`)).toEqual([]);
  for (const kind of NAVIGATION) expect(entries.get(kind)?.category).toBe("navigation");
  for (const kind of DATA) expect(entries.get(kind)?.category).toBe("data");
 });
 it("should document every prop, part and event of every kind", () => {
  for (const kind of BATCH) {
   const entry = entries.get(kind) as unknown as { props?: Record<string, { doc?: string }>; parts?: Record<string, { doc?: string }>; events?: Record<string, { doc?: string }> };
   for (const group of [entry.props ?? {}, entry.parts ?? {}, entry.events ?? {}]) for (const [name, def] of Object.entries(group)) expect(`${kind}.${name}:${(def.doc ?? "").length > 10}`).toBe(`${kind}.${name}:true`);
  }
 });
});

describe("navigation and data batch: render matrix (4 themes x 3 viewports)", () => {
 for (const kind of BATCH.filter(k => entries.has(k))) for (const which of ["minimal", "complete"] as const) {
  it(`should render the ${which} example of ${kind} cleanly everywhere`, () => {
   const node = example_node(kind, which);
   expect(matrix_problems(node, { expect_text: !TEXTLESS.get(kind)?.includes(which) })).toEqual([]);
  });
 }
});

// ---------------------------------------------------------------------------------------------------------------------
// Targeted behavior: the matrix proves every example renders cleanly; these prove the components actually behave.
// ---------------------------------------------------------------------------------------------------------------------
type Input = Parameters<Driver["send"]>[0];
const activate = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "activate", source: "button", timestamp: driver.now + 1, repeat: false } }));
const focus_next = (driver: Driver): RenderFrame => frame(driver.send({ kind: "input", event: { kind: "focus_next", source: "button", timestamp: driver.now + 1, repeat: false } } as Input));
const pointer = (driver: Driver, kind: "pointer_down" | "pointer_up", x: number, y: number): RenderFrame => frame(driver.send({ kind: "input", event: { kind, timestamp: driver.now + 1, source: "pointer", repeat: false, x, y } } as Input));
const has = (f: RenderFrame, id: string): boolean => f.nodes.some(node => node.id === id);
const texts = (f: RenderFrame): string[] => f.nodes.flatMap(node => [...(node.text ? [node.text] : []), ...(node.draw ?? []).flatMap(p => (p.kind === "text" ? [p.text] : []))]);
const text_of = (f: RenderFrame, id: string): string | undefined => f.nodes.find(node => node.id === id)?.text;
/** A text node that only shows while the session flag is set: proves an author event ran its action. */
const seen = (key: string): Node => ({ id: `seen_${key}`, kind: "text", text: `fired ${key}`, bindings: { visible: `session.${key} ?? false` } }) as unknown as Node;
const flag = (key: string): unknown => ({ kind: "set_state", scope: "session", key, value: true });
/** A readout of a screen state key: a number printed with `fmt`, or the string itself. */
const readout = (key: string, kind: "number" | "string" = "number", scope: "screen" | "session" = "screen"): Node => ({ id: `rd_${key}`, kind: "text", text: "-", bindings: { text: kind === "number" ? `fmt(${scope}.${key} ?? -1, 0)` : `${scope}.${key} ?? 'none'` } }) as unknown as Node;
const draw_json = (node: Node, extra: Record<string, unknown> = {}): string => JSON.stringify(draw_of(render_node(structuredClone(node), extra), node.id as string));
const style_of = (node: Node, id: string, theme = "light"): string => JSON.stringify(find_node(render_node(structuredClone(node), { theme }), id)?.style);
const labelled = (node: Record<string, unknown>): Node => ({ a11y: { label: "Test" }, ...node }) as unknown as Node;

describe("navigation and data batch: tabs, accordion, tree_view", () => {
 it("should switch the tab and its panel, store the key and raise select", () => {
  const tabs = { ...example_node("tabs", "complete"), events: { select: [flag("tab_changed")] } } as Node;
  const rendered = render_nodes([tabs, readout("printer_tab", "string"), seen("tab_changed")], { initial_focus: "printer_tabs.tab.2" });
  // Wave 6: a named select_key is seeded with the registry default (initial) at start, so the readout shows the real current tab.
  expect(text_of(rendered.frame, "rd_printer_tab")).toBe("temps");
  expect(has(rendered.frame, "printer_tabs.tab_active.1")).toBe(true);
  expect(texts(rendered.frame)).toContain("Hotend 215 °C");
  expect(texts(rendered.frame)).not.toContain("X 120 Y 80");
  const after = activate(rendered.driver);
  expect(text_of(after, "rd_printer_tab")).toBe("motion");
  expect(has(after, "printer_tabs.tab_active.2")).toBe(true);
  expect(has(after, "printer_tabs.tab.1")).toBe(true);
  expect(texts(after)).toContain("X 120 Y 80");
  expect(texts(after)).not.toContain("Hotend 215 °C");
  expect(has(after, "seen_tab_changed")).toBe(true);
 });
 it("should not select a disabled tab and should style each variant differently", () => {
  const tabs = { ...example_node("tabs", "minimal"), items: [{ key: "a", text: "A" }, { key: "b", text: "B", enabled: false }] } as Node;
  expect(render_node(tabs).frame.nodes.find(n => n.id === "views.tab.1")?.interaction.enabled).toBe(false);
  const styles = (["underline", "pill", "filled"] as const).map(variant => style_of({ ...tabs, variant } as Node, "views.tab_active.0"));
  expect(new Set(styles).size).toBe(3);
 });
 it("should start accordion sections closed, open one on activation and raise toggle", () => {
  const acc = { ...example_node("accordion", "complete"), initial: "none", events: { toggle: [flag("acc_toggled")] } } as Node;
  const rendered = render_nodes([acc, seen("acc_toggled")], { initial_focus: "settings_groups.header.0" });
  expect(texts(rendered.frame)).not.toContain("Speed 120 mm/s");
  const opened = activate(rendered.driver);
  expect(texts(opened)).toContain("Speed 120 mm/s");
  expect(text_of(opened, "settings_groups.header.0")).toContain("▾");
  expect(has(opened, "seen_acc_toggled")).toBe(true);
  const closed = activate(rendered.driver);
  expect(texts(closed)).not.toContain("Speed 120 mm/s");
  expect(render_node(acc).frame.nodes.find(n => n.id === "settings_groups.header.2")?.interaction.enabled).toBe(false);
 });
 it("should keep one accordion section open unless multiple is on", () => {
  const acc = { ...example_node("accordion", "complete"), multiple: false, initial: "first", events: {} } as Node;
  const rendered = render_nodes([acc], { initial_focus: "settings_groups.header.1" });
  expect(texts(rendered.frame)).toContain("Speed 120 mm/s");
  const after = activate(rendered.driver);
  expect(texts(after)).toContain("Bed 60 C");
  expect(texts(after)).not.toContain("Speed 120 mm/s");
 });
 it("should open the tree branch by tap, hide children of closed branches, store the leaf and raise events", () => {
  const tree = { ...example_node("tree_view", "complete"), initial: "collapsed", events: { toggle: [flag("tree_toggled")], select: [flag("tree_picked")] } } as Node;
  const rendered = render_nodes([tree, readout("sd_tree_file", "string"), seen("tree_toggled"), seen("tree_picked")], { initial_focus: "sd_tree.branch.0" });
  expect(texts(rendered.frame)).toContain("▸  gcode");
  expect(has(rendered.frame, "sd_tree.branch.1")).toBe(false);
  expect(has(rendered.frame, "sd_tree.leaf.2")).toBe(false);
  const opened = activate(rendered.driver);
  expect(text_of(opened, "sd_tree.branch.0")).toBe("▾  gcode");
  expect(has(opened, "sd_tree.branch.1")).toBe(true);
  expect(has(opened, "sd_tree.leaf.2")).toBe(false);
  expect(has(opened, "seen_tree_toggled")).toBe(true);
  const closed = activate(rendered.driver);
  expect(has(closed, "sd_tree.branch.1")).toBe(false);
  expect(text_of(closed, "sd_tree.branch.0")).toBe("▸  gcode");
 });
 it("should select a tree leaf and show every row when the tree starts expanded", () => {
  const tree = { ...example_node("tree_view", "complete"), events: { select: [flag("tree_picked")] } } as Node;
  const rendered = render_nodes([tree, readout("sd_tree_file", "string"), seen("tree_picked")], { initial_focus: "sd_tree.leaf.4" });
  for (const id of ["sd_tree.leaf.2", "sd_tree.leaf.3", "sd_tree.leaf.4", "sd_tree.leaf.5"]) expect(has(rendered.frame, id)).toBe(true);
  const after = activate(rendered.driver);
  expect(text_of(after, "rd_sd_tree_file")).toBe("parts");
  expect(has(after, "seen_tree_picked")).toBe(true);
 });
});

describe("navigation and data batch: initial state with a named key, focus and pointer", () => {
 it("should honour initial when the author names the state key", () => {
  const stepper = render_node(example_node("stepper", "complete"));
  const moved = render_node({ ...example_node("stepper", "complete"), initial: 3 } as Node);
  expect(JSON.stringify(draw_of(stepper, "job_setup"))).not.toBe(JSON.stringify(draw_of(moved, "job_setup")));
  const acc = render_node({ ...example_node("accordion", "complete"), initial: "all" } as Node);
  expect(texts(acc.frame)).toEqual(expect.arrayContaining(["Speed 120 mm/s", "Bed 60 C"]));
  const table = render_node(example_node("data_table", "complete"));
  const other = render_node({ ...example_node("data_table", "complete"), initial: "Lid" } as Node);
  expect(JSON.stringify(table.frame.nodes.map(n => n.style))).not.toBe(JSON.stringify(other.frame.nodes.map(n => n.style)));
  const tree = render_node({ ...example_node("tree_view", "complete"), initial: "collapsed" } as Node);
  expect(has(tree.frame, "sd_tree.leaf.2")).toBe(false);
 });
 it("should move focus through the tabs with the button focus key and select with a pointer tap", () => {
  const rendered = render_nodes([example_node("tabs", "complete"), readout("printer_tab", "string")], { initial_focus: "printer_tabs.tab.0" });
  const moved = focus_next(rendered.driver);
  expect(moved.nodes.filter(n => n.interaction.focused).map(n => n.id)).not.toContain("printer_tabs.tab.0");
  const box = find_node(rendered, "printer_tabs.tab.2")?.bounds as { x: number; y: number; width: number; height: number };
  pointer(rendered.driver, "pointer_down", box.x + box.width / 2, box.y + box.height / 2);
  const tapped = pointer(rendered.driver, "pointer_up", box.x + box.width / 2, box.y + box.height / 2);
  expect(text_of(tapped, "rd_printer_tab")).toBe("motion");
 });
});

describe("navigation and data batch: stepper, wizard, breadcrumbs, pagination, carousel, timeline", () => {
 it("should jump the stepper to the tapped step and raise select", () => {
  const stepper = { ...example_node("stepper", "complete"), events: { select: [flag("step_changed")] } } as Node;
  const rendered = render_nodes([stepper, readout("job_setup_step"), seen("step_changed")], { initial_focus: "job_setup.hit.3" });
  // Wave 6: the named key is seeded with the example initial step.
  expect(text_of(rendered.frame, "rd_job_setup_step")).toBe("1");
  const before = draw_json(stepper);
  const after = activate(rendered.driver);
  expect(text_of(after, "rd_job_setup_step")).toBe("3");
  expect(has(after, "seen_step_changed")).toBe(true);
  expect(JSON.stringify(draw_of({ frame: after } as never, "job_setup"))).not.toBe(before);
 });
 it("should disable the stepper hit areas when locked", () => {
  const stepper = { ...example_node("stepper", "complete"), locked: true } as Node;
  const nodes = render_node(stepper).frame.nodes.filter(n => n.id.startsWith("job_setup.hit."));
  expect(nodes.length).toBeGreaterThan(0);
  for (const node of nodes) expect(node.interaction.enabled).toBe(false);
 });
 it("should advance the wizard with next, fire next and finish, and block back on the first step", () => {
  const wizard = { ...example_node("wizard", "complete") } as Node;
  const rendered = render_nodes([wizard, readout("job_wizard_step"), readout("wizard_last", "string", "session")], { initial_focus: "job_wizard.next" });
  expect(rendered.frame.nodes.find(n => n.id === "job_wizard.back")?.interaction.enabled).toBe(false);
  expect(texts(rendered.frame)).toContain("Heat the bed and hotend");
  const second = activate(rendered.driver);
  expect(text_of(second, "rd_job_wizard_step")).toBe("1");
  expect(texts(second)).toContain("Home all axes");
  expect(texts(second)).not.toContain("Heat the bed and hotend");
  expect(text_of(second, "rd_wizard_last")).toBe("next");
  expect(second.nodes.find(n => n.id === "job_wizard.back")?.interaction.enabled).toBe(true);
  activate(rendered.driver);
  const last = activate(rendered.driver);
  expect(text_of(last, "rd_job_wizard_step")).toBe("3");
  expect(has(last, "job_wizard.finish")).toBe(true);
  expect(has(last, "job_wizard.next")).toBe(false);
  const at_end = render_nodes([{ ...wizard, initial: 3 } as Node, readout("wizard_last", "string", "session")], { initial_focus: "job_wizard.finish" });
  expect(text_of(activate(at_end.driver), "rd_wizard_last")).toBe("finish");
 });
 it("should trim the breadcrumb trail to the tapped crumb and raise select", () => {
  const crumbs = { ...example_node("breadcrumbs", "complete"), events: { select: [flag("crumb_picked")] } } as Node;
  const rendered = render_nodes([crumbs, readout("file_path_level"), seen("crumb_picked")], { initial_focus: "file_path.link.0" });
  expect(texts(rendered.frame)).toContain("Benchy");
  const after = activate(rendered.driver);
  expect(text_of(after, "rd_file_path_level")).toBe("0");
  expect(has(after, "seen_crumb_picked")).toBe(true);
 });
 it("should page through pagination, clamp at the ends and raise change", () => {
  const pager = labelled({ id: "pg", kind: "pagination", pages: 9, initial: 4, select_key: "pg_page", events: { change: [flag("page_changed")] } });
  const rendered = render_nodes([pager, readout("pg_page"), seen("page_changed")], { initial_focus: "pg.next" });
  expect(texts(rendered.frame)).toEqual(expect.arrayContaining(["2", "3", "4", "5", "6"]));
  const next = activate(rendered.driver);
  expect(text_of(next, "rd_pg_page")).toBe("5");
  expect(has(next, "seen_page_changed")).toBe(true);
  expect(text_of(next, "pg.page_current.2")).toBe("5");
  const bounded = labelled({ id: "pb", kind: "pagination", pages: 3, initial: 3, select_key: "pb_page" });
  const end = render_nodes([bounded, readout("pb_page")], { initial_focus: "pb.next" });
  const stay = activate(end.driver);
  expect(["-1", "3"]).toContain(text_of(stay, "rd_pb_page") as string);
 });
 it("should react to a bound pagination page count", () => {
  const pager = labelled({ id: "pg", kind: "pagination", initial: 1, bindings: { pages: "screen.n" } });
  const grow = { id: "grow", kind: "button", text: "grow", events: { activate: [{ kind: "set_state", scope: "screen", key: "n", value: 9 }] } } as unknown as Node;
  const rendered = render_nodes([pager, grow], { initial_focus: "grow", state_defaults: { n: 2 } });
  const few = texts(rendered.frame);
  expect(few).not.toContain("5");
  expect(texts(activate(rendered.driver))).toContain("5");
 });
 it("should move the carousel to the next slide, show only that slide, wrap when looping and raise change", () => {
  const carousel = { ...example_node("carousel", "complete"), initial: 3, loop: true, events: { change: [flag("slide_changed")] } } as Node;
  const rendered = render_nodes([carousel, readout("quick_start_slide"), seen("slide_changed")], { initial_focus: "quick_start.next" });
  expect(texts(rendered.frame)).toContain("Start the print");
  expect(texts(rendered.frame)).not.toContain("Level the bed");
  const wrapped = activate(rendered.driver);
  expect(text_of(wrapped, "rd_quick_start_slide")).toBe("0");
  expect(texts(wrapped)).toContain("Level the bed");
  expect(texts(wrapped)).not.toContain("Start the print");
  expect(has(wrapped, "seen_slide_changed")).toBe(true);
 });
 it("should disable the carousel back arrow on the first slide when not looping", () => {
  const rendered = render_node(example_node("carousel", "minimal"));
  expect(rendered.frame.nodes.find(n => n.id === "tour.prev")?.interaction.enabled).toBe(false);
  expect(rendered.frame.nodes.find(n => n.id === "tour.next")?.interaction.enabled).toBe(true);
 });
 it("should connect every timeline entry to the next one but not the last", () => {
  const timeline = example_node("timeline", "complete") as Node;
  const count = (items: number) => render_nodes([{ ...timeline, items: Array.from({ length: items }, (_, i) => ({ key: `k${i}`, text: `Phase ${i}` })) } as unknown as Node]).frame.nodes.filter(n => /\.line(_done)?\.\d+$/.test(n.id)).length;
  expect(count(4)).toBeGreaterThan(0);
  expect(count(4)).toBe(3);
  expect(count(1)).toBe(0);
 });
 it("should store the tapped timeline entry, raise select and move the progress with current", () => {
  const timeline = { ...example_node("timeline", "complete"), events: { select: [flag("entry_picked")] } } as Node;
  const rendered = render_nodes([timeline, readout("job_timeline_pick"), seen("entry_picked")], { initial_focus: "job_timeline.hit.3" });
  const before = draw_json(timeline);
  const after = activate(rendered.driver);
  expect(text_of(after, "rd_job_timeline_pick")).toBe("3");
  expect(has(after, "seen_entry_picked")).toBe(true);
  expect(draw_json({ ...timeline, current: 0 } as Node)).not.toBe(before);
 });
 it("should not make timeline entries buttons unless selectable", () => {
  const rendered = render_node({ ...example_node("timeline", "complete"), selectable: false } as Node);
  expect(rendered.frame.nodes.some(n => n.id.startsWith("job_timeline.hit."))).toBe(false);
 });
 it("should redraw page_indicator when count or current change and differ between variants", () => {
  const one = labelled({ id: "dots", kind: "page_indicator", count: 4, current: 0 });
  const two = { ...one, current: 2 } as Node;
  const more = { ...one, count: 6 } as Node;
  expect(draw_json(one)).not.toBe(draw_json(two));
  expect(draw_json(one)).not.toBe(draw_json(more));
  expect(draw_json({ ...one, variant: "pills" } as Node)).not.toBe(draw_json(one));
 });
 it("should move page_indicator from a bound state value", () => {
  const dots = labelled({ id: "dots", kind: "page_indicator", count: 4, bindings: { current: "screen.dot" } });
  const push = { id: "push", kind: "button", text: "go", events: { activate: [{ kind: "set_state", scope: "screen", key: "dot", value: 3 }] } } as unknown as Node;
  const rendered = render_nodes([dots, push], { initial_focus: "push", state_defaults: { dot: 0 } });
  const before = JSON.stringify(draw_of(rendered, "dots"));
  const after = JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "dots"));
  expect(after).not.toBe(before);
 });
});

describe("navigation and data batch: tables and lists", () => {
 it("should select a data_table row, store it and raise select", () => {
  const table = { ...example_node("data_table", "complete"), events: { select: [flag("row_picked")] } } as Node;
  const rendered = render_nodes([table, seen("row_picked")], { initial_focus: "jobs.row_hit.3" });
  const before = JSON.stringify(rendered.frame.nodes.filter(n => n.id.startsWith("jobs.")).map(n => n.style));
  const after = activate(rendered.driver);
  expect(has(after, "seen_row_picked")).toBe(true);
  expect(JSON.stringify(after.nodes.filter(n => n.id.startsWith("jobs.")).map(n => n.style))).not.toBe(before);
 });
 it("should show all given table rows and bound the number of nodes", () => {
  const rendered = render_node(example_node("table", "complete"));
  const shown = texts(rendered.frame);
  for (const cell of ["T1", "T4", "12.5", "-8.2", "Tool offsets"]) expect(shown).toContain(cell);
  expect(rendered.frame.nodes.length).toBeLessThan(512);
 });
 it("should render the maximum table without exceeding the node budget", () => {
  const rows = Array.from({ length: 16 }, (_, i) => `r${i}`);
  const cells = rows.flatMap((_, i) => [`R${i}`, `${i}`, `${i * 2}`]);
  const table = labelled({ id: "big", kind: "table", columns: [{ text: "Name", grow: 2 }, { text: "A" }, { text: "B" }], rows, cells });
  for (const viewport of Object.keys(VIEWPORTS)) {
   const rendered = render_node(table, { viewport });
   expect(rendered.diagnostics).toEqual([]);
   expect(rendered.frame.nodes.length).toBeLessThanOrEqual(512);
  }
 });
 it("should show the live definition_list values when the live key is written", () => {
  const list = example_node("definition_list", "complete");
  const rendered = render_nodes([list, { id: "push", kind: "button", text: "go", events: { activate: [{ kind: "set_state", scope: "screen", key: "report_values", value: ["2.0.0", "1 min", "70 °C", "cube.gcode"] }] } }] as unknown as Node[], { initial_focus: "push" });
  expect(texts(rendered.frame)).toContain("1.1.4");
  const after = activate(rendered.driver);
  expect(texts(after)).toContain("2.0.0");
  expect(texts(after)).not.toContain("1.1.4");
 });
 it("should lay the definition_list out differently when stacked and tint its tone", () => {
  const list = example_node("definition_list", "complete");
  const side = render_node(list).frame.nodes.length;
  const stacked = render_node({ ...list, orientation: "stacked" } as Node);
  expect(stacked.frame.nodes.find(n => n.id === "report.row.0")?.bounds.height).toBeGreaterThan(render_node(list).frame.nodes.find(n => n.id === "report.row.0")?.bounds.height as number);
  expect(side).toBeGreaterThan(0);
  expect(style_of({ ...list, tone: "error" } as Node, "report.definition.0")).not.toBe(style_of({ ...list, tone: "success" } as Node, "report.definition.0"));
 });
});

describe("navigation and data batch: charts", () => {
 const push = (key: string, value: unknown): Node => ({ id: "push", kind: "button", text: "go", events: { activate: [{ kind: "set_state", scope: "screen", key, value }] } }) as unknown as Node;
 it("should redraw the bar chart when its series is replaced", () => {
  const chart = { ...example_node("bar_chart", "complete"), series_key: "loads" } as Node;
  const rendered = render_nodes([chart, push("loads", [5, 95, 20, 40, 60])], { initial_focus: "push", state_defaults: { loads: [32, 48, 91, 64, 78] } });
  expect(texts(rendered.frame)).not.toContain("No data");
  const before = JSON.stringify(draw_of(rendered, "axis_load"));
  const after = JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "axis_load"));
  expect(after).not.toBe(before);
 });
 it("should colour bar_chart bars past the warning and error thresholds", () => {
  const plain = { ...example_node("bar_chart", "complete"), warn_at: 1000, error_at: 1000, show_values: false } as Node;
  const warned = { ...plain, warn_at: 70, error_at: 90 } as Node;
  expect(draw_json(warned)).not.toBe(draw_json(plain));
 });
 it("should change bar_chart output with variant and tone", () => {
  const base = example_node("bar_chart", "complete");
  const outputs = new Set(["solid", "outline"].map(variant => draw_json({ ...base, variant } as Node)));
  expect(outputs.size).toBeGreaterThan(1);
  expect(draw_json({ ...base, tone: "error" } as Node)).not.toBe(draw_json({ ...base, tone: "success" } as Node));
 });
 it("should show the empty text when a chart has no data", () => {
  const chart = labelled({ id: "empty", kind: "bar_chart", empty_text: "No data yet" });
  expect(texts(render_node(chart).frame)).toContain("No data yet");
 });
 it("should append a sample to the line chart and draw more of the line", () => {
  const chart = { ...example_node("line_chart", "minimal"), series_key: "temps" } as Node;
  const rendered = render_nodes([chart, push("temps", [20, 24, 31, 45, 60, 72, 90, 130, 180])], { initial_focus: "push", state_defaults: { temps: [20, 24, 31, 45, 60, 72] } });
  const before = JSON.stringify(draw_of(rendered, "trend"));
  expect(JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "trend"))).not.toBe(before);
 });
 it("should draw a second line series and a legend when given", () => {
  const one = { ...example_node("line_chart", "complete"), values_2: undefined, legend: undefined } as Node;
  delete (one as Record<string, unknown>).values_2;
  delete (one as Record<string, unknown>).legend;
  const two = example_node("line_chart", "complete");
  expect(draw_json(two).length).toBeGreaterThan(draw_json(one).length);
  expect(texts(render_node(two).frame)).toContain("Bed");
 });
 it("should size pie slices by their share and update when the series changes", () => {
  const pie = { ...example_node("pie_chart", "complete"), series_key: "shares" } as Node;
  const rendered = render_nodes([pie, push("shares", [10, 10, 10, 70])], { initial_focus: "push", state_defaults: { shares: [48, 27, 15, 10] } });
  const before = JSON.stringify(draw_of(rendered, "time_shares"));
  expect(JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "time_shares"))).not.toBe(before);
  expect(texts(rendered.frame)).toEqual(expect.arrayContaining(["Printing", "Idle"]));
 });
 it("should print the total in the middle of the donut and its legend values", () => {
  const rendered = render_node(example_node("donut_chart", "complete"));
  const shown = texts(rendered.frame);
  expect(shown).toEqual(expect.arrayContaining(["Grams", "Black"]));
  expect(shown).toContain("260");
 });
 it("should move the histogram bins when the counts are replaced and mark the target", () => {
  const hist = { ...example_node("histogram", "complete"), series_key: "bins" } as Node;
  const seeded = { state_defaults: { bins: [1, 2, 5, 9, 12, 8, 4, 2, 1] } };
  const rendered = render_nodes([hist, push("bins", [12, 1, 1, 1, 1, 1, 1, 1, 1])], { initial_focus: "push", ...seeded });
  const before = JSON.stringify(draw_of(rendered, "probe_heights"));
  expect(JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "probe_heights"))).not.toBe(before);
  const without = { ...hist } as Record<string, unknown>;
  delete without.marker;
  expect(draw_json(without as Node, seeded)).not.toBe(draw_json(hist, seeded));
 });
 it("should move the progress_steps position and flag a failed step", () => {
  const steps = labelled({ id: "ps", kind: "progress_steps", labels: ["Heat", "Home", "Probe", "Print"], current: 1 });
  const moved = { ...steps, current: 3 } as Node;
  expect(draw_json(steps)).not.toBe(draw_json(moved));
  expect(draw_json({ ...steps, failed: true } as Node)).not.toBe(draw_json(steps));
  expect(texts(render_node(steps).frame)).toEqual(expect.arrayContaining(["Heat", "Print"]));
 });
 it("should follow a bound progress_steps position", () => {
  const steps = labelled({ id: "ps", kind: "progress_steps", labels: ["Heat", "Home", "Probe", "Print"], bindings: { current: "screen.stage" } });
  const go = { id: "go", kind: "button", text: "go", events: { activate: [{ kind: "set_state", scope: "screen", key: "stage", value: 2 }] } } as unknown as Node;
  const rendered = render_nodes([steps, go], { initial_focus: "go", state_defaults: { stage: 0 } });
  const before = JSON.stringify(draw_of(rendered, "ps"));
  expect(JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "ps"))).not.toBe(before);
 });
 it("should redraw the timeline_chart when its segments change and when now moves", () => {
  const chart = { ...example_node("timeline_chart", "complete"), segments_key: "spans" } as Node;
  const rendered = render_nodes([chart, push("spans", [0, 0, 60, 3, 1, 0, 60, 1])], { initial_focus: "push", state_defaults: { spans: [0, 0, 8, 0, 0, 8, 30, 1, 1, 8, 24, 1] } });
  const before = JSON.stringify(draw_of(rendered, "job_timeline"));
  expect(JSON.stringify(draw_of({ frame: activate(rendered.driver) } as never, "job_timeline"))).not.toBe(before);
  const seeded = { state_defaults: { spans: [0, 0, 8, 0, 0, 8, 30, 1, 1, 8, 24, 1] } };
  expect(draw_json({ ...chart, now: 10 } as Node, seeded)).not.toBe(draw_json(chart, seeded));
  expect(texts(rendered.frame)).toEqual(expect.arrayContaining(["State", "Tool"]));
 });
 it("should theme chart colours differently in light and cyberpunk-dark", () => {
  for (const kind of ["bar_chart", "line_chart", "pie_chart", "donut_chart", "histogram", "timeline_chart", "progress_steps", "page_indicator"] as const) {
   const node = example_node(kind, "complete");
   const colours = (theme: string): string => JSON.stringify(draw_of(render_node(structuredClone(node), { theme }), node.id as string).map(p => (p as { color?: string; fill?: string }).color ?? (p as { fill?: string }).fill));
   expect(colours("light")).not.toBe(colours("cyberpunk-dark"));
  }
 });
});

describe("navigation and data batch: rendering on every panel shape", () => {
 it("should keep every interactive example inside the round panel", () => {
  for (const kind of ["tabs", "stepper", "wizard", "pagination", "carousel", "breadcrumbs", "tree_view", "timeline", "accordion", "data_table"] as const) {
   const rendered = render_node(example_node(kind, "complete"), { viewport: "round" });
   expect(frame_problems(rendered, { expect_text: true })).toEqual([]);
  }
 });
 it("should keep a card holding a table, a chart and a tab bar tidy", () => {
  const rendered = render_nodes([{ id: "card1", kind: "card", title: "Lab", children: [example_node("tabs", "minimal"), example_node("bar_chart", "minimal"), example_node("table", "minimal")] }] as unknown as Node[]);
  expect(frame_problems(rendered, { expect_text: true })).toEqual([]);
 });
});

/** Parse a lab screen the way the runtime reads content: restricted YAML, then the screen decoder with the registry. */
function parse_lab_yaml(text: string, file: string): unknown {
 const bytes = new TextEncoder().encode(text);
 const decoded = decode_screen(bytes, DEFAULT_LIMITS, file, { registry } as never);
 if (!decoded.ok) throw new Error(`decode failed: ${decoded.error.code}: ${decoded.error.message} ${JSON.stringify(decoded.error.details ?? {})}`);
 return required(read_restricted_yaml(bytes, DEFAULT_LIMITS, file));
}

describe("navigation and data batch: composed lab screens", () => {
 for (const file of LAB_SCREENS) {
  it(`should decode ${file} with the registry and render it cleanly at every theme and viewport`, async () => {
   const lab = Bun.file(new URL(`../../../../examples/component-lab/${file}`, import.meta.url));
   const text = await lab.text();
   const definition = parse_lab_yaml(text, file);
   const problems: string[] = [];
   for (const theme of THEME_NAMES) for (const viewport of Object.keys(VIEWPORTS)) {
    const driver = new Driver({ registry, theme: themes[theme] as never, viewport: VIEWPORTS[viewport] as never });
    const effects = driver.load(definition as never, file);
    if (!effects.some(e => e.kind === "render")) { problems.push(`[${theme}/${viewport}] load failed ${JSON.stringify(effects.map(e => (e.kind === "diagnostic" ? e.error : e.kind))).slice(0, 500)}`); continue; }
    const rendered = { frame: frame(effects), diagnostics: effects.flatMap(e => (e.kind === "diagnostic" ? [e.error] : [])), driver, effects };
    for (const problem of frame_problems(rendered, { expect_text: true })) problems.push(`[${theme}/${viewport}] ${problem}`);
    expect(rendered.frame.nodes.length).toBeLessThanOrEqual(512);
   }
   expect(problems).toEqual([]);
  }, 60000);
 }
 it("should cover every kind of the batch across the lab screens", async () => {
  const kinds = new Set<string>();
  for (const file of LAB_SCREENS) {
   const lab = Bun.file(new URL(`../../../../examples/component-lab/${file}`, import.meta.url));
   if (!(await lab.exists())) continue;
   for (const match of (await lab.text()).matchAll(/\bkind:\s*([a-z_]+)/gu)) kinds.add(match[1] as string);
  }
  expect(BATCH.filter(kind => !kinds.has(kind))).toEqual([]);
 });
});
