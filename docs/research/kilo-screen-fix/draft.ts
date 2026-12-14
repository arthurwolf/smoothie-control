import { mkdtemp, mkdir } from "node:fs/promises";
import { createHash } from "node:crypto";
import { dirname, resolve } from "node:path";
import { parseArgs, isDeepStrictEqual } from "node:util";
import type { MachineSnapshot, RenderFrame, RenderNode } from "@smoothie-control/contracts";
import { open_capture } from "../kilo-screen-review/capture-case";
import { read_case_source } from "../kilo-screen-review/case-source";
import type { MatrixCase } from "../kilo-screen-review/run-cases";
import { proposals } from "./recipes";
import { sample_routes } from "./sample";
import { report } from "./report";
import { connect } from "./gateway";

const project = resolve(import.meta.dir,"../../..");
const {values} = parseArgs({args:Bun.argv.slice(2),strict:true,options:{
    bundle:{type:"string"},chromium:{type:"string",default:"/snap/bin/chromium"},
    live:{type:"boolean"},limit:{type:"string",default:"10"},reuse:{type:"string"},
    seed:{type:"string"},route:{type:"string",multiple:true},
}});
const limit = Number(values.limit);
if (!values.bundle || !Number.isSafeInteger(limit) || limit < 1) throw Error("Supply --bundle capture.js and a positive --limit");
const bundle = resolve(values.bundle);
const hash = (data:Uint8Array|string):string=>createHash("sha256").update(data).digest("hex");
if (hash(await Bun.file(dirname(bundle)+"/engine.mjs").bytes()) !==
    hash(await Bun.file(project+"/packages/core/generated/engine.mjs").bytes())) throw Error("Engine mismatch");

const evidence = project+"/docs/panel-random-check/";
const machine:MachineSnapshot = await Bun.file(evidence+"fixture.json").json();
const sample:{route:string}[] = (await Bun.file(evidence+"sample.json").json()).sample;
if (values.seed!==undefined && (!values.seed.trim() || values.route)) throw Error("Use a nonempty seed or explicit routes");
const routes = values.seed ? await sample_routes(project,values.seed,limit) : (values.route ?? [3,1,26,24,17,14,12,21,4,22].map(i=>sample[i-1].route)).slice(0,limit);
const rules:Record<string,string> = await Bun.file(import.meta.dir+"/examples.json").json();
const instructions = await Bun.file(import.meta.dir+"/choose.txt").text();
const output = await mkdtemp("/tmp/smoothie-control-drafts-");
const emit = (event:object):void=>console.log(JSON.stringify(event));
emit({type:"start",output,total:routes.length,seed:values.seed,live:!!values.live});
const capture = await open_capture(project,bundle,values.chromium!);
const decide = values.live ? await connect().catch(async e=>{await capture.close();throw e}) : null;


/** Compare actual paint clips, including scroll boundaries. */
function fully_visible(n:RenderNode):boolean {
    const {bounds:b,clip:c} = n;
    return b.width>0 && b.height>0 && b.x>=c.x && b.y>=c.y &&
        b.x+b.width<=c.x+c.width && b.y+b.height<=c.y+c.height;
}

/** Count whole target rectangles. A newly readable sliver does not count. */
function complete_buttons(frame:RenderFrame):number {
    return frame.nodes.filter(n=>n.kind==="button" && !n.decoration && fully_visible(n)).length;
}

/** Physical key badges are decorations. Only compare actual button rectangles. */
function overlaps(frame:RenderFrame):Set<string> {
    const buttons=frame.nodes.filter(n=>!n.decoration && n.kind==="button" && fully_visible(n));
    const collisions=new Set<string>();
    for (const [i,a] of buttons.entries()) {
        for (const b of buttons.slice(i+1)) {
            const p=a.bounds, q=b.bounds;
            if (Math.min(p.x+p.width,q.x+q.width)-Math.max(p.x,q.x)>1 &&
                Math.min(p.y+p.height,q.y+q.height)-Math.max(p.y,q.y)>1) collisions.add(a.id+" / "+b.id);
        }
    }
    return collisions;
}

function check(a:RenderFrame,b:RenderFrame):string|undefined {
    const signature = (frame:RenderFrame)=>frame.nodes.filter(n=>!n.decoration)
        .map(n=>[n.id,n.kind,n.a11y,n.interaction,n.text,n.value]);
    if (a.focus_id!==b.focus_id || !isDeepStrictEqual(signature(a),signature(b))) return "content or focus changed";
    const old = overlaps(a);
    for (const pair of overlaps(b)) if (!old.has(pair)) return "new overlap "+pair;
    const nodes = new Map(b.nodes.map(n=>[n.id,n]));
    for (const n of a.nodes) {
        if (n.kind==="container" || n.decoration) continue;
        const next = nodes.get(n.id)!;
        if (n.kind==="button" && n.label_box && next.label_box &&
            fully_visible({...n,bounds:n.label_box}) && !fully_visible({...next,bounds:next.label_box})) return "lost caption "+n.id;
        if (!fully_visible(n)) continue;
        if (!fully_visible(next)) return "new clipping "+n.id;
        if (next.icon_stack && !n.icon_stack && next.bounds.height < 60) return "short stacked button "+n.id;
    }
}

/** Render both sizes locally. Keep full YAML out of the model request. */
async function run(source:string,index:number):Promise<void> {
    const parts = /^examples\/interface-sets\/([\w-]+)\/([\w-]+\.yaml)$/.exec(source);
    if (!parts) throw Error("Expected an interface-set screen path");
    const item:MatrixCase = {source,interface:parts[1],route:parts[2],parameters:{},title:parts[2],
        viewport:{width:480,height:480,shape:"rect",preset:"draft"}};
    const narrow = item.interface==="universal-small";
    const sizes = narrow ? [[319,320],[280,300]] : item.interface === "universal-large" ? [[800,480],[640,400]] : [[480,480],[360,320]];
    const resolved = await read_case_source(project,item);
    const dir = output+"/"+String(index+1).padStart(2,"0");
    await mkdir(dir);
    const options = [{recipe:"keep",source:resolved.source,changes:[]},...proposals(resolved.source,narrow)];
    const images = new Map<string,Buffer>();
    const originals:RenderFrame[] = [];
    const rejected:Record<string,string> = {};
    const counts:Record<string,number[]> = {};
    for (const option of options) {
        counts[option.recipe] = [];
        for (const [i,[width,height]] of sizes.entries()) {
            const render = await capture.capture({...item,viewport:{...item.viewport,width,height}},
                {machine,fixture:"synthetic-paused",source:option.source});
            const frame = render.frame!;
            counts[option.recipe].push(complete_buttons(frame));
            if (option.recipe==="keep") originals.push(frame);
            const issue = check(originals[i],frame);
            if (issue && option.recipe!=="keep") rejected[option.recipe] = issue+" at "+width;
            await Bun.write(dir+"/"+option.recipe+"-"+width+".png",render.png);
            if (!i) images.set(option.recipe,render.png);
        }
        if (option.recipe==="keep") continue;
        for (const [name,png] of images) {
            if (name!==option.recipe && images.get(option.recipe)!.equals(png)) rejected[option.recipe]="same primary image as "+name;
        }
        if (option.recipe==="compact" && counts.compact.every((count,i)=>count<=counts.keep[i])) {
            rejected.compact ??= "no extra complete target at either size";
        }
        if (rejected[option.recipe]) images.delete(option.recipe);
    }
    // Bound the image budget, always retaining the control and the best coverage gains.
    const gain = (name:string):number=>counts[name].reduce((n,value,i)=>n+value-counts.keep[i],0);
    const trials = [...images.keys()].filter(name=>name!=="keep").sort((a,b)=>gain(b)-gain(a));
    const deferred = trials.slice(3);
    for (const name of deferred) images.delete(name);
    const names = [...images.keys()];
    const facts = "\n<measurements>Fully visible button counts including footer. First number is pictured, second is the smaller check. "+
        sizes.map(size=>size.join("×")).join(" / ")+". "+names.map(n=>n+" "+counts[n].join("/")).join(", ")+".</measurements>";
    const prompt = instructions+"\n<examples>\n"+names.map(n=>n+" "+rules[n]).join("\n")+"\n</examples>"+facts;
    const key = hash(JSON.stringify([prompt,names,[...images.values()].map(hash)]));
    const local = output+"/"+key+".json";
    const previous = await Bun.file(local).exists() ? local : values.reuse && resolve(values.reuse,key+".json");
    const cached = previous && await Bun.file(previous).exists() ? await Bun.file(previous).json() : null;
    const answer = !decide || names.length===1 ? {choice:"keep",why:decide?"No passing alternative":"Offline preview"} :
        cached?.key===key && cached.route && names.includes(cached.choice) ? {...cached,reused:true} : await decide(prompt,images);
    const chosen = options.find(o=>o.recipe===answer.choice)!;
    if (!isDeepStrictEqual(await read_case_source(project,item),resolved)) throw Error("Stale source");
    await Bun.write(dir+"/draft.yaml",chosen.source);
    const result = {type:"result",index:index+1,source,target:resolved.resolved_route,parameters:resolved.parameters,
        sha256:hash(resolved.source),dir,sizes,counts,names,deferred,rejected,changes:chosen.changes,answer,key};
    await Bun.write(dir+"/result.json",JSON.stringify(result,null,2));
    if (answer.route) await Bun.write(output+"/"+key+".json",JSON.stringify({...answer,key}));
    emit(result);
}
let failures = 0;
try {
    for (const [index,route] of routes.entries()) {
        try { await run(route,index); }
        catch (error) { failures++; emit({type:"error",route,error:String(error),stack:(error as Error).stack}); }
    }
} finally { await capture.close(); }
await report(output);
emit({type:"summary",output,failures,total:routes.length});
if (failures) process.exitCode = 1;
