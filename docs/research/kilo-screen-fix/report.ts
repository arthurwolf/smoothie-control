import { readdir, realpath, writeFile } from "node:fs/promises";

interface Result {
    index:number;
    source:string;
    names:string[];
    deferred?:string[];
    sizes:[number,number][];
    rejected:Record<string,string>;
    answer:{choice:string;why:string;route?:string;reused?:boolean;usage?:{total_tokens?:number}};
}

const escape = Bun.escapeHTML;

/** Produce an offline review inside a fresh draft directory. No model HTML or paths. */
export async function report(directory:string):Promise<void> {
    if (!/^\/tmp\/smoothie-control-drafts-[\w-]+$/.test(directory) || await realpath(directory)!==directory) {
        throw Error("Expected an isolated draft directory");
    }
    const sections:string[] = [];
    let changed = 0, calls = 0, tokens = 0;
    for (const id of (await readdir(directory)).filter(x=>/^\d+$/.test(x)).sort((a,b)=>Number(a)-Number(b))) {
        const file = Bun.file(directory+"/"+id+"/result.json");
        if (!await file.exists()) continue;
        const row:Result = await file.json();
        const {choice,route,why,usage,reused} = row.answer;
        if (choice!=="keep") changed++;
        if (route && !reused) { calls++; tokens+=usage?.total_tokens ?? 0; }
        const label = route ? choice==="keep" ? "Model kept original" : "Proposed "+choice :
            row.names.length===1 ? "No passing alternative" : "Preview only";
        const pictures = (size:number,name:string,after:boolean):string=>{
            if (!/^[a-z]+$/.test(name) || !Number.isSafeInteger(size)) throw Error("Invalid image reference");
            const src = id+"/"+name+"-"+size+".png";
            const caption = after ? "After · "+(name==="keep"?"unchanged":name) : "Before";
            return '<figure><figcaption>'+caption+" · "+size+' px</figcaption><button aria-label="Enlarge '+caption+'"><img alt="'+caption+'" src="'+src+'"></button></figure>';
        };
        const pair = (width:number,name=choice)=>'<div class="pair">'+pictures(width,"keep",false)+pictures(width,name,true)+'</div>';
        const others = [...row.names,...row.deferred??[],...Object.keys(row.rejected)].filter(name=>name!==choice && name!=="keep");
        sections.push('<article><small>'+id+' / '+escape(row.source)+'</small><h2>'+escape(label)+'</h2><p>'+
            escape(why)+'</p>'+pair(row.sizes[0][0])+'<details><summary>Second size and other trials</summary>'+
            pair(row.sizes[1][0])+others.map(name=>'<p>'+escape(row.rejected[name] ?? (row.deferred?.includes(name)?"Outside image budget":"Not selected"))+'</p>'+
            row.sizes.map(([w])=>pair(w,name)).join("")).join("")+'</details><p><a href="'+id+
            '/draft.yaml">Draft YAML</a> · <a href="'+id+'/result.json">Decision and edits</a></p></article>');
    }
    const html = `<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Panel drafts</title><style>body{background:#101618;color:#ebf4f4;font:17px/1.5 system-ui;max-width:1080px;margin:auto;padding:3vw;overflow-wrap:anywhere}
article{border-top:1px solid #536167;padding:2rem 0}div{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;margin:12px 0}
figure{margin:0;display:grid;grid-template-rows:subgrid;grid-row:span 2}figure button{width:100%;border:0;background:none;padding:0;cursor:zoom-in}figure img{display:block;width:100%;height:auto}figcaption{align-self:end}
dialog{border:none;background:none;padding:0;cursor:zoom-out}dialog::backdrop{background:#070b0eef}dialog img{width:92vw;height:92dvh;object-fit:contain;display:block}summary,a,small,figcaption{color:#8fddc8}summary{cursor:pointer}h2{margin:.25rem 0} @media(max-width:680px){div{grid-template-columns:1fr}}</style>
<h1>Panel drafts</h1><p>${changed} suggested edits across ${sections.length} completed cases · ${calls} fresh decisions · ${tokens} reported tokens</p>
<p>Original on the left, selected draft on the right. On narrow screens the original comes first. Hover or focus After to highlight differences, or select Show boxes. Reasons come from the model or the local filter. Synthetic machine data. No changes applied.</p>
${sections.join("")}<dialog aria-label="Enlarged panel"><img alt=""></dialog>
<script>
const viewer=document.querySelector("dialog"), full=viewer.querySelector("img");
for(const button of document.querySelectorAll("figure button")){
 button.addEventListener("click",()=>{const image=button.querySelector("img");full.src=image.src;full.alt=image.alt;viewer.showModal()})
}
viewer.addEventListener("click",()=>viewer.close());
</script></html>`;
    const compare = Bun.spawn(["python3",import.meta.dir+"/../pixel_diff.py",directory],{
        stdin:new Blob([html]),stdout:"pipe",stderr:"inherit",
    });
    const page = await new Response(compare.stdout).text();
    if (await compare.exited !== 0) throw Error("Pixel comparison failed");
    await writeFile(directory+"/index.html",page,{flag:"wx"});
}

if (import.meta.main) await report(Bun.argv[2]);
