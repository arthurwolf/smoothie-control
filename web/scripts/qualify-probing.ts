// External
import {chromium} from 'playwright-core';
import type {MachineSnapshot,JsonValue} from '@smoothie-control/contracts';

interface Trace {
    defaults:Record<string,JsonValue>;
    frames:MachineSnapshot[];
    timeline:MachineSnapshot[];
    shape:string;
    group:string;
    variation?:string;
}
if(!process.env.NI_BUILD_REMOTE_JOB)throw Error('Remote test only');
const traces=process.env.SC_PROBE_TRACES!;
const displays=[[240,240],[360,360],[640,172],[172,640],[256,144],[320,240],[480,320],[600,450],[800,480],[480,800],[1024,600],[1280,720]] as const;
const themes=new Map<string,string>();
for(const name of [...new Bun.Glob('*.yaml').scanSync('themes')].sort()){
    themes.set(name.slice(0,-5),await Bun.file('themes/'+name).text());
}
if(!themes.has('light'))throw Error('Missing default panel theme');
const review=await Bun.file('examples/shared-screens/machine-v1/probing/review.yaml').text();
const all=[...new Bun.Glob('*.json').scanSync(traces)].sort();
const files=all.filter(f=>!f.endsWith('.variant.json'));
if(all.length-files.length!==6)throw Error('Missing fixture variants');
if(files.length!==41)throw Error('Incomplete traces '+files.length);
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,
    env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage','--use-gl=angle','--use-angle=vulkan','--enable-features=Vulkan','--ozone-platform=headless']});
const page=await browser.newPage({viewport:{width:1280,height:800},offline:true});
const errors:string[]=[];
const checks:unknown[]=[];
const recordings:Record<string,Omit<Trace,'frames'>>={};
try{
    page.on('pageerror',error=>errors.push(error.message));
    page.on('console',message=>{if(message.type()==='error')errors.push(message.text());});
    for(const file of all){
        const {defaults,timeline,shape,group,variation}:Trace=await Bun.file(traces+'/'+file).json();
        if((!variation&&!timeline.at(-1)?.probing?.verified)||!timeline.some(s=>s.probing?.stage==='Search'))throw Error('Missing playback '+file);
        recordings[file.slice(0,-5)]={defaults,timeline,shape,group,variation};
    }
    const data=JSON.stringify({recordings,themes:Object.fromEntries(themes),review,displays}).replaceAll('<','\\u003c');
    const script=(await Bun.file('replay.js').text()).replace(/<\/script/gi,'<\\/script');
    const replay=(await Bun.file('web/scripts/probe-replay.html').text())
        .replace('__REPLAY__',()=>script).replace('__TRACES__',()=>data);
    const path=process.cwd()+'/probe-output/replay.html';
    await Bun.write(path,replay);
    // Snap Chromium cannot access the dispatcher directory. Serve only the returned bytes offline.

    const url='https://probe.invalid/replay.html';
    const exported=await Bun.file(path).text();
    await page.route('**/*',route=>{
        if(route.request().url()===url)return route.fulfill({contentType:'text/html',body:exported});
        errors.push(route.request().url());return route.abort();
    });
    page.on('websocket',socket=>errors.push(socket.url()));
    await page.goto(url);
    if(errors.length)throw Error(errors.slice(0,4).join(' '));
    await page.locator('#surface canvas').first().waitFor({timeout:10000});
    await page.click('#play');
    for(const [devices,count] of [['none',0],['setter',6],['probe',35],['both',41]] as const){
        await page.selectOption('#devices',devices);
        const choices=await page.locator('#routine option').evaluateAll(nodes=>nodes.map(n=>n.getAttribute('value')!));
        if(choices.length!==count||choices.some(key=>devices!=='both'&&
            (recordings[key]!.group==='setter')!==(devices==='setter')))throw Error('Incorrect fixture choices '+devices);
        if(await page.locator('#panels').isVisible()!==(count>0)||
           await page.locator('#playback').isVisible()!==(count>0)||
           await page.locator('#unavailable').isVisible()!==(count===0))throw Error('Incorrect fixture visibility');
        if(!count&&await page.locator('#surface canvas').count())throw Error('Old panel retained');
        if(count&&await page.locator('#play').innerText()!=='Play')throw Error('Playback not reset');
    }
    for(const [name,record] of Object.entries(recordings)){
        await page.selectOption('#routine',name.split('.')[0]!);
        if(record.variation)await page.selectOption('#variation',name);
        const last=record.timeline.length-1;
        await page.locator('#seek').fill(String(last));
        const expected=record.timeline[last]!.probing!.stage;
        const observed=await page.locator('#readout').innerText();
        if(errors.length||!observed.startsWith(expected))
            throw Error(JSON.stringify({name,expected,observed,errors:errors.slice(0,4)}));
        if(name==='outside_corner.variant'){
            if(await page.locator('#surface').getAttribute('data-scene')!=='alarm')throw Error('Missing alarm overlay');
            await page.screenshot({path:'probe-output/replay-alarm.png'});
        }
        await page.click('#reset');
        await page.click('#next');
        if(await page.locator('#count').innerText()!=='2 / '+(last+1))throw Error('Step '+name);
    }
    await page.selectOption('#routine','reference_sphere');
    await page.selectOption('#display','320x240');
    await page.selectOption('#theme','blueprint-dark');
    await page.check('#detail');
    await page.selectOption('#speed','10');
    await page.click('#play');
    await page.waitForFunction(()=>document.getElementById('play')?.textContent==='Replay');
    await page.screenshot({path:'probe-output/replay.png'});
    await page.click('#play');
    await page.click('#play');
    if(await page.locator('#play').innerText()!=='Play')throw Error('Pause failed');
    await page.click('#back');
    await page.setViewportSize({width:390,height:844});
    await page.selectOption('#display','240x240');
    if(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth))throw Error('Replay overflow');
    await page.screenshot({path:'probe-output/replay-small.png',fullPage:true});
    if(errors.length)throw Error(errors.slice(0,4).join(' '));
    await page.unroute('**/*');
    await page.setViewportSize({width:1280,height:800});
    console.log(JSON.stringify({type:'result',replay:'passed',routines:files.length,variations:all.length-files.length,device_profiles:4,bytes:exported.length}));
    await page.route('**/*',async route=>{
        const path=new URL(route.request().url()).pathname;
        if(path==='/')return route.fulfill({contentType:'text/html',body:'<body style="margin:0"><div id="surface"></div></body>'});
        if(path==='/probe.js')return route.fulfill({contentType:'text/javascript',body:await Bun.file('probe.js').text()});
        errors.push(path);return route.abort();
    });
    await page.goto('https://probe.invalid/');
    await page.evaluate(async()=>{const script='/probe.js';await import(script);});
    for(const file of files){
        const {defaults,frames}:Trace=await Bun.file(traces+'/'+file).json();
        if(frames.length<2||!frames.at(-1)?.probing?.verified)throw Error('Incomplete '+file);
        for(const [name,theme] of themes)for(const [width,height] of displays){
            for(const i of frames.keys()){
                const snapshot=frames[i]!;
                const data={width,height,theme,review,snapshot,defaults,verify_controls:true};
                const geometry=await page.evaluate(input=>window.paint(JSON.parse(input)),JSON.stringify(data));
                checks.push({file,i,theme:name,geometry});
                const edge=i===0||i===frames.length-1;
                const capture=name==='light'?
                    width===320||edge&&['hole_centre.json','reference_sphere.json','bolt_circle.json'].includes(file):
                    width===320&&edge&&['hole_centre.json','length_compensation.json','tool_wear.json'].includes(file);
                if(capture){
                    await page.evaluate(()=>new Promise<void>(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve()))));
                    const prefix=name==='light'?'':name+'-';
                    await page.screenshot({path:'probe-output/'+prefix+file.slice(0,-5)+'-'+width+'x'+height+'-'+String(i).padStart(3,'0')+'.png',clip:{x:0,y:0,width,height}});
                }
            }
        }
        console.log(JSON.stringify({type:'progress',file,checks:checks.length}));
    }
    if(errors.length)throw Error(errors.slice(0,4).join(' '));
    await Bun.write('probe-output/checks.json',JSON.stringify(checks));
    console.log(JSON.stringify({type:'summary',checks:checks.length,routines:files.length,themes:themes.size,displays:displays.length}));
}finally{
    await page.close();
    if(!page.isClosed())throw Error('Browser page still open');
    await browser.close();
}
