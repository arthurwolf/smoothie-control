import { createHash } from "node:crypto";
import { basename, join } from "node:path";
import { readdir } from "node:fs/promises";
import { read_case_source } from "../kilo-screen-review/case-source";

/** Seeded ranking at the task level avoids oversampling names shared by many families.
 * Only resolve selected candidates. Skip repeated destinations, never failed renders. */
export async function sample_routes(project:string,seed:string,limit:number):Promise<string[]> {
    const rank = (value:string):string=>createHash("sha256").update(seed+"\n"+value).digest("hex");
    const sort = (items:string[]):string[]=>items.sort((a,b)=>rank(a).localeCompare(rank(b)));
    const root = "examples/interface-sets";
    const catalogue:{interfaces:{id:string}[]} = await Bun.file(join(project,root,"catalogue.json")).json();
    const groups = new Map<string,string[]>();
    for (const {id} of catalogue.interfaces) {
        const directory = join(root,id);
        for (const route of await readdir(join(project,directory))) {
            if (!/^[\w-]+\.yaml$/.test(route) || ["theme.yaml","frame.yaml","package.yaml","interface.yaml"].includes(route)) continue;
            const paths=groups.get(route) ?? [];
            paths.push(join(directory,route));
            groups.set(route,paths);
        }
    }
    const seen=new Set<string>(), result:string[]=[];
    for (const route of sort([...groups.keys()])) {
        for (const source of sort(groups.get(route)!)) {
            const family = basename(join(source,".."));
            const resolved = await read_case_source(project,{source,route,interface:family,title:route,parameters:{},
                viewport:{preset:"sample",width:480,height:480,shape:"rect"}});
            const target = resolved.resolved_route.startsWith("shared/") ? resolved.resolved_route : family+"/"+resolved.resolved_route;
            if (seen.has(target)) continue;
            result.push(source);
            seen.add(target);
            break;
        }
        if (result.length===limit) return result;
    }
    throw Error("Requested more distinct tasks than available");
}
