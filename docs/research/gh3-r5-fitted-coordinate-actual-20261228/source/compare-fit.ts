import {chromium} from 'playwright-core';
import {resolve} from 'node:path';
import {isolateRight,glyphMargins} from './fitted-coordinates';
if(!Bun.env.NI_BUILD_REMOTE_JOB)throw Error('Guarded remote only');
const [exe,out]=process.argv.slice(2);
const base=await Bun.file('before.yaml').text(),candidate=await Bun.file('after.yaml').text();
const theme=await Bun.file('theme.yaml').text(),package_theme=await Bun.file('package-theme.yaml').text();
const styles=(await Bun.file('tokens.css').text())+'\n'+(await Bun.file('shell.css').text());
const html='<!doctype html><html><head><meta charset="utf-8"><link rel="stylesheet" href="/scene.css"><style>html,body{margin:0;background:#000}*,*::before,*::after{box-sizing:border-box}</style></head><body><main id="review-scene" class="runtime-scene"></main><script type="module" src="/capture.js"></script></body></html>';
const refused:string[]=[];const errors:string[]=[];
const js=new Set(['/capture.js','/__vite-browser-external-oLchLuMx.js','/rolldown-runtime-DtPi1Y-2.js']);
const server=Bun.serve({hostname:'127.0.0.1',port:0,fetch(req){const u=new URL(req.url);if(req.method!=='GET'&&req.method!=='HEAD'){refused.push(req.method+' '+u.pathname);return new Response(null,{status:405});}
 if(u.pathname==='/'&&!u.search)return new Response(html,{headers:{'content-type':'text/html'}});
 if(u.pathname==='/content'&&u.searchParams.size===1&&u.searchParams.get('path')==='shared/device-v1/responsive/icons/home.png')return new Response(Bun.file('home.png'),{headers:{'content-type':'image/png'}});
 if(u.pathname==='/content'&&u.searchParams.size===1&&u.searchParams.get('path')==='shared/device-v1/responsive/icons/player-stop.png')return new Response(Bun.file('player-stop.png'),{headers:{'content-type':'image/png'}});
 if(u.pathname==='/favicon.ico'&&!u.search)return new Response(null,{status:204});
 if(u.pathname==='/scene.css'&&!u.search)return new Response(styles,{headers:{'content-type':'text/css'}});
 if(js.has(u.pathname)&&!u.search)return new Response(Bun.file(u.pathname.slice(1)),{headers:{'content-type':'text/javascript'}});
 refused.push(u.pathname);return new Response(null,{status:404});
}});
const browser=await chromium.launch({executablePath:exe,headless:true,args:['--disable-dev-shm-usage']});
const results:any[]=[];
try{
 const page=await browser.newPage({viewport:{width:1920,height:720},deviceScaleFactor:1});
 const origin='http://127.0.0.1:'+server.port;
 await page.route('**/*',route=>{const u=new URL(route.request().url());if(u.origin!==origin||!['GET','HEAD'].includes(route.request().method())){refused.push(route.request().method()+' '+u.origin);return route.abort();}return route.continue();});
 page.on('pageerror',e=>errors.push(String(e)));page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
 await page.goto(origin+'/');await page.waitForFunction(()=>typeof (window as any).captureSmoothieControlReviewFrame==='function',undefined,{timeout:15000});
 const cases=[{button:'down',action:'run_macro',label:'MACRO',gesture:'triple'},{button:'right',action:'machine_controls',label:'TOOLS',gesture:'double'},{button:'previous',action:'favorites',label:'SAVED',gesture:'long'}];
 for(const size of [{width:1920,height:720},{width:1100,height:560}]){
 await page.setViewportSize(size);
 for(const c of cases){
  const preview={button:c.button,gesture:c.gesture,action_kind:c.action,action_label:c.label,long_ms:650,gap_ms:300,caption:'Synthetic inert diagram preview: '+c.label};
  const row={key:'synthetic-preview',text:'Synthetic preview — '+c.label,value:preview};
  const records=[];
  for(const [side,body] of [['before',base],['after',candidate]] as const){
   const source=body.replace('session_defaults:\n','session_defaults:\n  gesture_help_entries: '+JSON.stringify([row])+'\n').replace(/  gesture_help_preview: [^\n]+/,'  gesture_help_preview: '+JSON.stringify(preview));
   const request={path:'shared/gestures-v1/gesture-help.yaml',source,theme,package_theme,parameters:{},viewport:{...size,shape:'rect',scale:1,density:1,orientation:'landscape',safe_insets:{top:0,right:0,bottom:0,left:0}},controls:'cross',machine:{session_id:1,connection_state:'disconnected',machine_state:'unknown',timestamp:0,axes:{},outputs:{},temperatures:{},capabilities:{}}};
   const frame=await page.evaluate(async req=>await (window as any).captureSmoothieControlReviewFrame(req),request);
   const node=frame.nodes.find((n:any)=>n.id==='gesture_help_demo');if(!node?.draw)throw Error('Missing actual diagram draw');
   const labels=node.draw.filter((d:any)=>d.kind==='text');if(labels.length!==2||labels[1]?.text!==c.label||labels[0]?.text!==(c.button==='previous'?'prev':c.button))throw Error('Fixture preview lost: '+JSON.stringify(labels));
   const fitted=isolateRight(node.draw,node.bounds,side,c.label,'passive'),box=fitted.box,right=fitted.label;
   const glyph=await page.evaluate(text=>{const ctx=document.createElement('canvas').getContext('2d')!;ctx.font='400 22.4px system-ui,sans-serif';ctx.textAlign='center';ctx.textBaseline='middle';const g=ctx.measureText(text);return {advance:g.width,inkLeft:g.actualBoundingBoxLeft,inkRight:g.actualBoundingBoxRight,ascent:g.actualBoundingBoxAscent,descent:g.actualBoundingBoxDescent};},right.text);
   const margin=glyphMargins(box,right,fitted.expected.bar,glyph);
   if(side==='after'&&Object.values(margin).some(value=>value<2))throw Error('After label does not fit '+JSON.stringify({label:c.label,margin}));
   // Record both sides honestly; before may already fit after comparing like units.
   const file=resolve(out,size.width+'x'+size.height+'-'+c.label.toLowerCase()+'-'+side+'.png');await page.locator('#review-scene').screenshot({path:file,animations:'disabled',scale:'css'});
   records.push({side,size,preview:c,labels,box,margin,glyph,animatedBar:'not rendered: preview BindingClock absent; reserved bounds used for conservative clearance',fitted,draw:node.draw,bounds:node.bounds,a11y:node.a11y,interaction:node.interaction,sha256:new Bun.CryptoHasher('sha256').update(await Bun.file(file).arrayBuffer()).digest('hex')});
  }
  const [l,r]=records;
  if(JSON.stringify(l.bounds)!==JSON.stringify(r.bounds)||JSON.stringify(l.a11y)!==JSON.stringify(r.a11y)||JSON.stringify(l.interaction)!==JSON.stringify(r.interaction))throw Error('Unrelated node drift');
  if(JSON.stringify(l.fitted.unchanged)!==JSON.stringify(r.fitted.unchanged))throw Error('Unrelated draw drift');
  const omit=(obj:any,keys:string[])=>Object.fromEntries(Object.entries(obj).filter(([key])=>!keys.includes(key)));
  for(const [name,keys] of [['box',['x','width']],['label',['x']],['outline',['points']]] as const){
   if(JSON.stringify(omit(l.fitted[name],[...keys]))!==JSON.stringify(omit(r.fitted[name],[...keys])))throw Error('Unrelated right primitive style drift '+name);
  }
  if(r.fitted.bar!==null||l.fitted.bar!==null)throw Error('Unexpected active animation in passive review');
  results.push(records);
 }
 }
 if(results.length!==6)throw Error('Expected six matched size/label pairs');
 // Chromium can ask for a favicon; serve no external/local resource beyond this exact set.
 if(errors.length||refused.length)throw Error(JSON.stringify({errors,refused}));
 await Bun.write(resolve(out,'results.json'),JSON.stringify({results,errors,refused},null,2));
 console.log(JSON.stringify({matchedPairs:results.length,errors,refused}));
}finally{await browser.close();server.stop(true);}
