import {chromium} from "playwright-core";
import {resolve} from "node:path";
// Run against an extracted production build. Double animation frames give a
// presentation proxy, not an optical timestamp or proof of image completion.
interface TrialWindow extends Window {
 ageDraws?: {text:string;at:number}[];
 telemetry?: {sample:number;start:number;dom?:number;first?:number;paint?:number}[];
 onBench?: (event:Event)=>void;
 bench?: {dom:number;paint:number;moved?:number;first?:number;phase?:number};
 delivery?: {keys:string[];focus:string[];keyTimes:number[];focusTimes:number[];stop:()=>void};
}
const [dir,mode='bench']=Bun.argv.slice(2);
if(!dir||!['pilot','bench','profile','extra','editing','cadence','delivery','paced','scroll','telemetry'].includes(mode))throw Error('Expected folder containing dist, then pilot, bench, profile, extra, editing, cadence, delivery, paced, scroll or telemetry');
const root=resolve(dir,'dist');
const server=Bun.serve({hostname:'127.0.0.1',port:0,async fetch(req){
 const path=decodeURIComponent(new URL(req.url).pathname);
 if(path==='/favicon.ico')return new Response(null,{status:204});
 const file=Bun.file(resolve(root,'.'+(path==='/'?'/index.html':path)));
 return file.name?.startsWith(root+'/')&&await file.exists()?new Response(file):new Response('missing',{status:404});
}});
const browser=await chromium.launch({executablePath:process.env.CHROME??'/opt/google/chrome/chrome',headless:true,args:['--use-gl=angle','--use-angle=vulkan','--enable-features=Vulkan','--ozone-platform=headless','--disable-dev-shm-usage']});
const page=await browser.newPage({viewport:{width:1440,height:1000}});
const emit=(data:object)=>console.log(JSON.stringify({type:'result',...data}));
const errors:string[]=[];
page.on('pageerror',e=>errors.push(e.message));
page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
page.on('response',r=>{if(r.status()>=400)errors.push(r.url())});
page.on('requestfailed',r=>errors.push(r.url()));
page.setDefaultTimeout(10000);
try{
 const cdp=await page.context().newCDPSession(page);
 await cdp.send('Performance.enable');
 const metrics=async()=>Object.fromEntries((await cdp.send('Performance.getMetrics')).metrics.filter(x=>['Nodes','JSHeapUsedSize','LayoutCount','RecalcStyleCount','ScriptDuration','TaskDuration'].includes(x.name)).map(x=>[x.name,x.value]));
 await page.addInitScript(()=>{for(const kind of ['keydown','pointerup'])window.addEventListener(kind,e=>(window as TrialWindow).onBench?.(e),true)});
 if(mode==='telemetry'){
  // Isolated browser profile, simulated network and synthetic positions. Keep the app's own timer.
  await page.addInitScript(countDraws=>{
   localStorage.setItem('smoothie-control.preview.settings.v1',JSON.stringify({'wifi.ssid':'Guest','wifi.enabled':true,'live.enabled':true}));
   const w=window as TrialWindow;
   w.telemetry=[];
   w.ageDraws=[];
   const originalText=CanvasRenderingContext2D.prototype.fillText;
   if(countDraws)CanvasRenderingContext2D.prototype.fillText=function(...args:Parameters<typeof originalText>):void{
    originalText.apply(this,args);
    if(args[0].startsWith('Updated '))w.ageDraws!.push({text:args[0],at:performance.now()});
   };
   const fetchOriginal=window.fetch.bind(window);
   let sample=0;
   window.fetch=async (input,init)=>{
    const url=new URL(input instanceof Request?input.url:String(input),location.href);
    if(url.origin===location.origin||url.protocol==='blob:'||url.protocol==='data:')return fetchOriginal(input,init);
    if(url.hostname!=='api.open-notify.org')throw Error('Unexpected external preview request');
    if(url.pathname==='/iss-now.json'){
     sample=w.telemetry!.length+1;
     return Response.json({timestamp:1700000000+10*sample,iss_position:{latitude:String(10+sample),longitude:String(20+sample)}});
    }
    if(url.pathname!=='/astros.json')throw Error('Unexpected telemetry URL');
    w.telemetry!.push({sample,start:performance.now()});
    return Response.json({number:7});
   };
  },Bun.argv.includes('--count-draws'));
 }
 await page.goto(server.url.href);
 emit({version:browser.version(),body:(await page.locator('body').innerText()).slice(0,320)});
 await page.getByRole('button',{name:'Printer demo',exact:true}).click();
 const surface=page.locator('.runtime-surface');
 await surface.getByText('Printer status',{exact:true}).first().waitFor();
 await page.evaluate(()=>document.fonts.ready);
 await surface.scrollIntoViewIfNeeded();
 const buttons=()=>surface.locator('button').evaluateAll(nodes=>nodes.map(el=>{const r=el.getBoundingClientRect();return [el.getAttribute('aria-label'),Math.round(r.x),Math.round(r.y),el.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2))]}));
 emit({buttons:await buttons(),metrics:await metrics()});
 if(mode==='pilot')await surface.screenshot({path:dir+'/home.png'});
 const settings=surface.getByRole('button',{name:'Settings',exact:true}).first();
 const run=async(batch:number,count:number)=>{
  for(let i=0;i<count;i++){
   for(const action of ['Settings','Back','ArrowDown','ArrowUp']){
    const target=action==='Settings'?settings:action==='Back'?surface.getByRole('button',{name:'Back',exact:true}).first():null;
    await page.evaluate(action=>{
      const s=document.querySelector('.runtime-surface')!;
      const w=window as TrialWindow;
      w.bench=undefined;
      const start=(e:Event)=>{
       const t=performance.now();
       const focused=()=>s.querySelector('[data-focused="true"]')?.getAttribute('aria-label');
       const previous=focused();
       const observer=new MutationObserver(()=>{
        if(action==='Back'&&!s.textContent?.includes('Printer status'))return;
        if(action==='Settings'&&!s.querySelector('button[aria-label="Choose interface"]'))return;
        if(action.startsWith('Arrow')&&(!focused()||focused()===previous))return;
        observer.disconnect();
        const dom=performance.now()-t;
        requestAnimationFrame(()=>requestAnimationFrame(()=>{w.bench={dom,paint:performance.now()-t}}));
       });
       observer.observe(s,{subtree:true,childList:true,attributes:true,characterData:true});
      };
      w.onBench=(e:Event)=>{w.onBench=undefined;start(e)};
    },action);
    if(target)await target.click();
    else await page.keyboard.press(action);
    await page.waitForFunction(()=>Boolean((window as TrialWindow).bench?.paint),undefined,{timeout:6000});
    emit({batch,i,action,...await page.evaluate(()=>(window as TrialWindow).bench)});
    if(mode==='pilot'&&target)emit({buttons:await buttons(),title:(await surface.innerText()).slice(0,160)});
   }
  }
  await cdp.send('HeapProfiler.collectGarbage');
  emit({batch,metrics:await metrics()});
 };
 // Scrolling has its own warmup and uses a locator click after the shell settles.
 if(mode!=='scroll'&&mode!=='telemetry')await run(-1,1);
 if(mode==='telemetry'){
  await settings.click();
  const live=surface.getByRole('button',{name:'Live data',exact:true}).first();
  await live.waitFor({state:'attached'});
  for(let step=0;step<16&&await live.getAttribute('data-focused')!=='true';step++){
   await page.keyboard.press('ArrowDown');
   await page.waitForTimeout(140);
  }
  if(await live.getAttribute('data-focused')!=='true')throw Error('Missing Live data focus');
  await live.click();
  await surface.locator('[data-node-id="iss_latitude"]').waitFor({state:'attached'});
  await cdp.send('HeapProfiler.collectGarbage');
  emit({fixture:'synthetic ISS',initial:await surface.innerText(),before:await metrics()});
  const samples=await page.evaluate(()=>new Promise((resolve,reject)=>{
   const samples=(window as TrialWindow).telemetry!;
   // Allow one full on-screen refresh before measurement, irrespective of navigation duration.
   samples.length=0;
   const base=1;
   const surface=document.querySelector('.runtime-surface')!;
   const observer=new MutationObserver(()=>{
    const row=samples.at(-1);
    if(!row||row.sample<=base||row.dom!==undefined)return;
    const reading=(id:string)=>surface.querySelector('[data-node-id="'+id+'"]')?.textContent??'';
    if(!reading('iss_latitude').includes(String(10+row.sample)+'.00°')||
       !reading('iss_longitude').includes(String(20+row.sample)+'.00°'))return;
    row.dom=performance.now()-row.start;
    requestAnimationFrame(()=>{
     row.first=performance.now()-row.start;
     requestAnimationFrame(()=>{
      row.paint=performance.now()-row.start;
      if(row.sample===base+10){
       clearTimeout(deadline);
       observer.disconnect();
       resolve(samples.slice(base));
      }
     });
    });
   });
   const deadline=setTimeout(()=>{observer.disconnect();reject(Error('Telemetry timed out '+JSON.stringify(samples)+' '+surface.textContent?.slice(0,200)))},125000);
   observer.observe(surface,{childList:true,subtree:true,characterData:true});
  }));
  const ageDraws=await page.evaluate(()=>(window as TrialWindow).ageDraws);
  await cdp.send('HeapProfiler.collectGarbage');
  emit({samples,ageDraws,after:await metrics()});
  if(!Array.isArray(samples)||samples.length!==10||samples.some(row=>!row.paint))throw Error('Missing telemetry update');
 }
 if(mode==='scroll'){
  await settings.click();
  const first=surface.getByRole('button',{name:'Choose interface',exact:true});
  await first.waitFor({state:'attached'});
  await page.evaluate(()=>document.fonts.ready);
  await page.waitForTimeout(1000);
  const bounds=await surface.boundingBox();
  if(!bounds)throw Error('Missing scroll surface');
  await page.mouse.move(bounds.x+bounds.width/2,bounds.y+bounds.height/2);
  for(let batch=-1;batch<3;batch++){
   for(let i=0;i<(batch<0?1:10);i++){
    for(const delta of [150,-150]){
     await page.evaluate(()=>{
      const w=window as TrialWindow;
      w.bench=undefined;
      const s=document.querySelector('.runtime-surface')!;
      /** Measure the list relative to the device, excluding movement of the preview shell. */
      const row=():number=>{
       const first=s.querySelector('[aria-label="Choose interface"]');
       return first ? first.getBoundingClientRect().top-s.getBoundingClientRect().top : NaN;
      };
      window.addEventListener('wheel',e=>{
       const start=performance.now();
       const before=row(),host=window.scrollY;
       if(!Number.isFinite(before))throw Error('Missing reference row');
       const observer=new MutationObserver(()=>{
        const top=row();
        if(!Number.isFinite(top)||Math.abs(top-before)<1)return;
        observer.disconnect();
        const dom=performance.now()-start;
        requestAnimationFrame(()=>requestAnimationFrame(()=>{
         const moved=before-row();
         if(window.scrollY!==host||moved!==e.deltaY)throw Error('Unexpected scroll displacement '+moved);
         w.bench={dom,paint:performance.now()-start,moved};
        }));
       });
       observer.observe(s,{subtree:true,attributes:true,childList:true});
      },{capture:true,once:true});
     });
     await page.mouse.wheel(0,delta);
     await page.waitForFunction(()=>Boolean((window as TrialWindow).bench?.paint),undefined,{timeout:3000});
     emit({batch,i,action:delta>0?'scrollDown':'scrollUp',...await page.evaluate(()=>(window as TrialWindow).bench)});
    }
   }
   await cdp.send('HeapProfiler.collectGarbage');
   emit({batch,metrics:await metrics()});
  }
 }
 if(mode==='editing'||mode==='cadence'){
  await settings.click();
  const wifi=surface.getByRole('button',{name:'Wi-Fi',exact:true});
  await wifi.waitFor({state:'attached'});
  /** Focus movement must reveal the initially clipped row without scrolling the host. */
  for(let step=0;step<13&&await wifi.getAttribute('data-focused')!=='true';step++){
   await page.keyboard.press('ArrowDown');
   await page.waitForTimeout(140);
  }
  emit({scrolled:await buttons()});
  if(await wifi.getAttribute('data-focused')!=='true')throw Error('Focus never reached Wi-Fi');
  await wifi.click();
  const field=surface.locator('input[data-node-id="wifi_ssid"]');
  await field.waitFor({state:'attached'});
  await field.click({timeout:3000});
  const draft=page.locator('.entry-draft');
  await draft.waitFor();
  const initial=await draft.innerText();
  for(let batch=-1;batch<3;batch++){
   if(mode==='cadence'){
    await cdp.send('HeapProfiler.collectGarbage');
    emit({batch,metrics:await metrics()});
   }
   for(let i=0;i<(batch<0?1:10);i++){
    for(const action of ['x','Backspace']){
     // Spread keystrokes over a frame instead of synchronizing each with the previous measurement.
     const delay=mode==='cadence'?((batch*10+i+10)*7)%17:-1;
     const key=await page.evaluateHandle(async delay=>{
      const w=window as TrialWindow;
      w.bench=undefined;
      let anchor=0;
      if(delay>=0){
       await new Promise<void>(resolve=>requestAnimationFrame(()=>{
        anchor=performance.now();
        setTimeout(resolve,delay);
       }));
      }
      w.onBench=()=>{
       w.onBench=undefined;
       const t=performance.now();
       const before=document.querySelector('.entry-draft')?.textContent;
       const observer=new MutationObserver(()=>{
        if(document.querySelector('.entry-draft')?.textContent===before)return;
        observer.disconnect();
        const dom=performance.now()-t;
        requestAnimationFrame(()=>{
         const first=performance.now()-t;
         requestAnimationFrame(()=>{w.bench={dom,first,paint:performance.now()-t,phase:anchor?t-anchor:undefined}});
        });
       });
       observer.observe(document.querySelector('.entry-screen:not([hidden])')!,{subtree:true,childList:true,characterData:true});
      };
      return document.querySelector('.entry-key');
     },delay);
     await page.keyboard.press(action);
     await page.waitForFunction(()=>Boolean((window as TrialWindow).bench?.paint),undefined,{timeout:3000});
     const changed=await draft.innerText()!==initial;
     if(changed!==(action==='x'))throw Error('Unexpected draft state');
     emit({batch,i,action,...await key.evaluate(node=>({
      ...(window as TrialWindow).bench,retained:!!node&&node===document.querySelector('.entry-key'),
     }))});
     await key.dispose();
    }
   }
  }
  if(mode==='cadence'){
   await cdp.send('HeapProfiler.collectGarbage');
   emit({batch:3,metrics:await metrics()});
  }
  await page.keyboard.press('Escape');
 }
 // Arm synchronously before sending input. The fixed-duration performance
 // window below cannot prove delivery when a key lands outside the window.
 if(mode==='delivery'||mode==='paced'){
  for(let batch=0;batch<6;batch++){
   await page.evaluate(()=>{
    const surface=document.querySelector('.runtime-surface')!;
    const current=()=>surface.querySelector('[data-focused="true"]')?.getAttribute('aria-label')??'';
    const keys:string[]=[],focus=[current()];
    const keyTimes:number[]=[],focusTimes:number[]=[];
    const w=window as TrialWindow;
    // Use the pre-application capture listener. A late listener can run after focus changes.
    w.onBench=(event:Event)=>{
     if(!(event instanceof KeyboardEvent))return;
     keyTimes.push(performance.now());
     keys.push(event.key);
    };
    const observer=new MutationObserver(()=>{
     const label=current();
     if(label!==focus.at(-1)){
      focusTimes.push(performance.now());
      focus.push(label);
     }
    });
    observer.observe(surface,{attributes:true,attributeFilter:['data-focused'],subtree:true,childList:true});
    w.delivery={keys,focus,keyTimes,focusTimes,stop:()=>{
     w.onBench=undefined;
     observer.disconnect();
    }};
   });
   const expected=Array.from({length:15},()=>['ArrowDown','ArrowUp']).flat();
   const before=await metrics();
   const start=performance.now();
   for(const [index,key] of expected.entries()){
    const remaining=start+100*index-performance.now();
    if(mode==='paced'&&remaining>0)await page.waitForTimeout(remaining);
    await page.keyboard.press(key);
   }
   await page.waitForTimeout(1000);
   const result=await page.evaluate(()=>{
    const state=(window as TrialWindow).delivery!;
    state.stop();
    return {keys:state.keys,focus:state.focus,keyTimes:state.keyTimes,focusTimes:state.focusTimes};
   });
   emit({batch,...result,before,after:await metrics()});
   if(result.keys.join()!==expected.join()||result.focus.length!==31||
      result.focusTimes.some((t,i)=>t<result.keyTimes[i]!)||
      !result.focus.every((label,i)=>label&&label===result.focus[i%2])){
    emit({batch,failure:'Unexpected burst delivery'});
    process.exitCode=1;
   }
  }
 }
 if(mode==='extra'){
  for(let batch=0;batch<3;batch++){
   for(const action of ['idle','settings','burst']){
    if(action==='settings')await settings.click();
    if(action==='burst')await surface.getByRole('button',{name:'Back',exact:true}).first().click();
    await page.waitForTimeout(300);
    const before=await metrics();
    const windowRun=page.evaluate(()=>new Promise(resolve=>{
      const s=document.querySelector('.runtime-surface')!;
      let mutations=0,keys=0,previous=performance.now();
      const start=previous,frames:number[]=[];
      const count=()=>keys++;
      window.addEventListener('keydown',count,true);
      const observer=new MutationObserver(records=>mutations+=records.length);
      observer.observe(s,{attributes:true,childList:true,subtree:true,characterData:true});
      const frame=()=>{
        const now=performance.now();
        frames.push(now-previous);previous=now;
        if(now-start<2000)requestAnimationFrame(frame);
        else{observer.disconnect();window.removeEventListener('keydown',count,true);resolve({keys,mutations,frames})}
      };
      requestAnimationFrame(frame);
    }));
    if(action==='burst')for(let i=0;i<15;i++){await page.keyboard.press('ArrowDown');await page.keyboard.press('ArrowUp')}
    const details=await windowRun;
    emit({batch,action,details,before,after:await metrics()});
   }
  }
 }
 if(mode==='profile'){await cdp.send('Profiler.enable');await cdp.send('Profiler.start');await run(0,5);const {profile}=await cdp.send('Profiler.stop');await Bun.write(dir+'/profile.json',JSON.stringify(profile));}
 if(mode==='bench')for(let batch=0;batch<3;batch++)await run(batch,10);
}finally{
 emit({errors:errors.slice(0,5),text:(await page.locator('body').innerText()).slice(-320)});
 await page.close();await browser.close();server.stop(true);
 if(errors.length)process.exitCode=1;
}
