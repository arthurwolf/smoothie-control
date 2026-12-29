// Ours
import type { RoundLayout, Viewport } from "@smoothie-control/contracts";
import { DISPLAY_PRESETS } from "../../../browser-platform/src/display_presets";
import { config } from "./runtime_helpers";

const round_modes: readonly RoundLayout[] = [
 {kind:"chord"}, {kind:"safe_square"},
 {kind:"fractal",depth:1}, {kind:"fractal",depth:2},
 {kind:"fractal",depth:3}, {kind:"fractal",depth:4},
];

/** Use the product presets and exercise all six engine layouts on round displays. */
export const operator_displays = DISPLAY_PRESETS.flatMap(({id,width,height,shape}) => {
 const display: Viewport = {...config().viewport,width,height,shape,orientation:height > width ? "portrait" : "landscape"};
 if (shape !== "round") return [{id,display}];
 return round_modes.map(layout => ({
  id: id + "-" + layout.kind + (layout.kind === "fractal" ? "-" + layout.depth : ""),
  display: {...display,round_layout:layout} as Viewport,
 }));
});
