import { DEFAULT_LIMITS, type NodeDefinition, type RenderNode } from "@smoothie-control/contracts";
import { describe, expect, test } from "bun:test";
import { decode_theme } from "../index.ts";
import { Driver, encode, frame, required, screen } from "./runtime_helpers.ts";

/** Default control padding (theme `insets`) and the engine's caption and icon boxes. */
const base = (await Bun.file(new URL("../../../../themes/light.yaml", import.meta.url)).text()).replace(/^insets:.*\n/m, "");
const theme = required(decode_theme(encode(`${base}
insets: {button_x: 12, button_y: 6}
`), DEFAULT_LIMITS));

function render(node: Record<string, unknown>): RenderNode {
  const driver = new Driver({ theme });
  const nodes = frame(driver.load(screen("insets", [{ id: "a", kind: "button", text: "Go", ...node }] as unknown as readonly NodeDefinition[]))).nodes;
  return nodes.find(candidate => candidate.id === "a")!;
}

describe("control insets", () => {
  test("a button without authored padding takes the theme padding", () => {
    const a = render({ layout: { height: 60 } });
    expect(a.label_box!.x - a.bounds.x).toBe(12);
    expect(a.label_box!.y - a.bounds.y).toBe(6);
  });
  test("an explicit zero padding wins", () => {
    const a = render({ layout: { height: 60, padding: 0 } });
    expect(a.label_box).toBeUndefined();
  });
  test("padding yields in a button too small for it", () => {
    const a = render({ layout: { height: 18 } });
    // The 16 px line of text keeps its room; only the 2 px left over are padding.
    expect(a.label_box!.height).toBe(16);
  });
  test("a left-aligned icon button preserves the theme minimum and reserves the proportional inset", () => {
    const a = render({ layout: { height: 60 }, text_align: "start", asset: "icons/stop.png" });
    expect(a.icon_box!.x - a.bounds.x).toBe(Math.max(12, Math.ceil(a.bounds.width * .055)));
    const fixed = render({ layout: { height: 60 }, text_align: "start", asset: "icons/stop.png", extensions: {"smoothie:button-fit":"fixed"} });
    expect(fixed.icon_box!.x - fixed.bounds.x).toBe(12);
    expect(a.label_box!.x).toBeGreaterThan(a.icon_box!.x + a.icon_box!.width);
  });
  test("an icon above its caption is centred in the button as one group", () => {
    const a = render({ layout: { width: 100, height: 90 }, icon_stack: true, asset: "icons/stop.png" });
    const top = a.icon_box!.y - a.bounds.y;
    const bottom = a.bounds.y + a.bounds.height - (a.label_box!.y + a.label_box!.height);
    expect(Math.abs(top - bottom)).toBeLessThanOrEqual(1);
  });
  test("tall centred buttons stack their icon whether or not the caption would fit beside it", () => {
    const short = render({ layout: { width: 100, height: 90 }, asset: "icons/stop.png" });
    expect(short.label_box!.y).toBeGreaterThan(short.icon_box!.y + short.icon_box!.height - 1);
    const bar = render({ layout: { width: 100, height: 30 }, asset: "icons/stop.png" });
    expect(bar.label_box!.x).toBeGreaterThan(bar.icon_box!.x);
  });
  test("a stacked caption that fits hugs its text, centred under the icon", () => {
    const a = render({ layout: { width: 100, height: 90 }, asset: "icons/stop.png" });
    const icon_centre = a.icon_box!.x + a.icon_box!.width / 2, label_centre = a.label_box!.x + a.label_box!.width / 2;
    expect(Math.abs(icon_centre - label_centre)).toBeLessThanOrEqual(1);
    expect(a.label_box!.width).toBeLessThan(60);
  });
});
