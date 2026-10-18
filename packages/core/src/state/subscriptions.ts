import type {BindingExpression} from "@smoothie-control/contracts";
/** Static lookup dependencies; arbitrary dynamic property expansion is impossible. */
export function dependencies(expression:BindingExpression):readonly string[]{const out=new Set<string>();const walk=(e:BindingExpression):void=>{if(e.kind==="lookup"){if(e.path[0]!=="theme"&&e.path[0]!=="pointer"&&e.path[0]!=="component")out.add(e.path.join("."));}else if(e.kind==="ternary"){walk(e.condition);walk(e.then);walk(e.otherwise);}else if(e.kind==="call"){for(const a of e.args)walk(a);}else if(e.kind==="binary"){walk(e.left);walk(e.right);}else if(e.kind==="unary")walk(e.operand);else if(e.kind==="member")walk(e.object);else if(e.kind==="format")walk(e.value);};walk(expression);return [...out];}
/** Per-screen subscription index, bounded by normalized node/binding budgets. */
export class Subscriptions {
 private readonly by_path=new Map<string,Set<string>>();
 add(id:string,expression:BindingExpression):void{for(const path of dependencies(expression)){const set=this.by_path.get(path)??new Set<string>();set.add(id);this.by_path.set(path,set);}}
 affected(paths:readonly string[]):ReadonlySet<string>{const ids=new Set<string>();for(const [dependency,subscribers] of this.by_path)if(paths.some(p=>dependency===p||dependency.startsWith(`${p}.`)||p.startsWith(`${dependency}.`)))for(const id of subscribers)ids.add(id);return ids;}
 clear():void{this.by_path.clear();}
}
