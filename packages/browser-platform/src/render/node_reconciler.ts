import type { RenderNode } from '@smoothie-control/contracts';
export interface NodeResource {
 readonly kind:RenderNode['kind'];readonly element:HTMLElement;
 current?:RenderNode;
 seen?:number;
 painted_ratio?:number;
 painted_scope?:string;
 painted_asset_version?:number;
 hint_url?:string;
 generation:number;draw_generation:number;release_draw_assets:()=>void;
 asset_key?:string;image?:HTMLElement;release_assets:()=>void;
}
/** Stable ID/kind reconciliation releases replaced resources before detaching elements. */
export class NodeReconciler {
 readonly nodes=new Map<string,NodeResource>();
 // Only decoration layers need a second pass after the controls are painted.
 readonly decorations=new Map<string,RenderNode>();
 private pass=0;
 constructor(private readonly document:Document,private readonly report:(error:unknown)=>void=()=>undefined){}
 private retire(resource:NodeResource):void{
  resource.generation++;resource.draw_generation++;
  for(const release of [resource.release_assets,resource.release_draw_assets,()=>resource.element.remove()]){
   try{release();}catch(error){this.report(error);}
  }
 }
 reconcile(frame_nodes:readonly RenderNode[],surface:HTMLElement):void{
  // Count each surviving resource once. Avoid a temporary id array and Set
  // and skip the cleanup walk entirely for ordinary focus updates.
  this.decorations.clear();
  const pass=++this.pass;
  let retained=0;
  for(const node of frame_nodes){
   if(node.decoration)this.decorations.set(node.id,node);
   const resource=this.nodes.get(node.id);
   if(resource&&resource.seen!==pass){resource.seen=pass;++retained;}
  }
  if(retained!==this.nodes.size){
   for(const [id,resource]of this.nodes){if(resource.seen===pass)continue;this.nodes.delete(id);this.retire(resource);}
  }
  for(const [index,node]of frame_nodes.entries()){
   let resource=this.nodes.get(node.id);
   if(resource?.kind!==node.kind){
    if(resource){this.nodes.delete(node.id);this.retire(resource);}
    resource=this.create(node);this.nodes.set(node.id,resource);
   }
   if(node.kind==='text_input'){
    const field=resource.element as HTMLInputElement;
    const type=node.secret?'password':'text';
    if(field.type!==type)field.type=type;
   }
   const positioned=surface.children.item(index);
   // Moving an already positioned focused input can blur it in some engines.
   if(positioned!==resource.element)surface.insertBefore(resource.element,positioned);
  }
 }
 private create(node:RenderNode):NodeResource{
  const tag=node.kind==='button'||node.kind==='toggle'?'button':node.kind==='text_input'||node.kind==='number_input'?'input':node.kind==='canvas'||node.kind==='svg'?'canvas':node.kind==='image'?'img':'div';
  const element=this.document.createElement(tag);element.dataset.nodeId=node.id;
  if(tag==='button')(element as HTMLButtonElement).type='button';
  if(tag==='input')(element as HTMLInputElement).type=node.kind==='number_input'?'number':node.secret?'password':'text';
  return {kind:node.kind,element,generation:0,draw_generation:0,release_draw_assets:()=>undefined,release_assets:()=>undefined};
 }
 dispose():void{const resources=[...this.nodes.values()];this.nodes.clear();this.decorations.clear();for(const resource of resources)this.retire(resource);}
}
