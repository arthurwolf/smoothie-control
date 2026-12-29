// Actual browser owner for the existing GH3 static review harness. No user tab.
import {readFileSync,writeFileSync,realpathSync,lstatSync,readlinkSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {bindExact,inspectGh3,allowed} from './qa-screenshot-r2.mjs';
import {validateSandboxText,validateCdpRows,forbiddenSandboxFlags} from './qa-local-sandbox.mjs';
const here=path.dirname(fileURLToPath(import.meta.url));
const work='/media/arthur/tmp/iris-gh3-local-r3',actual=work+'/actual';
const capture=here+'/browser-capture-r2-20261228';
const browserPath='/snap/chromium/3622/usr/lib/chromium-browser/chrome';
const py='/usr/bin/python3';
const insist=(ok,why)=>{if(!ok)throw Error(why)};
// Same deliberate hard HOLD as the Python outer/worker/session. No direct
// caller path is allowed pending reviewed process and full runtime qualification.
insist(false,'HOLD: private process network and full approved browser runtime custody absent');
const save=(name,x)=>writeFileSync(actual+'/'+name,JSON.stringify(x,null,2)+'\n',{flag:'wx',mode:0o600});
const runGuard=(script,args)=>{
 const q=Bun.spawnSync(['/usr/bin/timeout','--kill-after=2s','10s',py,'-I','-S','-B',here+'/'+script,...args],{stdout:'pipe',stderr:'pipe'});
 insist(q.exitCode===0,'actual local guard refused: '+q.stderr.toString().slice(-500));
 return JSON.parse(q.stdout.toString());
};
insist(process.env.IRIS_GH3_LOCAL_APPROVED==='1'&&process.env.IRIS_GH3_PRIVATE_SESSION==='1'&&process.getuid()===1000,'exact private session required');
for(const [k,n] of Object.entries({HOME:'home',TMPDIR:'tmp',XDG_CONFIG_HOME:'config',XDG_CACHE_HOME:'cache',XDG_DATA_HOME:'data',XDG_RUNTIME_DIR:'runtime'}))
 insist(process.env[k]===actual+'/'+n&&realpathSync(process.env[k])===process.env[k],'private '+k+' mismatch');
insist(!process.env.DISPLAY&&!process.env.WAYLAND_DISPLAY&&!process.env.SSH_AUTH_SOCK,'user desktop or agent credential environment present');
insist(/^unix:path=\/media\/arthur\/tmp\/iris-gh3-local-r3\/actual\/browser-bus\.sock(?:,guid=[0-9a-f]{32})?$/.test(process.env.DBUS_SESSION_BUS_ADDRESS??''),'exact private bus required');
const lane=runGuard('qa-local-guard.py',['lane']);
const boundary=JSON.parse(readFileSync(work+'/NETWORK-BOUNDARY.json','utf8'));
insist(boundary.state==='actual_loopback_only_process_namespace_verified'&&boundary.hostNet!==boundary.sessionNet&&readlinkSync('/proc/self/ns/net')===boundary.sessionNet,'actual outer network namespace proof absent');
insist(lane.affinity.length===1&&lane.affinity[0]===0,'actual CPU0 lane required');
const input=readFileSync(here+'/QA-INPUT.json');
insist(createHash('sha256').update(input).digest('hex')==='181331b53656460dd548d82bbce1e483e03639c43e045cfd51c90d656310c9b2','exact QA input changed');
const manifest=JSON.parse(input);
const {chromium}=await import('/home/arthur/.bun/install/cache/playwright-core@1.56.1@@@1/index.mjs');
let server,browser,ctx,diagnostic,receipt;
try {
 server=await bindExact(path.dirname(here),manifest);
 browser=await chromium.launch({executablePath:browserPath,chromiumSandbox:true,headless:true,args:['--disable-dev-shm-usage','--use-gl=angle','--use-angle=vulkan','--enable-features=Vulkan','--ozone-platform=headless','--no-proxy-server']});
 const cdp=await browser.newBrowserCDPSession();
 const command=await cdp.send('Browser.getBrowserCommandLine');
 const forbidden=forbiddenSandboxFlags(command.arguments);
 const profiles=command.arguments.filter(x=>x.startsWith('--user-data-dir=')).map(x=>x.slice('--user-data-dir='.length));
 insist(profiles.length===1&&profiles[0].startsWith(actual+'/tmp/')&&realpathSync(profiles[0])===profiles[0]&&lstatSync(profiles[0]).uid===1000&&(lstatSync(profiles[0]).mode&0o777)===0o700,'actual browser profile not private');
 insist(forbidden.length===0&&command.arguments.includes('--remote-debugging-pipe')&&command.arguments.some(x=>/^--headless(?:=|$)/.test(x))&&browser.version()==='159.0.8154.112','actual Chromium flags/version refused');
 save('browser-launch.json',{version:browser.version(),executable:browserPath,chromiumSandbox:true,forbidden,profile:profiles[0],privateProfile:true,headless:true});
 const custody=async label=>{
  const rows=(await cdp.send('SystemInfo.getProcessInfo')).processInfo.map(x=>({id:x.id,type:x.type}));
  const n='cdp-'+label+'.json';save(n,rows);validateCdpRows(rows,label!=='before');
  const q=Bun.spawnSync(['/usr/bin/timeout','--kill-after=2s','10s',py,'-I','-S','-B',here+'/qa-local-custody.py',actual+'/'+n],{stdout:'pipe',stderr:'pipe'});
  writeFileSync(actual+'/custody-'+label+'.json',q.stdout,{flag:'wx',mode:0o600});
  writeFileSync(actual+'/custody-'+label+'.stderr',q.stderr,{flag:'wx',mode:0o600});
  const x=JSON.parse(q.stdout.toString());
  insist(q.exitCode===0&&x.passed===true&&x.original_guard?.exit===0,'exact actual browser custody refused');
 };
 await custody('before');
 diagnostic=await browser.newContext({serviceWorkers:'block'});
 await diagnostic.route('**/*',r=>r.abort());await diagnostic.routeWebSocket('**/*',ws=>ws.close());
 const probe=await diagnostic.newPage();
 await probe.goto('chrome://sandbox',{waitUntil:'domcontentloaded',timeout:10000});
 const sandbox=await probe.locator('body').innerText();
 const sandboxRows=validateSandboxText(sandbox);
 save('browser-sandbox.json',{sandbox,sandboxRows,passed:true,chromiumSandbox:true});
 await diagnostic.close();diagnostic=undefined;
 ctx=await browser.newContext({serviceWorkers:'block'});
 const unexpected=[];
 await ctx.route('**/*',async r=>{
  const q=r.request();if(!allowed(q.url(),q.method(),server.origin,manifest)){unexpected.push({url:q.url(),method:q.method()});await r.abort();return;}await r.continue();
 });
 await ctx.routeWebSocket('**/*',ws=>{unexpected.push({url:ws.url(),method:'WS'});ws.close();});
 const page=await ctx.newPage();page.setDefaultTimeout(5000);page.setDefaultNavigationTimeout(10000);
 await page.goto(server.origin+'/',{waitUntil:'load'});
 insist(unexpected.length===0&&server.refused.length===0,'unexpected pre-capture request');
 await custody('pre-capture');
 const r=await inspectGh3(page,server.origin,manifest,capture);
 await custody('post-capture');
 insist(ctx.pages().length===1&&unexpected.length===0&&server.refused.length===0&&r.refused.length===0&&r.errors.length===0,'unexpected page, route, browser or server error');
 insist(r.observations.length===2&&r.observations.every(x=>x.dialog_checks===12&&x.screenshots.length===2),'missing real review QA or capture');
 receipt={...r,origin:server.origin,privateContext:true,sourceScope:'static review HTML only, no native product or machine operation',unexpected,serverRefused:server.refused,browserClosed:false,serverClosed:false};
} finally {
 try{if(diagnostic)await diagnostic.close();if(ctx)await ctx.close();}
 finally{
  try{if(browser){await browser.close();if(receipt)receipt.browserClosed=true;}}
  finally{if(server){await server.close();if(receipt)receipt.serverClosed=true;}}
 }
}
insist(receipt?.browserClosed===true&&receipt.serverClosed===true,'actual browser/server close unverified');
save('RESULT.json',receipt);
