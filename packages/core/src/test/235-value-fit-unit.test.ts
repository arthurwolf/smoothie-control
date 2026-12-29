import {describe, expect, it} from "bun:test";
import {success} from "@smoothie-control/contracts";
import {Driver, frame, screen} from "./runtime_helpers.ts";

describe("numeric readouts", () => {
 it("should centre and fit numbers without resizing the field or centring ordinary text", () => {
  const driver = new Driver({measurement_port:{
   measure_asset: () => success({width:32, height:32}),
   measure_text: ({text, font_size = 16}) => success({
    width:text.length * font_size / 2, height:font_size * 1.25, baseline:font_size
   }),
  }});
  const layout = {width:180, height:90, shrink:0};
  const page = screen("values", [
   {id:"flow", kind:"number_input", value:100, layout},
   {id:"offset", kind:"number_input", value:-123.456, layout},
   {id:"name", kind:"text_input", value:"part", layout},
  ]);
  const nodes = frame(driver.load(page)).nodes;
  const flow = nodes.find(n=>n.id==="flow")!;
  const offset = nodes.find(n=>n.id==="offset")!;
  expect(flow.text_align).toBe("center");
  expect(flow.font_size).toBeGreaterThan(30);
  expect(offset.font_size).toBeLessThan(flow.font_size!);
  expect(offset.bounds.width).toBe(flow.bounds.width);
  expect(nodes.find(n=>n.id==="name")?.text_align).not.toBe("center");
 });
});

describe("signed adjustments", () => {
 it("should put the amount before an inline sign and keep the sign in the accessible name", () => {
  const driver = new Driver({measurement_port:{
   measure_asset: () => success({width:24, height:24}),
   measure_text: ({text, font_size = 16}) => success({
    width:text.length * font_size / 2, height:font_size * 1.25, baseline:font_size
   }),
  }});
  const page = screen("steps", [{
   id:"step", kind:"button", text:"5%", asset:"icons/square-rounded-plus.png",
   layout:{width:180, height:36, shrink:0}, extensions:{"smoothie:step-sign":"+"},
  }]);
  const step = frame(driver.load(page)).nodes.find(n=>n.id==="step")!;
  expect(step.a11y.label).toBe("+ 5%");
  expect(step.label_box!.x + step.label_box!.width).toBeLessThan(step.icon_box!.x);
 });
});
