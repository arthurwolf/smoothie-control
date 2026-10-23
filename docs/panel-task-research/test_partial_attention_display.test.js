import {expect,test} from 'bun:test';
const source=await Bun.file(new URL('./viewer.js',import.meta.url)).text();
const match=source.match(/function hypothetical_metric_text\(result,field\)\s*\{([\s\S]*?)\n\s*\}/);
const present=match?new Function('result','field','range',match[1]):()=>{throw Error('Missing partial demand presentation')};
const range=value=>value==null?'Not estimated':Array.isArray(value)?value.join('–'):String(value);

test('partial contribution is visible without replacing unknown complete demand',()=>{
 expect(present({owner_coverage_complete:false,attention_minutes:null,allocated_attention_minutes:1.89},'attention_minutes',range))
  .toBe('Not estimated; allocated contribution only: 1.89 (owner coverage incomplete)');
});
test('zero allocated attention still retains unresolved owner coverage',()=>{
 expect(present({owner_coverage_complete:false,attention_minutes:null,allocated_attention_minutes:0},'attention_minutes',range))
  .toBe('Not estimated; allocated contribution only: 0 (owner coverage incomplete)');
});
test('complete and legacy estimates keep their existing numerical presentation',()=>{
 expect(present({owner_coverage_complete:true,state_use_episodes:0},'state_use_episodes',range)).toBe('0');
 expect(present({attention_minutes:[1,2,3]},'attention_minutes',range)).toBe('1–2–3');
 expect(present({attention_minutes:null},'attention_minutes',range)).toBe('Not estimated');
});
