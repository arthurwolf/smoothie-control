import {failure,success,type ContentPath,type Result} from "@smoothie-control/contracts";
import {is_scalar_text,utf8_size} from "./limits.ts";
/** Package-root path validation; percent escapes remain literal. */
export function normalize_content_path(path:string):Result<ContentPath>{
 if(!is_scalar_text(path)||!path||utf8_size(path)>1024||/[\\\u0000-\u001f\u007f:?#]/u.test(path)||path.startsWith("/")||path.split("/").some(s=>!s||s==="."||s===".."))return failure("invalid_path","Expected a normalized package-root-relative path",{path});
 return success(path);
}
/** Conservative portable collision check; adapters also check filesystem aliases. */
export function validate_path_inventory(paths:readonly string[]):Result<void>{const seen=new Set<string>();for(const path of paths){const p=normalize_content_path(path);if(!p.ok)return p;const folded=path.replace(/[A-Z]/g,c=>c.toLowerCase());if(seen.has(folded))return failure("path_collision","Duplicate or ASCII case-colliding path",{path});seen.add(folded);}return success(undefined);}
