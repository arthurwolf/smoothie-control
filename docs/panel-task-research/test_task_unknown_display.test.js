import {expect,test} from 'bun:test';
const source=await Bun.file(new URL('./viewer.js',import.meta.url)).text();
const match=source.match(/function task_phase_label\(task\)\s*\{([\s\S]*?)\n\s*\}/);
const label=match?new Function('task',match[1]):()=>{throw Error('Missing task phase presentation')};
test('unknown task phases remain visible rather than blank or nonuse',()=>{
 expect(label({phases:[],phase_status:'unknown'})).toBe('Unknown — no workflow phase established');
 expect(label({phases:['setup','maintenance']})).toBe('setup, maintenance');
 expect(label({phases:[]})).toBe('Unspecified — evidence status missing');
});
