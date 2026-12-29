// Exact GH3 local static page QA; this module deliberately cannot launch a browser.
// A separately qualified owner-only guarded sandbox and private context must
// provide the Page object. Never pass a user's live tab/profile.
import {open,lstat,realpath} from 'node:fs/promises';
import {constants as fs} from 'node:fs';
import {createHash} from 'node:crypto';
import {createServer} from 'node:http';
import path from 'node:path';
const sha=body=>createHash('sha256').update(body).digest('hex');
const insist=(ok,why)=>{if(!ok)throw Error(why)};
export function allowed(raw,method,origin,manifest){
  if(!['GET','HEAD'].includes(method))return false;
  if(raw===manifest.favicon)return true;
  let u;try{u=new URL(raw)}catch{return false;}
  return u.origin===origin&&!u.search&&!u.hash&&
    Object.hasOwn(manifest.files,u.pathname)&&raw===origin+u.pathname;
}
export async function bindExact(root,manifest){
  const exact=new Map();
  const rootAbs=path.resolve(root);
  insist(await realpath(rootAbs)===rootAbs,'root alias');
  for(const [url,member] of Object.entries(manifest.files)){
    const full=path.resolve(rootAbs,member.file);
    insist(full.startsWith(rootAbs+path.sep),'outer path');
    let current=rootAbs;
    for(const segment of path.relative(rootAbs,full).split(path.sep)){
      current=path.join(current,segment);
      insist(!(await lstat(current)).isSymbolicLink(),'input alias '+member.file);
    }
    const handle=await open(full,fs.O_RDONLY|fs.O_NOFOLLOW|fs.O_NONBLOCK);
    let bytes;
    try{
      const before=await handle.stat();
      insist(before.isFile()&&before.size<=1024*1024,'input type/size '+member.file);
      bytes=await handle.readFile();
      const after=await handle.stat();
      insist(before.dev===after.dev&&before.ino===after.ino&&before.size===after.size&&before.mtimeMs===after.mtimeMs,'input changed '+member.file);
      insist(sha(bytes)===member.sha256,'input digest '+member.file);
    }finally{await handle.close();}
    exact.set(url,{bytes,mime:member.mime});
  }
  const refused=[];
  const server=createServer((req,res)=>{
    const entry=exact.get(req.url);
    if(!entry||!['GET','HEAD'].includes(req.method)){
      refused.push({method:req.method,url:req.url});
      res.writeHead(404);res.end();return;
    }
    res.writeHead(200,{'content-type':entry.mime,'cache-control':'no-store',
      'content-security-policy':"default-src 'none'; img-src 'self' data:; script-src 'unsafe-inline'; style-src 'unsafe-inline'; object-src 'none'; base-uri 'none'; form-action 'none'"});
    res.end(req.method==='HEAD'?undefined:entry.bytes);
  });
  await new Promise((ok,no)=>{server.once('error',no);server.listen(0,'127.0.0.1',ok)});
  return {origin:'http://127.0.0.1:'+server.address().port,refused,
    close:()=>new Promise((ok,no)=>server.close(e=>e?no(e):ok()))};
}
export async function inspectGh3(page,origin,manifest){
  const refused=[],errors=[],observations=[];
  const route=async r=>{
    const request=r.request();
    if(!allowed(request.url(),request.method(),origin,manifest)){
      refused.push({url:request.url(),method:request.method()});await r.abort();return;
    }
    await r.continue();
  };
  const onError=e=>errors.push(String(e));
  const onConsole=m=>{if(m.type()==='error')errors.push(m.text())};
  await page.route('**/*',route);
  page.on('pageerror',onError);page.on('console',onConsole);
  try{
    for(const size of [{width:1440,height:900},{width:390,height:844}]){
      await page.setViewportSize(size);
      await page.goto(origin+'/',{waitUntil:'load'});
      await page.evaluate(()=>Promise.all([...document.querySelectorAll('article img')].map(i=>i.decode())));
      const rows=await page.evaluate(pairs=>pairs.map(pair=>{
        const article=document.getElementById('ref-'+pair.code);
        if(!article)throw Error('Missing '+pair.code);
        const [before,after]=article.querySelectorAll('.match figure');
        const rect=e=>{const b=e.getBoundingClientRect();return [b.x,b.y,b.width,b.height]};
        const info=e=>{const im=e.querySelector('img');return {url:new URL(im.src).pathname,natural:[im.naturalWidth,im.naturalHeight],rect:rect(e),image:rect(im)}};
        const region=after.querySelector('.region');
        return {code:pair.code,before:info(before),after:info(after),
          regionDefault:getComputedStyle(region).display,
          pageOverflow:document.documentElement.scrollWidth>document.documentElement.clientWidth};
      }),manifest.pairs);
      insist(rows.length===6&&await page.locator('article').count()===6,'pair count');
      for(let i=0;i<rows.length;i++){
        const row=rows[i],pair=manifest.pairs[i],natural=pair.size.split('x').map(Number);
        insist(row.before.url===pair.before&&row.after.url===pair.after,'image identity '+row.code);
        insist(JSON.stringify(row.before.natural)===JSON.stringify(natural)&&JSON.stringify(row.after.natural)===JSON.stringify(natural),'dimensions '+row.code);
        const [bx,by,bw]=row.before.rect,[ax,ay,aw]=row.after.rect;
        insist(bx<ax&&Math.abs(by-ay)<1&&Math.abs(bw-aw)<1&&bw>30,'side-by-side '+row.code);
        insist(!row.pageOverflow&&row.regionDefault==='none','default layout '+row.code);
      }
      const switcher=page.locator('#regions');
      await switcher.click();
      insist(await switcher.getAttribute('aria-pressed')==='true','region toggle state');
      const regions=await page.evaluate(pairs=>pairs.map(pair=>{
        const article=document.getElementById('ref-'+pair.code);
        const b=article.querySelector('.after img').getBoundingClientRect();
        const r=article.querySelector('.region').getBoundingClientRect();
        return [r.x-b.x,r.y-b.y,r.width,r.height,b.width,b.height];
      }),manifest.pairs);
      for(let i=0;i<regions.length;i++){
        const [x,y,w,h,iw,ih]=regions[i],pair=manifest.pairs[i];
        const [sw,sh]=pair.size.split('x').map(Number),[a,b,c,d]=pair.bbox;
        for(const [actual,expected] of [[x,iw*a/sw],[y,ih*b/sh],[w,iw*(c-a)/sw],[h,ih*(d-b)/sh]])
          insist(Math.abs(actual-expected)<2.1,'region geometry '+pair.code);
      }
      await switcher.click();
      insist(await switcher.getAttribute('aria-pressed')==='false','region reset');
      // Exercise every exact image by keyboard and verify complete image + focus return.
      for(const pair of manifest.pairs){for(const side of ['before','after']){
        const b=page.locator('#ref-'+pair.code+' .zoom.'+side);
        await b.focus();await b.press('Enter');
        const d=page.locator('#viewer');insist(await d.evaluate(e=>e.open),'dialog open');
        const full=page.locator('#full');await full.evaluate(e=>e.decode());
        insist(await full.evaluate(e=>new URL(e.src).pathname)===pair[side],'dialog source');
        insist(await full.evaluate(e=>e.naturalWidth>0&&e.naturalHeight>0),'dialog native image');
        await page.keyboard.press('Escape');
        insist(!await d.evaluate(e=>e.open),'Escape closes');
        insist(await b.evaluate(e=>document.activeElement===e),'focus returned');
      }}
      observations.push({size,rows,regions,dialog_checks:12});
    }
    insist(refused.length===0&&errors.length===0,'unexpected browser request/error '+JSON.stringify({refused,errors}));
    return {scope:'actual interactive static-review HTML only',observations,refused,errors};
  }finally{
    page.off('pageerror',onError);page.off('console',onConsole);
    await page.unroute('**/*',route);
  }
}
