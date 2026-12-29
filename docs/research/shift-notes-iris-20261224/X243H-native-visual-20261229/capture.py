import hashlib,json,os,sys,time,urllib.parse
from pathlib import Path
from playwright.sync_api import sync_playwright
from PIL import Image, ImageChops

ROOT=Path('/home/arthur/dev/smoothieware/smoothie-control')
ART=ROOT/'docs/research/shift-notes-iris-20261224/X243H-cloud-printer-home-job-20261229'
BUNDLE=Path('/media/arthur/tmp/iris-control-nt1-visual.KnRlnq/ng2-bundle/capture.js')
OUT=Path(sys.argv[1]).resolve(strict=True)
EXPECTED={
 'live':(ROOT/'examples/interface-sets/printer/home.yaml','765bc1cb3439e06bab0743444b3a2c137398f656281105c920e8cb5b03158e05'),
 'before':(ART/'home.yaml','765bc1cb3439e06bab0743444b3a2c137398f656281105c920e8cb5b03158e05'),
 'after':(ART/'candidate/home.yaml','3e0594e71fa3eb9031202d29b0d1a9940a18d4911228203404b43e9cf4f92d9a'),
 'theme':(ROOT/'examples/interface-sets/printer/theme.yaml','0c50a08300d9818d2f4efc245176bb38dbde59c0b6a01976adcf6f7def3efe74'),
 'bundle':(BUNDLE,'a683decb996525e88c4a7142c36f03bc04c6ea164a2af87a4d1a444ba446c10f'),
 'engine':(ROOT/'packages/core/generated/engine.mjs','cb2ddc79715d61ffed5d895b7fe601e30f7f7813e1907af110edfb324f020c8a'),
 'compiler':(ROOT/'packages/core/generated/screen_compiler.wasm','2529af88135dd4504c55882b0ebe82024bafd5aae678baeb179755e5175c7273'),
 'capture':(ROOT/'web/scripts/screen-review-capture.ts','4c7c3ba70f6566d35adb7613ba1ea78350b06dc6648ad00bdaf09785d0d042fa'),
 'tokens':(ROOT/'web/src/styles/tokens.css','ca63e7a76b1aa618b03e04f86966aefcb3a550f61ada741e2b81c57ad202b456'),
 'shell':(ROOT/'web/src/styles/shell.css','ebff13c9846cbf375bd9c0680e74b3c055797b971612139e95816dce3ce36612'),
}
def sha(b): return hashlib.sha256(b).hexdigest()
def pins():
    vals={k:sha(p.read_bytes()) for k,(p,_h) in EXPECTED.items()}
    if vals!={k:h for k,(_p,h) in EXPECTED.items()}: raise RuntimeError('source hash drift')
    return vals

def assert_gate():
    if os.sched_getaffinity(0)!={0}:raise RuntimeError('CPU pin missing')
    group=Path('/proc/self/cgroup').read_text().strip().split(':',2)[2]
    if '/background-work.slice/background-work-dot1.slice/' not in group or not group.endswith('.service'):raise RuntimeError('not in assigned lane1')
    for f in (group,group.rsplit('/',1)[0]):
        q,p=(Path('/sys/fs/cgroup')/f.lstrip('/')/'cpu.max').read_text().split()
        if q=='max' or int(q)>int(p):raise RuntimeError('CPU quota')
    return group

before=pins(); group=assert_gate(); started=time.time()
CSS=EXPECTED['tokens'][0].read_text()+'\n'+EXPECTED['shell'][0].read_text()
HTML='<!doctype html><html><head><meta charset="utf-8"><link rel="stylesheet" href="/scene.css"><style>html,body{margin:0;background:#000}*,*::before,*::after{box-sizing:border-box}</style></head><body><main id="review-scene" class="runtime-scene"></main><script type="module" src="/capture.js"></script></body></html>'
origin='http://127.0.0.1:39876'; reads={}; errors=[]; records=[]; pairs=[]

# Fulfill every request in the private browser context; no external transfer.
def route_handler(route):
    u=urllib.parse.urlsplit(route.request.url)
    if u.scheme!='http' or u.netloc!='127.0.0.1:39876' or route.request.method!='GET':
        errors.append('Blocked unexpected origin or method');route.abort();return
    if u.path=='/':return route.fulfill(status=200,content_type='text/html',body=HTML)
    if u.path=='/capture.js':return route.fulfill(status=200,content_type='text/javascript',body=BUNDLE.read_bytes())
    if u.path=='/scene.css':return route.fulfill(status=200,content_type='text/css',body=CSS)
    if u.path!='/content':return route.fulfill(status=404,body='Unavailable')
    paths=urllib.parse.parse_qs(u.query).get('path',[])
    if len(paths)!=1:errors.append('Unexpected content key');route.abort();return
    path=paths[0];shared=path.startswith('shared/');base=(ROOT/('examples/shared-screens' if shared else 'examples/interface-sets/printer')).resolve()
    target=(base/(path[7:] if shared else path)).resolve()
    if not target.is_relative_to(base) or not target.is_file():
        errors.append('Missing/escaped content '+path);route.abort();return
    data=target.read_bytes(); reads[str(target)]={'sha256':sha(data),'bytes':len(data)}
    import mimetypes
    route.fulfill(status=200,content_type=mimetypes.guess_type(target)[0] or 'application/octet-stream',body=data)

def compare(b,a,key):
    with Image.open(OUT/b['file']) as im1,Image.open(OUT/a['file']) as im2:
        diff=ImageChops.difference(im1.convert('RGB'),im2.convert('RGB'));bbox=diff.getbbox()
    p={'case':key,'different':bbox is not None,'difference_bbox':bbox,'before_job':b['job'],'after_job':a['job'],'node_count_before':b['node_count'],'node_count_after':a['node_count']}
    if b['job']['id']!=a['job']['id'] or b['job']['bounds']!=a['job']['bounds'] or b['job']['clip']!=a['job']['clip']:raise RuntimeError('Job control geometry changed')
    if key.endswith('-valid') and bbox:raise RuntimeError('Valid controls changed pixels')
    if '-wrong-unit' in key and b['job']['clip']['height']>0 and not bbox:raise RuntimeError('Visible wrong-unit caption did not change pixels')
    return p

def get_case(width,height,shape,mode,version,page):
    unit='percent' if mode=='valid' else 'rpm'; value=42.4 if mode=='valid' else 88
    snapshot={'session_id':1,'connection_epoch':1,'connection_state':'connected','machine_state':'Idle','timestamp':1000,'status_observed_at':1000,'capabilities':{},'axes':{},'outputs':{},'temperatures':{},'alarms':[],'job':{'state':'running','percent':{'value':value,'unit':unit,'validity':'known','observed_at':1000}},'interface_profile':{'status':'ready','source':'synthetic','printer':True,'extruder':False,'devices':[]}}
    request={'path':'home.yaml','source':EXPECTED[version][0].read_text(),'theme':EXPECTED['theme'][0].read_text(),'parameters':{},'controls':'cross','viewport':{'width':width,'height':height,'shape':shape,'orientation':'landscape','density':1,'scale':1,'safe_insets':{'top':0,'bottom':0,'left':0,'right':0}},'machine':snapshot,'runtime_initial_only':True}
    if mode=='wrong-unit-focused':
        request.pop('runtime_initial_only'); request['focus_replay']={'from':'n9','step':'focus_next','source':'button'}
    page.set_viewport_size({'width':width,'height':height})
    frame=page.evaluate('(req)=>window.captureSmoothieControlReviewFrame(req)',request)
    assert (frame['viewport']['width'],frame['viewport']['height'],frame['viewport']['shape'])==(width,height,shape)
    jobs=[n for n in frame['nodes'] if n.get('kind')=='button' and n.get('text','').startswith('Job')]
    if len(jobs)!=1:raise RuntimeError(f'Expected one Job control, got {len(jobs)}')
    job={k:jobs[0].get(k) for k in ('id','text','bounds','clip','interaction','a11y')}
    if mode=='wrong-unit-focused' and frame.get('focus_id')!=job['id']:raise RuntimeError('Focus replay did not reach Job')
    expected='Job · 42%' if mode=='valid' else ('Job · 88%' if version=='before' else 'Job running')
    if job['text']!=expected:raise RuntimeError(f'Job caption mismatch: {job["text"]!r} vs {expected!r}')
    key=f'{width}x{height}-{shape}-{mode}'
    name=f'{key}-{version}.png'; png=page.locator('#review-scene').screenshot(path=str(OUT/name),type='png',animations='disabled',scale='css',timeout=10000)
    with Image.open(OUT/name) as img:
        if img.size!=(width,height) or len(img.getcolors(maxcolors=width*height))<=1:raise RuntimeError('Frame invalid or blank')
    print(name,'actual pixels and job',job['text'],flush=True)
    return {'file':name,'sha256':sha(png),'width':width,'height':height,'shape':shape,'mode':mode,'version':version,'job':job,'node_count':len(frame['nodes']),'frame':frame}

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/google-chrome-stable',headless=True,chromium_sandbox=True,timeout=20000,args=['--disable-dev-shm-usage','--disable-gpu','--disable-accelerated-2d-canvas','--disable-background-networking','--disable-crash-reporter','--disable-breakpad','--disable-sync','--disable-preconnect','--renderer-process-limit=1','--host-resolver-rules=MAP * ~NOTFOUND','--no-first-run'])
    try:
        context=browser.new_context(device_scale_factor=1,service_workers='block',viewport={'width':800,'height':480},reduced_motion='reduce')
        context.route('**/*',route_handler)
        page=context.new_page();page.on('pageerror',lambda e:errors.append(str(e)))
        page.goto(origin+'/',wait_until='domcontentloaded',timeout=25000)
        page.wait_for_function("typeof window.captureSmoothieControlReviewFrame==='function'",timeout=20000)
        cases=[(800,480,'rect','wrong-unit'),(800,480,'rect','valid'),(640,172,'rect','wrong-unit'),(256,144,'rect','wrong-unit'),(360,360,'round','wrong-unit'),(240,240,'round','wrong-unit'),(480,220,'rect','wrong-unit'),(256,144,'rect','valid'),(240,240,'round','wrong-unit-focused')]
        focused_hold=None
        for w,h,s,mode in cases:
            try:
                b=get_case(w,h,s,mode,'before',page);a=get_case(w,h,s,mode,'after',page);records.extend([b,a]);pairs.append(compare(b,a,f'{w}x{h}-{s}-{mode}'))
            except Exception as e:
                if mode!='wrong-unit-focused':raise
                focused_hold=repr(e);print('Focused 240 contrast held:',focused_hold,flush=True)
        if errors:raise RuntimeError('Unexpected browser errors: '+str(errors))
        context.close()
    finally:browser.close()
if pins()!=before or any(sha(Path(p).read_bytes())!=v['sha256'] for p,v in reads.items()):raise RuntimeError('source/asset drift after capture')
with (OUT/'receipt.json').open('x') as f: json.dump({'scope':'Actual offline authored printer Home scene; synthetic wrong-unit percent, no device or input; Chromium render only','source_start':before,'source_end':pins(),'kernel_group':group,'timestamp_start':started,'timestamp_end':time.time(),'browser_version':browser.version,'reads':reads,'records':records,'pairs':pairs,'focused_240_hold':focused_hold,'errors':errors},f,indent=2)
