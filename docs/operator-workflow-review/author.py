"""Generate review candidates from the frozen installed screen sources, preserving actions and other layouts."""
from pathlib import Path
from copy import deepcopy
import json
import yaml

OUT = Path(__file__).resolve().parent
PROJECT = OUT.parents[1]
CASES = ['cnc/home','marlin/main','plotter/drawing-preflight','lathe/turning','laser/job-review',
         'printer/run-printer','cnc/work-offset','prusa/control','universal/settings','printer/preferences']

def redesign(case, root):
    nodes = {}
    def index(node):
        nodes[node['id']] = node
        for child in node.get('children', []):
            index(child)
    index(root)
    def get(key): return nodes['n'+str(key)] if isinstance(key,int) else nodes[key]
    def children(key, *items):
        get(key)['children'] = [get(i) if isinstance(i,(str,int)) else i for i in items]
    def caption(key, text):
        item=get(key)
        item['text']=text
        if item['kind']=='button': item.setdefault('a11y',{})['label']=text
    def role(key, name):
        get(key).setdefault('style',{})['text_role']=name
    def button(key, strong=False):
        item=get(key)
        item['layout'].update(height=44,shrink=0)
        item['style'].update(background='accent' if strong else 'raised',
                             foreground='on_accent' if strong else 'foreground',radius=6)
        return item
    def label(key,text):
        return dict(id=key,kind='text',text=text,style=dict(text_role='label',foreground='accent'),
                    layout=dict(height='auto',shrink=0))
    def row(key,*ids):
        items=[button(i) for i in ids]
        for item in items:item['layout'].update(grow=1,basis=0,min_width=0)
        return dict(id=key,kind='container',layout=dict(direction='row',gap=8,shrink=0),children=items)
    def pad(key):
        get(key)['layout'].update(padding=9,gap=5)
        get(key).setdefault('style',{}).update(background='surface',radius=6)
    def footer():
        last=root['children'][-1]
        last['layout']['height']=44
        for item in last['children']: item['layout']['height']=44
    root['layout'].update(padding=10,gap=8)
    get(2)['layout'].update(justify='start',height=34)
    for item in get(2)['children']:
        if item['kind']=='text':item.setdefault('style',{})['text_role']='section'
    footer()
    if case=='cnc/home':
        caption(4,'Mill workspace'); caption(16,'Set up work');caption(17,'Programs');caption(19,'Jog axes')
        children(7,8); children(8,10,11)
        get(8)['layout'].update(direction='row',align='center',gap=12)
        for i in (10,11): get(i)['layout'].pop('width',None)
        for i,name in zip((22,25,28),('X position','Y position','Z position')):caption(i,name)
        for i in (21,24,27): get(i)['layout'].update(basis=0,grow=1,padding=7)
        children(20,21,24,27)
        children(5,6,20,30,label('mode-label','Operate'),row('manual',19,16),row('program',17,18))
        get(30)['layout'].update(basis='auto',grow=0)
        button(19,True); caption(34,'Settings')
    elif case=='marlin/main':
        caption(4,'Printer menu');caption(11,'Print from media');caption(6,'Printer status')
        for i in range(6,14): button(i,i==11)
        children(5,11,8,12,7,9,6,10,13)
        get(5)['layout']['gap']=5
    elif case=='plotter/drawing-preflight':
        caption(4,'Prepare a drawing')
        for panel,head,detail,action,title in [(6,7,8,15,'Align media'),(9,10,11,16,'Inspect pen'),(12,13,14,17,'Set drawing origin')]:
            caption(action,title); button(action); children(panel,action,detail);pad(panel)
        children(5,6,9,12,18);button(18,True);get(5)['layout']['gap']=6
    elif case=='lathe/turning':
        caption(4,'Set up the lathe');caption(6,'Jog X · radial');caption(7,'Jog Z · length')
        children(5,label('position-label','Position the tool'),row('axis-pair',6,7),8,
                 label('tool-label','Tooling and spindle'),row('tool-pair',9,10),11)
        for i in (8,11):button(i)
    elif case=='laser/job-review':
        caption(4,'Review laser job');role(7,'section')
        # Match the coordinate editor's validated controller-index to G54–G59 mapping.
        get(16)['text']='Work coordinates unavailable'
        get(16)['bindings']['text']=('((machine.connection_state == "connected" && machine.work_offset.validity == "known" && '
            'machine.work_offset.value >= 1 && machine.work_offset.value <= 6) ?? false) '
            '? concat("Work coordinates · G", text(53 + machine.work_offset.value)) : "Work coordinates unavailable"')
        caption(17,'Verify material compatibility and extraction.')
        caption(18,'Inspect interlocks, cooling and guards.')
        caption(19,'Check focus, artwork scale and origin.')
        children(12,label('laser-observations','Controller readings'),15,16,label('laser-checks','Physical checks'),17,18,19,row('laser-links',20,21))
        pad(12); children(5,'review-choose-first-file',6,11,12,row('file-links',22,23),24)
        get(5)['layout']['gap']=6
    elif case=='printer/run-printer':
        caption(4,'Print monitor')
        caption(36,'Print status')
        # Preserve visibility and delivery scopes at both levels of the running/paused tree.
        children(35,38,'operator_pause_observed')
        children(52,53,57,54,66,64,80,65)
        for i in (67,70,73,76):
            get(i)['layout'].update(basis={'percent':22},padding=4,gap=1)
        role(53,'section')
        for i in (39,42,45): get(i)['layout'].update(basis={'percent':28},padding=6)
        get(6)['layout']['gap']=5
    elif case=='cnc/work-offset':
        caption(4,'Work coordinates');role(8,'section')
        children(6,8,label('select-label','Switch active work system'),9,13,7,
                 label('origin-label','Change the work origin'),17)
        caption(7,'Inspect coordinate systems')
        for i in [*range(10,13),*range(14,17),7,17]:button(i)
    elif case=='prusa/control':
        caption(4,'Printer controls');caption(6,'Move axes')
        children(5,label('motion-label','Position'),6,label('thermal-label','Temperature and cooling'),
                 row('thermal-pair',7,9),label('calibration-label','Maintenance'),8)
        button(6,True);button(8)
    elif case=='universal/settings':
        caption(4,'Settings');caption(18,'Panel preferences')
        children(5,label('controller-label','Controller'),row('controller',8,7),17,19,
                 label('panel-label','Panel and network'),row('panel',10,12),row('network',11,18),
                 'ethernet-settings','raspberry-login-settings',13,label('service-label','Service and reference'),21,20,14,22)
        for i in (17,19,13,21,20,22):button(i)
        get(5)['layout']['gap']=5
    elif case=='printer/preferences':
        caption(4,'Panel preferences');caption(13,'Current jog increment (mm)');role(14,'metric')
        caption(6,'Choose a jog increment (mm)')
        caption(15,'Applies to movement for this session.')
        caption(16,'Test feedback sound')
        children(5,12,6,7,15,label('feedback-label','Sound'),16)
        for i in range(8,12):
            button(i)['layout'].update(grow=1,basis=0,min_width=0)
        button(16);pad(12)
    return root

if __name__=='__main__':
    for case in CASES:
        source=OUT/'baseline'/(case+'.yaml')
        doc=yaml.load(source.read_bytes(),Loader=yaml.CSafeLoader)
        variant=dict(shape='rect',min_width=480,max_width=480,min_height=480,max_height=480,
                     priority=90,root=redesign(case,deepcopy(doc['root'])))
        doc.setdefault('variants',[]).append(variant)
        out=OUT/(case+'.yaml');out.parent.mkdir(exist_ok=True)
        data=json.dumps(doc,ensure_ascii=False,separators=(',',':')).encode()
        assert len(data)<=262144, (case,len(data))
        out.write_bytes(data)
