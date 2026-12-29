/** Freeze only owned copies of plain data that subscribers may retain. */
export function freeze_snapshot<T>(value:T):T{
 if(value&&typeof value==='object'&&!Object.isFrozen(value)){
  Object.freeze(value);
  for(const item of Object.values(value))freeze_snapshot(item);
 }
 return value;
}
