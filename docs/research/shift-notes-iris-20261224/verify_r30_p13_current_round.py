"""R30-P13: exact current-source static acceptance only. Never edits YAML."""
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
CURRENT=ROOT/'examples/interface-sets/plotter/job-review.yaml'
CURRENT_SHA='1706bd04694962a76f930fd3f6d2a43592b5438b987f8dee569e31612a948216'
DRIFT_SHA='876337b3fd71f16432f3081fce07ced244daac8ee4ccc5dfbb5ad40c90625ad0'
N7_SHA='50f9a6668cc4a630f5a90cb4801ef16902bebbfcbfdb587e40c6c9104c887763'
SELECTOR='\n  -\n    priority: 10\n    shape: "round"\n    min_width: 320\n    root:\n'

def require(ok, message):
    if not ok: raise ValueError(message)

def sha(body):
    return hashlib.sha256(body).hexdigest()

def read(path, max_bytes, expected=None):
    path=Path(path)
    fd=os.open(path, os.O_RDONLY|os.O_CLOEXEC|os.O_NOFOLLOW)
    with os.fdopen(fd,'rb') as f:
        a=os.fstat(f.fileno())
        require(stat.S_ISREG(a.st_mode) and a.st_uid==os.getuid() and 0<a.st_size<=max_bytes,
                'wrong regular source owner/size')
        body=f.read(max_bytes+1);z=os.fstat(f.fileno())
    require(a.st_dev==z.st_dev and a.st_ino==z.st_ino and a.st_mtime_ns==z.st_mtime_ns
            and a.st_size==z.st_size==len(body),'source changed during read')
    require(expected is None or sha(body)==expected,'exact source revision no longer current')
    return body

def selected_round_span(text):
    require(text.count(SELECTOR)==1,'ambiguous 360 round selector')
    a=text.index(SELECTOR);b=text.find('\n  -\n',a+len(SELECTOR))
    require(b>a,'missing following variant boundary')
    return a,b

def selected_node_span(section,node_id):
    lines=section.splitlines(True)
    hits=[i for i,line in enumerate(lines) if re.fullmatch(r' *id: "'+re.escape(node_id)+r'"\s*',line)]
    require(len(hits)==1,'ambiguous stable node in selected round variant')
    i=hits[0];indent=len(lines[i])-len(lines[i].lstrip(' '));mark=' '*(indent-2)+'-'
    starts=[n for n in range(i) if lines[n].rstrip()==mark]
    ends=[n for n in range(i+1,len(lines)) if lines[n].strip() and len(lines[n])-len(lines[n].lstrip(' '))<indent]
    require(bool(starts) and bool(ends),'node sibling boundaries missing')
    return len(''.join(lines[:starts[-1]])),len(''.join(lines[:ends[0]]))

def prospective_current_variant_delta(current):
    require(sha(current)==CURRENT_SHA,'current canonical source drift; reconcile owner again')
    text=current.decode('utf-8')
    a,b=selected_round_span(text)
    local=text[a:b];n0,n1=selected_node_span(local,'n7');n7=local[n0:n1]
    require(sha(n7.encode())==N7_SHA,'current filename node source drift')
    require(n7.count('wrap: "word"')==1 and n7.count('max_lines: 2')==1,'expected filename layout missing')
    revised=n7.replace('wrap: "word"','wrap: "char"').replace('max_lines: 2','max_lines: 3')
    return (text[:a+n0]+revised+text[a+n1:]).encode('utf-8')

def validate_candidate(current, candidate):
    expect=prospective_current_variant_delta(current)
    require(candidate==expect,'candidate changed more than the two approved round n7 fields')
    return {
        'stable_id':'R30-P13','source_sha256':sha(current),'prospective_sha256':sha(candidate),
        'source_scope_verified':True,'canonical_yaml_changed':False,
        'actual_native_or_visual_qualification':False,
        'current_typed_n8_key_value_and_empty_idle_guard_preserved':True,
        'all_other_bytes_preserved':True,
        'new_candidate_status':'source scope only, do not apply until actual current-baseline visual acceptance'
    }

if __name__=='__main__':
    require(sha(read(HERE/'R30-P13-CURRENT-SOURCE-DRIFT-20261228.json',10000))==DRIFT_SHA,'drift evidence changed')
    b=read(CURRENT,200000,CURRENT_SHA)
    require(len(sys.argv)<=2,'usage: verify_r30_p13_current_round.py [candidate.yaml]')
    x=read(Path(sys.argv[1]),200000) if len(sys.argv)==2 else prospective_current_variant_delta(b)
    print(json.dumps(validate_candidate(b,x),sort_keys=True))
