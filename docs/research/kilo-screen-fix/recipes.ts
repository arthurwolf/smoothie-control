/** Only this module can translate a model choice to edits. No model-supplied values. */
import { isDeepStrictEqual } from "node:util";

interface Node {
    id: string;
    kind: string;
    children?: Node[];
    layout?: Record<string, unknown>;
    asset?: string;
    text?: string;
    style?: {text_role?:string; background?:string};
    bindings?: {text?:string};
    repeat?: unknown;
    events?: { activate?: {kind:string;intent?:{kind:string}}[] };
    text_align?: string;
    icon_stack?: boolean;
}

interface Change { root:string; id: string; field: string; before: unknown; after: unknown }
export interface Proposal { recipe: string; source: string; changes: Change[] }

function descendants(node: Node): Node[] {
    return [node, ...(node.children ?? []).flatMap(descendants)];
}

interface Screen {
    root: Node;
    variants?: {root:Node; max_width?:number; max_height?:number; shape?:string; when?:unknown}[];
}

/** Narrow drafts target a named authored root. The renderer still selects the actual
 * variant, so an inactive root yields identical pixels and is filtered out. */
export function proposals(source: string, narrow=false): Proposal[] {
    const original = Bun.YAML.parse(source) as Screen;
    const variant = narrow ? original.variants?.findIndex(v=>v.max_width===319 && !v.max_height &&
        v.shape!=="round" && !v.when) ?? -1 : -1;
    const options: Proposal[] = [];
    const recipes = ["room","moderate","tiles","compact","balance","readings","dense",
        "labels","context","rhythm","digits","targets","grouping","pairs"];
    for (const recipe of recipes) {
        const document = structuredClone(original);
        const root = variant<0 ? document.root : document.variants![variant].root;
        const body = descendants(root).filter(n=>n.layout?.overflow==="scroll").at(-1);
        if (!body) break;
        if (descendants(body).some(n=>n.events?.activate?.some(a=>a.intent?.kind==="job_cancel"))) return [];
        const changes: Change[] = [];
        function edit(node: Node, field: "height"|"gap"|"icon_stack"|"text_align"|"justify"|"padding"|"text_role"|"background", value: number|string|boolean): void {
            const layout = ["height","gap","padding","justify"].includes(field);
            const style = field==="text_role" || field==="background";
            const target = layout ? node.layout : style ? node.style : node;
            if (!target) return;
            const before: unknown = Reflect.get(target, field);
            if (before === value) return;
            changes.push({root:variant<0?"root":"variants."+variant+".root", id:node.id, field:(layout ? "layout." : style ? "style." : "")+field, before, after:value});
            Reflect.set(target,field,value);
        }
        const nodes = descendants(body);
        const links = nodes.filter(n => n.kind === "button" && n.events?.activate?.length === 1 &&
            n.events.activate[0].kind === "navigate");
        if (recipe === "tiles" && links.length <= 8) {
            for (const link of links) {
                if (!link.asset || link.layout?.height || link.repeat) continue;
                edit(link,"text_align","center");
                edit(link,"icon_stack",true);
            }
        }
        if (recipe === "room" || recipe === "moderate") {
            for (const n of nodes) {
                if (!n.repeat) continue;
                for (const child of descendants(n)) {
                    if (child.kind === "button" && child.layout?.height === 48) edit(child,"height",recipe === "room" ? 76 : 56);
                }
                const parent = nodes.find(p => p.children?.includes(n));
                if (recipe === "room" && parent?.layout?.gap === 6) edit(parent,"gap",12);
            }
        }
        if (recipe === "compact" && nodes.length >= 8 && body.layout?.gap === 12) edit(body,"gap",6);
        if (recipe === "balance" && links.length >= 3 && links.length <= 6) {
            for (const link of links) if (link.layout?.height === 48) edit(link,"height",64);
        }
        const rows = body.children ?? [];
        const buttons = nodes.filter(n=>n.kind==="button");
        const readings = nodes.filter(n=>n.kind==="container" && n.children?.length===2 &&
            n.children.every(c=>c.kind==="text") && n.children[1].bindings?.text);
        if (recipe==="readings") {
            for (const card of readings) for (const line of card.children!) edit(line,"text_align","center");
        }
        if (recipe==="dense" && nodes.length>=10) {
            for (const card of readings) {
                if (Number(card.layout?.padding)>5) edit(card,"padding",5);
                if (Number(card.layout?.gap)>3) edit(card,"gap",3);
            }
            for (const row of nodes) {
                if (row.children && row.layout?.direction!=="row" && Number(row.layout?.gap)>=8) edit(row,"gap",6);
            }
        }
        if (recipe==="labels") {
            for (const n of buttons) {
                const role = n.style?.text_role;
                if (role==="tiny_button" || role==="label") edit(n,"text_role","button");
                else if (role==="button" && !n.icon_stack && (n.text?.length ?? 99)<=18) edit(n,"text_role","compact_title");
            }
        }
        if (recipe==="context") {
            for (const n of rows) {
                if (n.kind!=="text" || !n.text) continue;
                if (n.style?.text_role==="caption") edit(n,"text_role","body");
                else if (n.style?.text_role==="body" && n.text.length<46) edit(n,"text_role","section");
            }
        }
        if (recipe==="rhythm" && links.length<=6) {
            for (const link of links) if (link.text_align==="start" && !link.repeat) edit(link,"text_align","center");
        }
        if (recipe==="digits") {
            for (const button of buttons) {
                if (!button.asset && button.text && /[0-9]/.test(button.text) && button.text.length<=10 &&
                    button.style?.text_role==="button") edit(button,"text_role","section");
            }
        }
        if (recipe==="targets") {
            for (const button of buttons) {
                const h=button.layout?.height;
                if (typeof h==="number" && h>=24 && h<44 && !button.layout?.grow) edit(button,"height",44);
            }
        }
        if (recipe==="grouping" && rows.length<=5 && rows.some(n=>n.kind==="text") &&
            rows.every(n=>n.kind==="text" || n.kind==="button" || n.layout?.direction==="row") &&
            buttons.length<=6 && !buttons.some(n=>n.style?.background?.includes("danger"))) {
            edit(body,"justify","center");
        }
        if (recipe==="pairs") {
            for (const card of readings) {
                if (card.style?.background==="transparent" && card.layout?.padding) edit(card,"background","surface");
            }
        }
        if (!changes.length) continue;
        // Same subset as long_bar.compact_screen_json. Plain YAML strings starting
        // with a number can be rejected as decimals by the embedded reader.
        const yaml = JSON.stringify(document)+"\n";
        if (!isDeepStrictEqual(Bun.YAML.parse(yaml), document)) throw Error("Lossy YAML serialization");
        options.push({recipe,source:yaml,changes});
    }
    return options;
}
