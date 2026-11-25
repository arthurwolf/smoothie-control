import type {Page} from 'playwright-core';

/** Import disposable authored content through the same package UI as a user. */
async function import_fixture(page:Page,base:string,fixture_number:number):Promise<string>{
 const package_id=`gesture-render-fixture-${fixture_number}`,root_id=`reorder-fixture-${fixture_number}`;
 const source=`# Disposable rendered qualification fixture\nschema_version: "0.1"\nid: reorder_fixture\ninitial_focus: second\nroot:\n  id: ${root_id}\n  kind: container\n  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}\n  children:\n    - id: actions\n      kind: container\n      layout: {direction: column, gap: 4, height: {percent: 100}}\n      children:\n        - id: first\n          kind: button\n          text: First # preserve this comment\n          layout: {height: 38, shrink: 0}\n        - id: second\n          kind: button\n          text: Second\n          layout: {height: 38, shrink: 0}\n        - id: third\n          kind: button\n          text: Third\n          layout: {height: 38, shrink: 0}\n`;
 const files=new Map<string,string>([['home.yaml',source]]);
 for(const name of ['context','favorites','gesture-help','item-help','reorder','settings','favorite-settings','machine-controls','brightness']){
  const path=`examples/shared-screens/gestures-v1/${name}.yaml`;
  if(await Bun.file(path).exists())files.set(`shared/gestures-v1/${name}.yaml`,await Bun.file(path).text());
 }
 const inventory=[];
 for(const [path,text] of files){
  const bytes=new TextEncoder().encode(text),digest=await crypto.subtle.digest('SHA-256',bytes);
  inventory.push({path,byte_length:bytes.length,sha256:[...new Uint8Array(digest)].map(byte=>byte.toString(16).padStart(2,'0')).join(''),media_type:'application/yaml'});
  await Bun.write(`web/dist/${package_id}/${path}`,text);
 }
 await Bun.write(`web/dist/${package_id}/package.yaml`,JSON.stringify({schema_version:'0.1',package_id,package_version:'1.0',entry_screen:'home.yaml',files:inventory}));
 const setup=page.getByRole('button',{name:'Setup',exact:true});if(await setup.getAttribute('aria-expanded')!=='true')await setup.click();
 const origin=page.locator('summary').filter({hasText:'Load from a permitted web origin'});if(!await page.getByLabel('Package directory URL',{exact:true}).isVisible())await origin.click();
 await page.getByLabel('Package directory URL',{exact:true}).fill(new URL(`${package_id}/`,base).href);
 await page.getByRole('button',{name:'Import URL',exact:true}).click();await page.locator(`.runtime-scene [data-node-id="${root_id}"]`).waitFor();
 return source;
}

/** Use ordinary Next navigation so the shared engine reveals clipped controls. */
async function focus_control(page:Page,id:string):Promise<void>{
 const controls=page.getByRole('complementary',{name:'Simulated panel controls'});
 const visited:string[]=[];
 for(let count=0;count<12;count++){
  const previous=await page.locator('.runtime-scene').evaluate(scene=>{
   const node=scene.querySelector('[data-focused="true"]');
   return node?{id:node.getAttribute('data-node-id'),item:node.getAttribute('aria-activedescendant')}:null;
  });
  visited.push(previous?.item??previous?.id??'(none)');
  if(previous?.id===id)return;
  await controls.locator('.key-next').click();
  await page.waitForFunction(previous=>{const node=document.querySelector('.runtime-scene [data-focused="true"]');return node!==null&&(node.getAttribute('data-node-id')!==previous?.id||node.getAttribute('aria-activedescendant')!==previous?.item);},previous);
 }
 throw Error(`Next navigation could not reach ${id}. Focus traversed ${visited.join(', ')}`);
}

/** Open the real focused-item context with a long physical Enter sequence. */
async function open_reorder(page:Page):Promise<void>{
 const controls=page.getByRole('complementary',{name:'Simulated panel controls'}),enter=controls.locator('.key-click');
 const heading=controls.locator('.controls-header');
 if(await heading.getAttribute('aria-expanded')==='false')await heading.click();
 await controls.getByRole('button',{name:'2 buttons',exact:true}).click();
 await enter.waitFor();
 await enter.scrollIntoViewIfNeeded();
 const box=await enter.boundingBox();if(!box)throw Error('Missing Enter control');
 await page.mouse.move(box.x+box.width/2,box.y+box.height/2);await page.mouse.down();
 try{await page.locator('.runtime-scene [data-node-id="context_title"]').waitFor();}finally{await page.mouse.up();}
 await tap_list_row(page,'context_entries','reorder');
 await page.locator('.runtime-scene [data-node-id="reorder_entries"]').waitFor();
}

/** The renderer can replace option elements every frame. Click the rendered point
 * through the real pointer path without waiting for one DOM instance to settle. */
async function tap_list_row(page:Page,list_id:string,key:string):Promise<void>{
 await page.locator('.runtime-scene').scrollIntoViewIfNeeded();
 const position=await page.waitForFunction(({list_id,key})=>{
  const row=document.querySelector(`.runtime-scene [data-node-id="${list_id}"] [data-item-key="${key}"]`);
  if(!row)return false;
  const box=row.getBoundingClientRect();
  for(const vertical of [0.5,0.25,0.75])for(const horizontal of [0.5,0.25,0.75]){
   const x=box.x+box.width*horizontal,y=box.y+box.height*vertical;
   if(row.contains(document.elementFromPoint(x,y)))return {x,y};
  }
  return false;
 },{list_id,key});
 const point=await position.jsonValue();
 if(!point)throw Error(`Missing row ${key} in ${list_id}`);
 await page.mouse.click(point.x,point.y);
}

/** Export the selected authoritative file rather than inspecting a presentation draft. */
async function exported_source(page:Page):Promise<string>{
 await page.getByRole('button',{name:'Screen graph',exact:true}).click();
 const graph=page.getByRole('dialog',{name:'Interface screen graph'});await graph.waitFor();
 await page.evaluate(()=>{
  const state=window as Window & {gesture_export_blob?:Blob};delete state.gesture_export_blob;
  const original=URL.createObjectURL.bind(URL);
  URL.createObjectURL=(blob)=>{if(blob instanceof Blob)state.gesture_export_blob=blob;URL.createObjectURL=original;return original(blob);};
 });
 const ready=page.waitForEvent('download');await graph.getByRole('button',{name:'Download YAML for home.yaml',exact:true}).click();await ready;
 const source=await page.evaluate(async()=>{const blob=(window as Window & {gesture_export_blob?:Blob}).gesture_export_blob;if(!blob)throw Error('Missing exported source');return blob.text();});
 await graph.getByRole('button',{name:'Close screen graph',exact:true}).click();return source;
}

/** Qualify actual reorder, source persistence and cancellation across every required surface. */
export async function qualify_customization(page:Page,base:string,check:(value:boolean,message:string)=>void):Promise<void>{
 const cases=[{name:'desktop',width:1440,display:'vga'},{name:'mobile',width:390,display:'esp-square'},{name:'round',width:1440,display:'esp-round'},{name:'compact',width:1440,display:'144p'}];
 let version=0;
 for(const surface of cases)for(const theme of ['Light','Material']){
  console.log(JSON.stringify({type:'progress',suite:'gesture_reorder',display:surface.name,theme}));
  await page.setViewportSize({width:surface.width,height:1000});await page.getByLabel('Display size',{exact:true}).selectOption(surface.display);
  await page.getByRole('group',{name:'Panel style'}).getByRole('button',{name:theme,exact:true}).click();
  const source=await import_fixture(page,base,++version);
  const controls=page.getByRole('complementary',{name:'Simulated panel controls'});
  await open_reorder(page);
  if(surface.name==='compact'){
   await focus_control(page,'reorder_entries');
   const list=page.locator('.runtime-scene [data-node-id="reorder_entries"]');
   for(let step=0;step<2&&(await list.getAttribute('aria-activedescendant'))!=='runtime-option-reorder_entries-second';step++){
    const before=await list.getAttribute('aria-activedescendant');
    await controls.locator('.key-next').click();
    await page.waitForFunction(before=>document.querySelector('.runtime-scene [data-node-id="reorder_entries"]')?.getAttribute('aria-activedescendant')!==before,before);
   }
   check((await list.getAttribute('aria-activedescendant'))==='runtime-option-reorder_entries-second','Next did not reach the second reorder entry');
   await controls.locator('.key-click').click();
  }else await tap_list_row(page,'reorder_entries','second');
  await page.waitForFunction(()=>document.querySelector('.runtime-scene [data-node-id="reorder_entries"] [data-item-key="second"]')?.textContent?.includes('●'));
  check((await page.locator('.runtime-scene [data-item-key="second"]').innerText()).includes('●'),'Selected reorder entry lacks pickup feedback');
  await focus_control(page,'reorder_move_up');await controls.locator('.key-click').click();
  await page.waitForFunction(()=>document.querySelector('.runtime-scene [data-node-id="reorder_entries"] [role="option"]')?.getAttribute('data-item-key')==='second');
  await page.locator('.runtime-scene').screenshot({path:`gesture-reorder-${surface.name}-${theme.toLowerCase()}.png`});
  await focus_control(page,'reorder_save');await controls.locator('.key-click').click();await page.locator('.runtime-scene [data-node-id="second"]').waitFor();
  const saved=await exported_source(page);
  check(saved.indexOf('- id: second')<saved.indexOf('- id: first')&&saved.includes('First # preserve this comment'),'Save did not reorder authoritative YAML while preserving its comment');
  check(saved!==source,'Save left the source unchanged');
  await page.reload();
  const setup=page.getByRole('button',{name:'Setup',exact:true});
  if(await setup.getAttribute('aria-expanded')!=='true')await setup.click();
  await page.getByRole('button',{name:'Select stored interface',exact:true}).click();
  await page.locator('.runtime-scene [data-node-id="second"]').waitFor();
  check(await exported_source(page)===saved,'Reordered YAML did not survive browser reload');
  await open_reorder(page);await focus_control(page,'reorder_cancel');await controls.locator('.key-click').click();await page.locator('.runtime-scene [data-node-id="second"]').waitFor();
  check(await exported_source(page)===saved,'Cancel changed authoritative screen bytes');
  check(await page.evaluate(()=>document.documentElement.scrollWidth<=window.innerWidth),'Customization host overflows the selected viewport');
 }
}
