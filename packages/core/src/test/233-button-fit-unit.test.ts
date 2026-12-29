import { describe, expect, test } from "bun:test";
import { success, type NodeDefinition } from "@smoothie-control/contracts";
import { Driver, frame, screen } from "./runtime_helpers.ts";

/** Vary advances with the requested size to exercise the actual host callback. */
function buttons(height: number, fixed = false) {
    const driver = new Driver({measurement_port:{
        measure_asset: () => success({width:32, height:32}),
        measure_text: ({text, font_size = 16}) => success({
            width:text.length * font_size / 2, height:font_size * 1.25, baseline:font_size
        }),
    }});
    const rows = ["Temperature", "Fan", "Preset"].map((text,index) => ({
        id:"b"+index, kind:"button", text, asset:"icons/fan.png", style:{text_role:"button"},
        layout:{width:300, height, shrink:0}, text_align:"start",
        ...(index===2 ? {extensions:{"smoothie:font-size":17,"smoothie:icon-size":19}} : {}),
    })) as unknown as NodeDefinition[];
    const page = screen("fit", rows, fixed ? {extensions:{"smoothie:button-fit":"fixed"}} : {});
    const [a,b,c,...extra] = frame(driver.load(page)).nodes.filter(n=>n.kind==="button");
    if (!a || !b || !c || extra.length) throw new Error("Expected three rendered buttons");
    return [a,b,c] as const;
}

describe("page-wide icon button fitting", () => {
    test("shared font and icon, explicit sizes and unchanged hit boxes", () => {
        const [a,b,c] = buttons(70);
        expect(a.font_size).toBe(23);
        expect(b.font_size).toBe(a.font_size);
        expect(b.icon_box!.width).toBe(a.icon_box!.width);
        expect(c.font_size).toBe(17);
        expect(c.icon_box!.width).toBe(19);
        expect(a.label_box!.width).toBe(Math.ceil(11*23/2)+2);
        expect(a.label_box!.x).toBeGreaterThan(a.icon_box!.x+a.icon_box!.width);
        const fixed = buttons(70,true);
        expect(fixed[0].font_size).toBeUndefined();
        expect(fixed[2].font_size).toBe(17);
        expect(fixed.map(n=>n.bounds)).toEqual([a.bounds,b.bounds,c.bounds]);
    });
    test("more vertical room gets 90 percent, cramped buttons keep their baseline", () => {
        expect(buttons(100)[0].font_size).toBe(26);
        expect(buttons(24)[0].font_size).toBeUndefined();
    });
});

describe("page-wide text button fitting", () => {
    test("plain captions share the longest label's size without an icon gap", () => {
        const driver = new Driver({measurement_port:{
            measure_asset: () => success({width:32, height:32}),
            measure_text: ({text, font_size = 16}) => success({
                width:text.length * font_size / 2, height:font_size * 1.25, baseline:font_size
            }),
        }});
        const rows = ["−5%", "+5%", "Apply", "Reset"].map((text,index) => ({
            id:"p"+index, kind:"button", text, style:{text_role:"button"},
            layout:{width:index===2?200:72,height:56,shrink:0},
            ...(index===2 ? {asset:"icons/check.png"} : {}),
            ...(index===3 ? {extensions:{"smoothie:font-size":15}} : {}),
        })) as unknown as NodeDefinition[];
        const [minus,plus,apply,reset] = frame(driver.load(screen("mixed",rows))).nodes.filter(n=>n.kind==="button");
        if (!minus || !plus || !apply || !reset) throw new Error("Missing mixed button");
        expect(minus.font_size).toBeGreaterThan(16);
        expect(minus.font_size).toBe(plus.font_size);
        expect(minus.font_size).toBe(apply.font_size);
        expect(minus.icon_box).toBeUndefined();
        expect(apply.icon_box).toBeDefined();
        expect(reset.font_size).toBe(15);
        const plain = frame(new Driver().load(screen("plain",rows.slice(0,2)))).nodes;
        expect(plain.find(n=>n.id==="p0")?.font_size).toBeGreaterThan(16);
    });
});
