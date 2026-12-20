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

/** Keep all authored routes in the list while drawing one line per ordered screen pair. */
export function graph_connections(edges:InterfaceGraph['edges']):InterfaceGraph['edges'] {
 const groups=new Map<string,Array<InterfaceGraph['edges'][number]>>();
 for(const edge of edges){
  if(!edge.to)continue;
  const key=JSON.stringify([edge.from,edge.to]);
  const group=groups.get(key);
  if(group)group.push(edge);
  else groups.set(key,[edge]);
 }
 return Array.from(groups.values(),group=>{
  const first=group[0]!;
  if(group.length===1)return first;
  const labels=[...new Set(group.map(edge=>edge.label))];
  return {...first,label:labels.length===1?first.label:labels.length+' actions · '+labels.join(', '),
   conditions:group.every(edge=>edge.conditions.length)?[...new Set(group.flatMap(edge=>edge.conditions))]:[]};
 });
}

/** Place direct predecessors and successors on opposite sides of the selected screen.
 * A two-way neighbour appears once, on the side reached from the centre.
 */
export function layout_neighbours(graph:InterfaceGraph,center:string):Map<string,GraphPosition>{
 const incoming=new Set<string>();
 const outgoing=new Set<string>();
 for(const edge of graph.edges){
  if(!edge.to || edge.from===edge.to)continue;
  if(edge.to===center)incoming.add(edge.from);
  if(edge.from===center)outgoing.add(edge.to);
 }
 const left=graph.nodes.filter(node=>incoming.has(node.path) && !outgoing.has(node.path));
 const right=graph.nodes.filter(node=>outgoing.has(node.path));
 const middle=40+Math.max(0,left.length-1,right.length-1)*58;
 const x=left.length?380:40;
 const positions=new Map<string,GraphPosition>([[center,{x,y:middle}]]);
 for(const column of [left,right]){
  const top=middle-(column.length-1)*58;
  for(const [index,node] of column.entries()){
   positions.set(node.path,{x:x+(column===left?-340:340),y:top+index*116});
  }
 }
 return positions;
}
