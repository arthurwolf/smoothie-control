import { describe, expect, it } from "bun:test";
import { decode_nodes, find_node, render_nodes } from "./components_helpers.ts";

const row = (max: number) => ({ kind: "container", id: "list", layout: { direction: "column" }, children: [
 { kind: "text", id: "row", text: "x", repeat: { items: "screen.fans", max }, bindings: { text: "concat(text($index), \":\", $item.id)" } },
] });
const render = (count: number, max = 8) => render_nodes([row(max)], { state_defaults: { fans: Array.from({ length: count }, (_, i) => ({ id: `fan${i}` })) } });
const shown = (count: number, max?: number) => render(count, max).frame.nodes.filter(node => node.id.startsWith("row_"));

describe("repeat", () => {
 it("should show one copy per list item, from none to the maximum", () => {
  for (const [count, expected] of [[0, 0], [1, 1], [3, 3], [32, 32], [40, 32]] as const) expect(shown(count, 32).length).toBe(expected);
 });
 it("should substitute the item path and index in each copy", () => {
  expect((find_node(render(3), "row_2") as { text?: string }).text).toBe("2:fan2");
 });
 it("should reject a missing items path or an out of range maximum", () => {
  for (const repeat of [{ max: 3 }, { items: "screen.fans", max: 0 }, { items: "screen.fans", max: 33 }])
   expect(decode_nodes([{ kind: "container", id: "a", children: [{ kind: "text", id: "t", text: "x", repeat }] }]).ok).toBe(false);
 });
});
