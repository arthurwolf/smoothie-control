import { expect, it } from 'bun:test';
import { DEFAULT_LIMITS } from '@smoothie-control/contracts';
import { customize_screen_yaml } from '../content/screen_customization';
import { read_restricted_yaml } from '../content/yaml_reader';

const source=`# Keep this header
schema_version: "0.1"
id: edit-fixture
title: "Original title"
root:
  id: root
  kind: container
  children:
    - id: first
      kind: button
      text: "Première" # keep first comment
    - id: amount
      kind: number_input
      value: 10
      step: 1 # operator preference
    - id: last
      kind: button
      text: Last
extensions:
  example:opaque: "preserved"
`;
const bytes=(s:string)=>new TextEncoder().encode(s);
const edit=(base:string,current:string,change:{kind:'increment';step:number}|{kind:'reorder';ids:string[]},node_id=change.kind==='increment'?'amount':'root')=>customize_screen_yaml({base:bytes(base),current:bytes(current),customization:{screen_id:'edit-fixture',node_id,change},limits:DEFAULT_LIMITS});
it('changes only the increment scalar and preserves current unrelated edits and comments',()=>{
 const current=source.replace('Original title','Concurrent title');const result=edit(source,current,{kind:'increment',step:0.1});
 expect(result.ok).toBe(true);if(!result.ok)return;
 expect(new TextDecoder().decode(result.value.bytes)).toBe(current.replace('step: 1 #','step: 0.1 #'));
 expect(result.value.changed).toBe(true);
});
it('reorders complete authored blocks, preserving unicode, comments and unrelated sections',()=>{
 const result=edit(source,source,{kind:'reorder',ids:['last','first','amount']});expect(result.ok).toBe(true);if(!result.ok)return;
 const text=new TextDecoder().decode(result.value.bytes);
 expect(text.indexOf('- id: last')).toBeLessThan(text.indexOf('- id: first'));
 expect(text.indexOf('- id: first')).toBeLessThan(text.indexOf('- id: amount'));
 expect(text).toContain('text: "Première" # keep first comment');expect(text).toContain('example:opaque: "preserved"');
 expect(text.replace(/    - id: last\n      kind: button\n      text: Last\n/,'' )).toBe(source.replace(/    - id: last\n      kind: button\n      text: Last\n/,''));
});
it('rejects conflicting target edits and invalid permutations without producing bytes',()=>{
 const conflict=edit(source,source.replace('step: 1 #','step: 2 #'),{kind:'increment',step:0.1});expect(conflict.ok).toBe(false);if(!conflict.ok)expect(conflict.error.code).toBe('edit_conflict');
 expect(edit(source,source,{kind:'reorder',ids:['first','first','last']}).ok).toBe(false);
 expect(edit(source,source,{kind:'increment',step:-1}).ok).toBe(false);
 expect(edit(source,source.replace('- id: last','- id: first'),{kind:'reorder',ids:['first','amount','last']}).ok).toBe(false);
});
it('preserves CRLF and treats an already committed increment as an idempotent retry',()=>{
 const current=source.replace('step: 1 #','step: 0.1 #').replaceAll('\n','\r\n');
 const result=edit(source.replaceAll('\n','\r\n'),current,{kind:'increment',step:0.1});expect(result.ok).toBe(true);
 if(result.ok){expect(result.value.changed).toBe(false);expect(result.value.bytes).toEqual(bytes(current));}
});
it('edits compact JSON-form YAML without rewriting unrelated text',()=>{
 const parsed=read_restricted_yaml(bytes(source),DEFAULT_LIMITS);if(!parsed.ok)throw Error('Bad fixture');
 const compact=JSON.stringify(parsed.value);const result=edit(compact,compact,{kind:'increment',step:0.25});
 expect(result.ok).toBe(true);if(result.ok)expect(new TextDecoder().decode(result.value.bytes)).toBe(compact.replace('"step":1','"step":0.25'));
 const reordered=edit(compact,compact,{kind:'reorder',ids:['last','amount','first']});expect(reordered.ok).toBe(true);
 if(reordered.ok){const value=JSON.parse(new TextDecoder().decode(reordered.value.bytes));expect(value.root.children.map((node:{id:string})=>node.id)).toEqual(['last','amount','first']);}
});
