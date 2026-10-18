import type { InterfaceGraph } from '@smoothie-control/browser-platform';

export interface GraphPosition { readonly x:number; readonly y:number; }
/** Stable breadth-first columns keep cycles and disconnected screens visible. */
export function layout_interface_graph(graph:InterfaceGraph):Map<string,GraphPosition>{
 const depths=new Map<string,number>([[graph.entry_screen,0]]);
 const queue=[graph.entry_screen];
 for(let index=0;index<queue.length;index++){
  const path=queue[index]!;
  for(const edge of graph.edges){
   if(edge.from!==path||!edge.to||depths.has(edge.to))continue;
   depths.set(edge.to,depths.get(path)!+1);queue.push(edge.to);
  }
 }
 const disconnected_depth=Math.max(0,...depths.values())+1;
 const rows=new Map<number,number>();const positions=new Map<string,GraphPosition>();
 for(const node of graph.nodes){const depth=depths.get(node.path)??disconnected_depth;const row=rows.get(depth)??0;positions.set(node.path,{x:40+depth*310,y:40+row*116});rows.set(depth,row+1);}
 return positions;
}
