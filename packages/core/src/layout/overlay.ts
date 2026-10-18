import type {NodeDefinition} from "@smoothie-control/contracts";
/**
 * components-v0.1 section 7: `layout.overlay` nodes attach to the screen root. They are lifted out of the tree (in
 * pre-order, nested overlays after the overlays that contain them), then laid out against the safe area and painted
 * last. Nodes without overlay descendants keep their identity.
 */
export function split_overlays(root:NodeDefinition):{readonly root:NodeDefinition;readonly overlays:readonly NodeDefinition[]}{
 const overlays:NodeDefinition[]=[];
 const strip=(node:NodeDefinition):NodeDefinition=>{
  if(!node.children?.length)return node;let changed=false;const kept:NodeDefinition[]=[];
  for(const child of node.children){if(child.layout?.overlay===true){overlays.push(child);changed=true;continue;}const stripped=strip(child);if(stripped!==child)changed=true;kept.push(stripped);}
  return changed?{...node,children:kept}:node;
 };
 const stripped_root=strip(root);
 for(let i=0;i<overlays.length;i++)overlays[i]=strip(overlays[i] as NodeDefinition);
 return {root:stripped_root,overlays:overlays.map((o,index)=>({o,index})).sort((a,b)=>(a.o.layout?.z??0)-(b.o.layout?.z??0)||a.index-b.index).map(x=>x.o)};
}
