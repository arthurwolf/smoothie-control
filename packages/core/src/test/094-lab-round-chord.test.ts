// Every component-lab screen on a round display with the default exact-chord layout (no `round_layout`), in every theme, with a connected
// machine: the screens must load and tick without a single diagnostic. A widget at the narrow edge of the circle gets a very small width;
// draw expressions such as `w - 20` must clamp instead of producing an invalid negative size.
import { describe, expect, it } from "bun:test";
import { readdirSync, readFileSync } from "node:fs";
import { SNAPSHOT } from "../../../../native/core/qualification/component_snapshot.ts";
import { THEME_NAMES, registry, themes } from "./components_helpers.ts";
import { Driver } from "./runtime_helpers.ts";

const LAB = new URL("../../../../examples/component-lab/", import.meta.url).pathname;
const CHORD = { width: 466, height: 466, scale: 1, shape: "round", density: 1, orientation: "portrait", safe_insets: { top: 0, right: 0, bottom: 0, left: 0 } } as const;

describe("component lab on the default round layout", () => {
 for (const file of readdirSync(LAB).filter(name => name.endsWith(".yaml"))) for (const theme of THEME_NAMES) {
  it(`should show ${file} in ${theme} without diagnostics`, () => {
   const driver = new Driver({ registry, theme: themes[theme] as never, viewport: CHORD as never });
   const diagnostics: string[] = [];
   const collect = (effects: readonly { kind: string; error?: { message: string } }[]) => { for (const effect of effects) if (effect.kind === "diagnostic") diagnostics.push(effect.error?.message ?? ""); };
   collect(driver.load(Bun.YAML.parse(readFileSync(LAB + file, "utf8")) as never) as never);
   collect(driver.send({ kind: "machine_snapshot", snapshot: SNAPSHOT } as never) as never);
   for (let tick = 0; tick < 3; tick++) collect(driver.send({ kind: "tick" } as never) as never);
   expect(diagnostics).toEqual([]);
  }, 60000);
 }
});
