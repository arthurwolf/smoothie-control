/** Menu ancestry is independent of chronological Back. This ledger never guesses from directories. */
export class GestureNavigation {
 private parents=new Map<string,string>();
 private current_path?:string;
 private previous_path?:string;
 constructor(readonly home:string,private readonly capacity=256) {}
 clone():GestureNavigation {
  const copy=new GestureNavigation(this.home,this.capacity);
  copy.parents=new Map(this.parents);copy.current_path=this.current_path;copy.previous_path=this.previous_path;
  return copy;
 }
 /** Call only after navigation commits. Utility menus/help do not disturb the two-screen toggle. */
 commit(path:string,options:{parent?:string;utility?:boolean}={}):void {
  if(options.utility)return;
  const parent=options.parent;
  if(parent&&parent!==path&&path!==this.home){
   this.parents.set(path,parent);
   while(this.parents.size>this.capacity){const oldest=this.parents.keys().next().value;if(oldest!==undefined)this.parents.delete(oldest);}
  }
  if(path===this.current_path)return;
  this.previous_path=this.current_path;this.current_path=path;
 }
 previous():string|undefined {return this.previous_path;}
 parent(path:string,levels:number):string|undefined {
  if(!Number.isInteger(levels)||levels<1||levels>32)return undefined;
  const seen=new Set([path]);let target=path;
  for(let depth=0;depth<levels;depth++){
   const parent=this.parents.get(target);if(parent===undefined)return depth>0?target:undefined;
   if(seen.has(parent))return undefined;seen.add(parent);target=parent;
  }
  return target;
 }
 size():number {return this.parents.size;}
}
