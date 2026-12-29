// Diagnostic instrumentation for the isolated F01 simulated run only.
// A sink is opt-in, create-new, mode 0600; no command text or payload is written.
// Trace classification is independent of the service parser and proves no state.
use std::{fs::{File,OpenOptions},io::Write,time::{Instant,SystemTime,UNIX_EPOCH}};
#[cfg(unix)]
use std::os::unix::fs::OpenOptionsExt;
use ring::digest::{digest,SHA256};

const MAX_EVENTS:usize=16384;
const MAX_LINE:usize=512;
pub(super) struct Trace {
    file:Option<File>,
    origin:Instant,
    connection:u64,
    send:u64,
    read:u64,
    events:usize,
    prefix:Vec<u8>,
    overflow:bool,
}
fn kind(text:&str)->&'static str {
    match text.trim(){
        "get status"=>"get_status","?"=>"status_realtime","M27"=>"M27","progress"=>"progress",
        "M24"=>"M24","M105"=>"M105","M114"=>"M114","M119"=>"M119","G28.6"=>"G28.6",
        _=>if text.starts_with("M23 "){ "M23" }else{"other"},
    }
}
fn classify(line:&[u8])->&'static str {
    let s=line.strip_suffix(b"\r").unwrap_or(line);
    if s==b"ok"{return "ok"}
    if s.starts_with(b"ok "){return "ok_with_payload"}
    if s==b"Done printing file"||s==b"Done printing file."{return "file_done"}
    if s==b"Not currently playing"||s==b"Not SD printing"{return "file_not_playing"}
    if s==b"File selected"{return "file_selected"}
    if s==b"File size is unknown"{return "file_size_unknown"}
    if s.starts_with(b"SD printing byte "){return "file_bytes"}
    if s.starts_with(b"SD print is paused at "){return "file_paused"}
    if s.starts_with(b"file: ")&&s.windows(14).any(|w|w==b"elapsed time: "){return "file_named_timing_shape"}
    if s.starts_with(b"ALARM:")||s==b"!!"{return "alarm"}
    if s.starts_with(b"error:"){return "error"}
    let s=s.strip_prefix(b"<").unwrap_or(s);
    if s.starts_with(b"Idle|"){return "status_idle_shape"}
    if s.starts_with(b"Run|"){return "status_run_shape"}
    if s.starts_with(b"Hold|")||s.starts_with(b"Hold:"){return "status_hold_shape"}
    "other"
}
impl Trace {
    pub fn new()->Self {
        let file=None;
        Self{file,origin:Instant::now(),connection:0,send:0,read:0,events:0,prefix:Vec::new(),overflow:false}
    }
    fn event(&mut self,event:&str,kind:&str,bytes:usize,hash:&str) {
        if self.events>=MAX_EVENTS||self.file.is_none(){return}
        self.events+=1;
        let unix_us=SystemTime::now().duration_since(UNIX_EPOCH).map_or(0,|t|t.as_micros());
        let f=self.file.as_mut().expect("checked file");
        if writeln!(f,"{{\"seq\":{},\"unix_us\":{},\"mono_us\":{},\"connection\":{},\"send\":{},\"read\":{},\"event\":\"{}\",\"kind\":\"{}\",\"bytes\":{},\"sha256\":\"{}\"}}",
            self.events,unix_us,self.origin.elapsed().as_micros(),self.connection,self.send,self.read,event,kind,bytes,hash).is_err(){self.file=None;}
    }
    pub fn opened(&mut self,board:&bench_client::binding::Instance){
        // Only a positively pinned, successfully opened exact local simulator.
        if !board.exact{return}
        #[cfg(unix)]
        if self.file.is_none() && self.connection==0 {
            self.file=std::env::var_os("IRIS_SIM_WIRE_TRACE").and_then(|p|OpenOptions::new().write(true).create_new(true).mode(0o600).open(p).ok());
        }
        if self.file.is_none(){return}self.connection+=1;self.send=0;self.read=0;self.prefix.clear();self.overflow=false;self.event("open","none",0,"")}
    pub fn closed(&mut self){if self.file.is_none(){return}self.event("close","none",0,"");self.prefix.clear();self.overflow=false;}
    pub fn write(&mut self,text:&str){if self.file.is_none(){return}self.send+=1;let h=bench_storage::digest_hex(digest(&SHA256,text.as_bytes()));self.event("send_returned",kind(text),text.len(),&h)}
    pub fn error(&mut self,kind:&str){self.event("transport_error",kind,0,"")}
    pub fn receive(&mut self,bytes:&[u8]){
        if self.file.is_none(){return}
        self.read+=1;self.event("payload","fragment",bytes.len(),"");
        for &byte in bytes{
            if byte==b'\n'{
                let tag=if self.overflow{"line_overflow"}else{classify(&self.prefix)};
                let n=self.prefix.len();
                self.event("line",tag,n,"");
                self.prefix.clear();self.overflow=false;
            }else if !self.overflow{
                if self.prefix.len()<MAX_LINE{self.prefix.push(byte)}else{self.overflow=true}
            }
        }
    }
}
#[cfg(test)]
mod tests{
    use super::*;
    #[test]fn classification_only(){
        assert_eq!(kind("get status\n"),"get_status");
        assert_eq!(kind("?"),"status_realtime");
        assert_eq!(kind("M23 /sd/private.gcode\n"),"M23");
        assert_eq!(classify(b"SD printing byte 1/2\r"),"file_bytes");
        assert_eq!(classify(b"SD print is paused at 1/2"),"file_paused");
        assert_eq!(classify(b"file: /sd/private.gcode, 50 % complete, elapsed time: 00:00:01"),"file_named_timing_shape");
        assert_eq!(classify(b"Done printing file\r"),"file_done");
        assert_eq!(classify(b"echo Done printing file"),"other");
        assert_eq!(classify(b"<Run|MPos:1,2,3>"),"status_run_shape");
    }
}
