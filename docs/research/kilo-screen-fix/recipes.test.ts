import { expect, test } from "bun:test";
import { resolve } from "node:path";
import { isDeepStrictEqual } from "node:util";
import { proposals } from "./recipes";
import { sample_routes } from "./sample";
import { decode } from "./gateway";

const project = resolve(import.meta.dir,"../../..");
const read = (name:string):Promise<string>=>Bun.file(project+"/examples/interface-sets/"+name+".yaml").text();

test("a reply cannot introduce an operation, path or value",()=>{
    const reply = (content:string)=>decode({choices:[{message:{content}}]},["keep","room"]);
    for (const invalid of ["", "{}", '{"choice":"../screen","why":"x"}','{"choice":"tiles","why":"x"}']) {
        expect(()=>reply(invalid)).toThrow();
    }
    expect(reply('{"choice":"room","why":"clear","path":"bad"}')).toEqual({choice:"room",why:"clear"});
});

test("reversing the listed edits restores every original field including hidden roots and commands", async()=>{
    for (const name of ["cnc/heaters","cnc/fans","printer/spindles","lathe/workspace-guide","marlin/settings"]) {
        const source = await read(name);
        const options = proposals(source);
        expect(options.length).toBeGreaterThan(0);
        for (const option of options) {
            const restored = Bun.YAML.parse(option.source) as {root:object};
            const nodes = new Map<string,object>();
            function visit(node:object):void {
                nodes.set(Reflect.get(node,"id"),node);
                for (const child of Reflect.get(node,"children") ?? []) visit(child);
            }
            visit(restored.root);
            for (const change of option.changes) {
                expect(["layout.height","layout.gap","layout.justify","layout.padding","style.text_role","style.background","icon_stack","text_align"]).toContain(change.field);
                const node = nodes.get(change.id)!;
                const target = change.field.includes(".") ? Reflect.get(node,change.field.split(".")[0]) : node;
                const key = change.field.split(".").pop()!;
                expect(Reflect.get(target,key)).toBe(change.after);
                if (change.before === undefined) Reflect.deleteProperty(target,key);
                else Reflect.set(target,key,change.before);
            }
            expect(isDeepStrictEqual(restored,Bun.YAML.parse(source))).toBe(true);
        }
    }
});

test("no speculative changes to balanced configuration or the large cancellation control",async()=>{
    for (const name of ["marlin/configuration","universal-large/cancel-confirm"]) {
        expect(proposals(await read(name))).toHaveLength(0);
    }
});

test("a repeatable task draw skips metadata and duplicate names",async()=>{
    const draw=await sample_routes(project,"layout trial",10);
    expect(draw).toEqual(await sample_routes(project,"layout trial",10));
    expect(new Set(draw.map(path=>path.split("/").pop())).size).toBe(10);
    expect(draw.every(path=>!/(theme|interface|frame|package)\.yaml$/.test(path))).toBe(true);
});

test("narrow edits leave the default root intact and every recipe has an example",async()=>{
    const examples=await Bun.file(import.meta.dir+"/examples.json").json();
    const original=await read("universal-small/laser-focus");
    const options=proposals(original,true);
    expect(options.length).toBeGreaterThan(0);
    for(const option of options){
        expect(examples[option.recipe]).toBeTruthy();
        expect(option.changes.every(c=>c.root.startsWith("variants."))).toBe(true);
        expect(Bun.YAML.parse(option.source).root).toEqual(Bun.YAML.parse(original).root);
    }
});

test("number-like labels stay quoted and large draft documents fit the source limit", async()=>{
    for (const file of ["shared-screens/machine-v1/outputs/fan.yaml",
        "shared-screens/machine-v1/motion/motion-step-menu.yaml","interface-sets/lathe/zero-work-origin.yaml"]) {
        const source=await Bun.file(project+"/examples/"+file).text();
        const options=proposals(source);
        expect(options.length).toBeGreaterThan(0);
        for (const option of options) {
            expect(Buffer.byteLength(option.source)).toBeLessThan(262144);
            expect(JSON.parse(option.source)).toEqual(Bun.YAML.parse(option.source));
        }
    }
});
