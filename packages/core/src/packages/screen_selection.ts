import {failure,success,type ContentPath,type Result,type ScreenFileEntry,type ScreenFileSet,type Viewport} from "@smoothie-control/contracts";
/** Authored extent of a candidate: rect `[w,h]`, round `[d,d]`. */
function authored_extent(entry:ScreenFileEntry):readonly [number,number]{return entry.shape==="round"?[entry.size[0],entry.size[0]]:entry.shape==="rect"?[entry.size[0],entry.size[1]]:[0,0];}
/** Exact integer area: BigInt keeps `w*h` exact for any manifest-admitted size. */
function area(extent:readonly [number,number]):bigint{return BigInt(extent[0])*BigInt(extent[1]);}
/**
 * per-size-screens-v0.1 section 3. Same-shape candidates only (fallback only when none exist); among those that fit
 * (authored size not larger than the viewport in every dimension) the largest area wins, otherwise the smallest same-shape
 * area; area ties prefer the smaller |w/h - viewport w/h|, then manifest order. Never scales; the flex engine reflows.
 */
export function select_screen_file(candidates:readonly ScreenFileEntry[],viewport:Pick<Viewport,"shape"|"width"|"height">):Result<ContentPath>{
 const same=candidates.filter(c=>c.fallback!==true&&c.shape===viewport.shape);
 if(!same.length){const fallback=candidates.find(c=>c.fallback===true);return fallback?success(fallback.path):failure("missing_file","No screen file matches the viewport shape and no fallback exists");}
 const extent:readonly [number,number]=viewport.shape==="round"?[Math.min(viewport.width,viewport.height),Math.min(viewport.width,viewport.height)]:[viewport.width,viewport.height];
 const ratio=viewport.shape==="round"?1:viewport.width/viewport.height;
 const fits=same.filter(c=>{const e=authored_extent(c);return e[0]<=extent[0]&&e[1]<=extent[1];});
 const pool=fits.length?fits:same,prefer_large=fits.length>0;
 let best=pool[0]!,best_area=area(authored_extent(best)),best_aspect=Math.abs(authored_extent(best)[0]/authored_extent(best)[1]-ratio);
 for(const c of pool.slice(1)){
  const e=authored_extent(c),a=area(e),aspect=Math.abs(e[0]/e[1]-ratio);
  if(a===best_area?aspect<best_aspect:prefer_large?a>best_area:a<best_area){best=c;best_area=a;best_aspect=aspect;}
 }
 return success(best.path);
}
/** The file a host or validator reads when it needs one representative document of a logical screen: the fallback, else the first candidate. */
export function representative_screen_file(set:ScreenFileSet):ContentPath{return (set.files.find(f=>f.fallback===true)??set.files[0]!).path;}
/** Resolve a logical navigation target. A target without a `screens` entry is its own single fallback file. */
export function resolve_screen_target(screens:readonly ScreenFileSet[]|undefined,target:ContentPath,viewport:Pick<Viewport,"shape"|"width"|"height">):Result<ContentPath>{
 const set=screens?.find(s=>s.logical===target);
 return set?select_screen_file(set.files,viewport):success(target);
}
/** Every sized or fallback candidate path declared by `screens`. */
export function screen_candidate_paths(screens:readonly ScreenFileSet[]|undefined):Set<ContentPath>{const out=new Set<ContentPath>();for(const s of screens??[])for(const f of s.files)out.add(f.path);return out;}
/** Logical screen set per section 2: every `logical` plus every decoded screen path that no entry claims as a candidate file. */
export function logical_screen_paths(screens:readonly ScreenFileSet[]|undefined,decoded_paths:Iterable<ContentPath>):Set<ContentPath>{const claimed=screen_candidate_paths(screens),out=new Set<ContentPath>((screens??[]).map(s=>s.logical));for(const p of decoded_paths)if(!claimed.has(p))out.add(p);return out;}
