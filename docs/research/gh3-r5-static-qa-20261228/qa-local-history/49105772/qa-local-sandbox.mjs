// Positive exact sandbox proof from the actual prior local Chromium status format.
const insist=(ok,why)=>{if(!ok)throw Error(why)};
export const CDP_TYPES=new Set(['browser','GPU','renderer','network.mojom.NetworkService','storage.mojom.StorageService','audio.mojom.AudioService']);
const expected=new Map([
 ['Layer 1 Sandbox','SUID'],
 ['PID namespaces','Yes'],
 ['Network namespaces','Yes'],
 ['Seccomp-BPF sandbox','Yes'],
 ['Seccomp-BPF sandbox supports TSYNC','Yes'],
 ['Ptrace Protection with Yama LSM (Broker)','Yes'],
 ['Ptrace Protection with Yama LSM (Non-broker)','Yes']]);
export function validateSandboxText(text){
 insist(typeof text==='string'&&text.length<=4096,'sandbox text absent/oversized');
 const lines=text.split('\n').map(s=>s.replace(/\r$/,'')).filter(s=>s!=='');
 insist(lines[0]==='Sandbox Status'&&lines.at(-1)==='You are adequately sandboxed.'&&lines.length===expected.size+2,'sandbox exact status envelope differs');
 const rows=new Map();
 for(const line of lines.slice(1,-1)){
  const x=line.split('\t');insist(x.length===2&&expected.has(x[0])&&!rows.has(x[0])&&x[1]===expected.get(x[0]),'sandbox row missing, negative, contradictory or unknown');
  rows.set(x[0],x[1]);
 }
 insist(rows.size===expected.size,'sandbox positive row inventory incomplete');
 return Object.fromEntries(rows);
}
export function validateCdpRows(rows,requireRenderer=false){
 insist(Array.isArray(rows)&&rows.length>0&&rows.every(r=>r&&Number.isSafeInteger(r.id)&&r.id>0&&CDP_TYPES.has(r.type)),'unknown/malformed CDP row');
 insist(new Set(rows.map(r=>r.id)).size===rows.length&&rows.filter(r=>r.type==='browser').length===1,'duplicate ID or browser root');
 insist(!requireRenderer||rows.some(r=>r.type==='renderer'),'actual capture renderer absent');
}
export function forbiddenSandboxFlags(args){
 insist(Array.isArray(args)&&args.every(x=>typeof x==='string'),'command line absent');
 return args.filter(x=>/^--(?:no-sandbox|disable-setuid-sandbox|disable-seccomp-filter-sandbox|disable-namespace-sandbox|disable-gpu-sandbox)(?:=|$)/.test(x));
}
