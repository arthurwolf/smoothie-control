import { it, expect } from 'bun:test';
import { decode_manifest, decode_screen } from '@smoothie-control/core';
import { DEFAULT_LIMITS, type NodeDefinition } from '@smoothie-control/contracts';
const root = new URL('../../../../demos/3d-printer/', import.meta.url);
/** The demo's own screens: not the interface chooser metadata and not the shared device library, which have their own tests. */
function is_shared(path: string): boolean { return path==='interface.yaml'||path.startsWith('shared/'); }
/** Logical screen path of a listed file: its manifest `screens` set, or itself when no set claims it. */
function logical_of(manifest: { screens?: readonly { logical: string; files: readonly { path: string }[] }[] }, path: string): string { return manifest.screens?.find(set => set.files.some(file => file.path === path))?.logical ?? path; }
it('should validate all thirty-four printer screens, digests and reachable routes without machine actions', async () => {
 const manifest = decode_manifest(new Uint8Array(await Bun.file(new URL('package.yaml', root)).arrayBuffer()), DEFAULT_LIMITS);
 if (!manifest.ok) throw new Error(JSON.stringify(manifest.error));
 expect(new Set(manifest.value.files.filter(file=>file.path.endsWith('.yaml')&&!is_shared(file.path)).map(file=>logical_of(manifest.value,file.path))).size).toBe(34);
 const graph = new Map<string, string[]>();
 for (const record of manifest.value.files) {
  if(is_shared(record.path))continue;
  const bytes = new Uint8Array(await Bun.file(new URL(record.path, root)).arrayBuffer());
  expect(bytes.length).toBe(record.byte_length);
  expect(new Bun.CryptoHasher('sha256').update(bytes).digest('hex')).toBe(record.sha256);
  if(!record.path.endsWith('.yaml'))continue;
  const screen = decode_screen(bytes, DEFAULT_LIMITS, record.path);
  if (!screen.ok) throw new Error(JSON.stringify(screen.error));
  const targets: string[] = []; let warning = false; let buttons = 0;
  function visit(node: NodeDefinition): void {
   if (node.text === 'DEMO · No machine commands') warning = true;
   if (node.kind === 'button') buttons++;
   for (const actions of Object.values(node.events ?? {})) for (const action of actions) {
    expect(['navigate', 'back', 'set_state', 'set_setting']).toContain(action.kind);
    if (action.kind === 'navigate') { expect(action.mode).toBe(action.target.startsWith('shared/')?'push':'replace'); targets.push(action.target); }
   }
   for (const child of node.children ?? []) visit(child);
  }
  visit(screen.value.root); expect(warning).toBe(true); expect(buttons).toBeGreaterThanOrEqual(2);
  const logical = logical_of(manifest.value, record.path); graph.set(logical, [...new Set([...(graph.get(logical) ?? []), ...targets])]);
 }
 const reached = new Set<string>(); const queue = [manifest.value.entry_screen];
 while (queue.length) {
  const path = queue.shift()!; if (reached.has(path) || is_shared(path)) continue;
  expect(graph.has(path)).toBe(true); reached.add(path); queue.push(...graph.get(path)!);
 }
 expect(reached.size).toBe(34);
});

it('should ship per-size screen files for every demo page and preserve each action in portable content', async () => {
 const manifest=decode_manifest(new Uint8Array(await Bun.file(new URL('package.yaml',root)).arrayBuffer()),DEFAULT_LIMITS);
 if(!manifest.ok)throw new Error(manifest.error.message);
 const files=manifest.value.files;
 const sets=new Map<string,{path:string;shape?:string;size?:readonly number[]}[]>();
 for(const file of files.filter(file=>file.path.endsWith('.yaml')&&!is_shared(file.path))){const logical=logical_of(manifest.value,file.path);const set=manifest.value.screens?.find(item=>item.logical===logical);sets.set(logical,set?[...set.files]:[{path:file.path}]);}
 for(const [logical,candidates] of sets){
  expect(candidates.some(candidate=>candidate.shape==='round')).toBe(true);
  expect(candidates.some(candidate=>candidate.shape==='rect'&&candidate.size!==undefined&&candidate.size[1]!==undefined&&candidate.size[1]<=200)).toBe(true);
  for(const candidate of candidates){
   const result=decode_screen(new Uint8Array(await Bun.file(new URL(candidate.path,root)).arrayBuffer()),DEFAULT_LIMITS,candidate.path);
   if(!result.ok)throw new Error(JSON.stringify(result.error));
   const actions:string[]=[];const ids=new Set<string>();let icons=0;
   function visit(node:NodeDefinition):void{
    expect(ids.has(node.id)).toBe(false);ids.add(node.id);if(node.kind==='icon')icons++;if(node.asset)expect(files.some(file=>file.path===node.asset&&file.media_type==='image/png')).toBe(true);if(node.kind==='button'){expect(node.asset).toBeDefined();expect(node.a11y?.label).toBeDefined();}
    for(const list of Object.values(node.events??{}))for(const action of list){expect(['navigate','set_state','set_setting']).toContain(action.kind);if(action.kind==='navigate'){expect(action.mode).toBe(action.target.startsWith('shared/')?'push':'replace');actions.push(action.target);}}
    for(const child of node.children??[])visit(child);
   }
   visit(result.value.root);expect(icons).toBeGreaterThanOrEqual(1);expect(ids.has('n2')).toBe(true);expect(ids.has('n3')).toBe(true);expect(ids.has('n4')).toBe(true);if(logical!=='home.yaml')expect(actions).toContain('home.yaml');
  }
 }
});
