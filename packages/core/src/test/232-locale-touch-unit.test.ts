import { DEFAULT_LIMITS, type NodeDefinition } from "@smoothie-control/contracts";
import { describe, expect, test } from "bun:test";
import { decode_locale, decode_theme } from "../index.ts";
import { Driver, encode, frame, required, screen } from "./runtime_helpers.ts";

/** Right-to-left mirroring, translation and the physical touch target. */
const theme = required(decode_theme(encode(await Bun.file(new URL("../../../../themes/light.yaml", import.meta.url)).text()), DEFAULT_LIMITS));
const row = [{ id: "row", kind: "container", layout: { direction: "row", gap: 8 }, children: [{ id: "a", kind: "button", text: "Stop", layout: { width: 80, height: 30 } }, { id: "b", kind: "button", text: "Go", layout: { width: 80, height: 30 } }] }] as unknown as readonly NodeDefinition[];

function nodes(options: Record<string, unknown>) {
  const driver = new Driver({ theme, ...options } as never);
  return Object.fromEntries(frame(driver.load(screen("locale", row))).nodes.map(node => [node.id, node]));
}

describe("locale and physical size", () => {
  test("a catalogue translates and a missing string stays English", () => {
    const out = nodes({ locale: { strings: { Stop: "Stoooooop" } } });
    expect(out.a!.text).toBe("Stoooooop");
    expect(out.b!.text).toBe("Go");
  });
  test("a longer translation never widens a button beyond its authored label", () => {
    const auto = [{ id: "row", kind: "container", layout: { direction: "row", align: "start" }, children: [{ id: "a", kind: "button", text: "Stop" }] }] as unknown as readonly NodeDefinition[];
    const width = (options: Record<string, unknown>) => frame(new Driver({ theme, ...options } as never).load(screen("locale", auto))).nodes.find(node => node.id === "a")!.bounds.width;
    expect(width({ locale: { strings: { Stop: "Notfallabschaltungseinrichtung" } } })).toBe(width({}));
  });
  test("right to left mirrors every rectangle", () => {
    const plain = nodes({});
    const mirrored = nodes({ locale: { direction: "rtl", strings: {} } });
    for (const id of ["a", "b"]) expect(mirrored[id]!.bounds.width).toBe(plain[id]!.bounds.width);
    expect(mirrored.a!.bounds.x).toBeGreaterThan(mirrored.b!.bounds.x);
    expect(plain.a!.bounds.x).toBeLessThan(plain.b!.bounds.x);
    expect(mirrored.a!.bounds.x - mirrored.b!.bounds.x).toBe(plain.b!.bounds.x - plain.a!.bounds.x);
  });
  test("an unknown density keeps authored sizes; a known one grows to 7 mm", () => {
    expect(nodes({}).a!.bounds.height).toBe(30);
    expect(nodes({ viewport: { width: 800, height: 480, scale: 1, shape: "rect", density: 1, pixels_per_mm: 7.35, orientation: "landscape", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } }).a!.bounds.height).toBeGreaterThanOrEqual(51);
  });
});

test("the shipped test catalogues decode and say they are test data", async () => {
  for (const name of ["long-words", "right-to-left"]) {
    const source = await Bun.file(new URL(`../../../../examples/i18n/${name}.test.yaml`, import.meta.url)).text();
    expect(source).toContain("test_data: true");
    expect(required(decode_locale(encode(source), DEFAULT_LIMITS)).strings.Stop).toBeDefined();
  }
});
