// Ours
import { DEFAULT_LIMITS, type NodeDefinition } from "@smoothie-control/contracts";
import { describe, expect, test } from "bun:test";
import { decode_theme } from "../index.ts";
import { Driver, config, encode, frame, required, screen } from "./runtime_helpers.ts";

/** Theme size classes: token overrides, spacing token names and short labels. */
const base = await Bun.file(new URL("../../../../themes/light.yaml", import.meta.url)).text();
const sized = required(decode_theme(encode(`${base}
size_classes:
  - max_width: 400
    spacing: {gutter: 3}
    short_labels: true
  - min_width: 401
    spacing: {gutter: 11}
`), DEFAULT_LIMITS));
const children = [
  { id: "a", kind: "button", text: "Absolute move", short_text: "Move" },
  { id: "b", kind: "button", text: "Stop" },
] as unknown as readonly NodeDefinition[];

function render(width: number) {
  const driver = new Driver({ theme: sized, viewport: { ...config().viewport, width } });
  const definition = screen("sized", children);
  const root = { ...definition.root, layout: { direction: "column", gap: "gutter" } } as unknown as NodeDefinition;
  const nodes = frame(driver.load({ ...definition, root })).nodes;
  return { a: nodes.find(node => node.id === "a")!, b: nodes.find(node => node.id === "b")! };
}

describe("theme size classes", () => {
  test("a narrow viewport uses the first matching spacing and the short label", () => {
    const { a, b } = render(320);
    expect(b.bounds.y - (a.bounds.y + a.bounds.height)).toBe(3);
    expect(a.text).toBe("Move");
  });
  test("a wide viewport uses its own spacing and the full label", () => {
    const { a, b } = render(480);
    expect(b.bounds.y - (a.bounds.y + a.bounds.height)).toBe(11);
    expect(a.text).toBe("Absolute move");
  });
});
