//! The helper only sees the console selected by the parent. Pipe messages
//! are complete frames and bounded effect requests, never executable code.
use crate::{Display, Patch};
use serde::{Deserialize, Serialize};
use std::io::{BufRead, Read, Write};
use std::sync::atomic::{AtomicBool, Ordering};

#[derive(Clone, Debug)]
pub struct Binding {
    pub command_url: String,
    pub axes: String,
    pub outputs: u8,
    pub temperatures:Temperatures,
    pub grbl: bool,
    pub filament:Option<(String,f64)>,
    pub realtime_status_no_ack:bool,
}

/// Bits 0 and 1 describe present heater hardware. A missing limit
/// leaves its write control unavailable without disabling stop or status.
#[derive(Clone,Copy,Debug,Default)]
pub struct Temperatures {
    pub hotend:Option<(u8,f64)>,
    pub bed:Option<f64>,
}

impl Temperatures {
    fn validate(self,outputs:u8)->Result<(),String>{
        if self.hotend.is_some_and(|(tool,max)|outputs&1==0 || tool>=100
            || !max.is_finite() || max<=0. || max>300.)
            || self.bed.is_some_and(|max|outputs&2==0 || !max.is_finite() || max<=0. || max>120.){
            return Err("Invalid panel temperature limits".into())
        }
        Ok(())
    }

    pub(crate) fn arguments(self)->[String;3]{
        let (tool,limit)=self.hotend.unwrap_or((0,0.));
        [tool.to_string(),limit.to_string(),self.bed.unwrap_or_default().to_string()]
    }
}

impl Binding {
    pub fn validate(&self) -> Result<(), String> {
        self.temperatures.validate(self.outputs)?;
        if let Some((build,max))=&self.filament &&
            (self.temperatures.hotend!=Some((0,*max)) || build.trim().is_empty() || build.len()>128 ||
            build.chars().any(char::is_control) || !(170.0..=300.0).contains(max)){
            return Err("Invalid panel filament profile".into());
        }
        if self.outputs > 15 || self.axes.is_empty() || self.axes.len() > 6 ||
            !self.axes.bytes().all(|c| b"XYZABC".contains(&c)) {
            return Err("Invalid panel machine profile".into());
        }
        let authority = self.command_url.strip_prefix("ws://")
            .and_then(|v| v.strip_suffix("/command")).ok_or("Expected the firmware console address")?;
        if authority.is_empty() || authority.len() > 255 || authority.bytes().any(|b|
            !b.is_ascii_alphanumeric() && !b"-.:[]".contains(&b)) {
            return Err("Unsupported firmware console address".into());
        }
        if self.realtime_status_no_ack && (self.axes!="XYZ" || self.outputs!=0 || self.grbl || self.filament.is_some()
            || !self.command_url.strip_prefix("ws://127.0.0.1:").and_then(|v|v.strip_suffix("/command"))
                .is_some_and(|p|!p.is_empty()&&p.len()<=5&&!p.starts_with('0')&&p.bytes().all(|b|b.is_ascii_digit())&&p.parse::<u16>().is_ok_and(|n|n>0))){
            return Err("Realtime status is private exact simulated plotter only".into());
        }
        Ok(())
    }
}

pub trait Services: Send {
    fn open(&mut self, closing: &AtomicBool) -> Result<(), String>;
    fn write(&mut self, data: &[u8]) -> Result<(), String>;
    fn read(&mut self) -> Result<Option<Vec<u8>>, String>;
    fn close(&mut self);
    /// Machine-dependent capability metadata and one read-only correlated status.
    fn screen_edit(&mut self,_:&[u8])->Result<Vec<u8>,String>{Err("Local screen editing unavailable".into())}
    fn media(&mut self,_:&[u8])->Result<Vec<u8>,String>{Err("No card media".into())}
    fn qualification(&self)->&[u8]{&[]}
    fn observation(&mut self)->Result<Vec<u8>,String>{Ok(Vec::new())}
    /// Return the authoritative panel preferences after any conditional update.
    fn settings(&mut self, update: Option<&[u8]>) -> Result<Vec<u8>, String>;
}

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Phase { Down, Move, Up, Cancel }

#[derive(Clone, Debug)]
pub enum Input {
    Tap(u16,u16),
    Touch(Phase,u16,u16),
    Scroll(u16,u16,i16),
    Key(String),
    Text(String),
    Menu,
    Media,
    Back,
    Home,
    Tick,
}

impl Input {
    pub(crate) fn check(&self, display: Display) -> Result<(), String> {
        let (cols,rows) = display.dimensions();
        match self {
            Self::Tap(x,y) | Self::Touch(_,x,y) | Self::Scroll(x,y,_)
                if usize::from(*x) >= cols || usize::from(*y) >= rows => Err("Outside panel".into()),
            Self::Text(text) | Self::Key(text) if text.is_empty() || text.len() > 4096 ||
                text.chars().any(char::is_control) => Err("Invalid panel text".into()),
            _ => Ok(()),
        }
    }

    pub(crate) fn encode(&self) -> std::borrow::Cow<'static, str> {
        let body = match self {
            Self::Tap(x,y) => return format!("SB1 tap {x} {y}\n").into(),
            Self::Tick => return "SB1 tick\n".into(),
            Self::Touch(phase,x,y) => {
                let name = match phase {
                    Phase::Down => "down", Phase::Move => "move", Phase::Up => "up", Phase::Cancel => "cancel",
                };
                format!("{name}:{x},{y}")
            }
            Self::Scroll(x,y,delta) => format!("wheel:{x},{y},{delta}"),
            Self::Key(key) => return format!("SB2 input {}\nkey:{key}", 4+key.len()).into(),
            Self::Text(text) => return format!("SB2 input {}\ntext:{text}", 5+text.len()).into(),
            Self::Media => return "SB2 input 6\nmedia:".into(),
            Self::Menu => return "SB2 input 5\nmenu:".into(),
            Self::Back => return "SB2 input 5\nback:".into(),
            Self::Home => return "SB2 input 5\nhome:".into(),
        };
        format!("SB2 input {}\n{}",body.len(),body).into()
    }
}

#[derive(Deserialize, Serialize, Debug, Clone)]
pub struct Target {
    pub id: String,
    pub name: String,
    pub enabled: bool,
    #[serde(default)]
    pub active: bool,
    pub bounds: [f64;4],
}

#[derive(Default, Deserialize, Serialize, Debug, Clone)]
pub struct View {
    pub screen: String,
    pub instance: u32,
    pub connected: bool,
    pub modal: bool,
    #[serde(default)]
    pub text_entry:bool,
    #[serde(default)]
    pub transferring:bool,
    #[serde(default)]
    pub overlay:u32,
    #[serde(default)]
    pub machine:Observed,
    pub nodes: Vec<Target>,
}

#[derive(Default, Deserialize, Serialize, Debug, Clone)]
#[serde(default)]
pub struct Observed {
    pub session:u32,
    pub state:String,
    pub job:String,
    pub path:String,
    pub alarm_count:u32,
    pub status:u64,
    /// Paired millimetre positions from the accepted status. An older
    /// helper or a report with unknown length units supplies neither.
    pub machine_xyz:Option<[f64;3]>,
    pub work_xyz:Option<[f64;3]>,
}

impl View {
    fn retain_paired_coordinates(&mut self) {
        let report = &mut self.machine;
        let valid = report.machine_xyz.zip(report.work_xyz).is_some_and(|(machine, work)| {
            machine.into_iter().chain(work).all(f64::is_finite)
        });
        if !self.connected || report.session == 0 || report.status == 0 || !valid {
            report.machine_xyz = None;
            report.work_xyz = None;
        }
    }

    pub fn node(&self,id:&str)->Result<&Target,String>{
        let mut matches=self.nodes.iter().filter(|n|{
            if self.modal && !n.id.starts_with("dialog/"){return false}
            if let Some(text)=id.strip_prefix("label/"){return !text.is_empty() && n.active && n.name==text}
            if let Some(text)=id.strip_prefix("find/"){return !text.is_empty() && n.active && n.name.contains(text)}
            n.id==id
        });
        let hit=matches.next().ok_or_else(||format!("{id} is not visible on {}",self.screen))?;
        if matches.next().is_some(){return Err(format!("Ambiguous panel control {id}"))}
        if !hit.enabled{return Err(format!("{id} is disabled"))}
        Ok(hit)
    }

    pub fn signature(&self,id:&str)->Result<String,String>{
        let hit=self.node(id)?;
        Ok(format!("{}:{}:{}:{:?}:{}",self.instance,self.overlay,self.machine.session,hit.id,hit.name))
    }

    pub fn locate(&self, id: &str, display: Display) -> Result<(u16,u16),String> {
        let hit=self.node(id)?;
        let [l,t,r,b] = hit.bounds;
        let (w,h) = display.dimensions();
        let x = ((l+r)*0.5).floor();
        let y = ((t+b)*0.5).floor();
        if !(x >= l && x < r && x >= 0. && x < w as f64 && y >= t && y < b && y >= 0. && y < h as f64) {
            return Err(format!("Clipped panel control {id}"));
        }
        Ok((x as u16,y as u16))
    }
}

#[derive(Deserialize,Serialize,Debug)]
pub struct Reply {
    pub ok: bool,
    pub delivery: String,
    pub session:Option<u32>,
    pub request:Option<u32>,
    pub control:Option<String>,
    pub code: Option<String>,
    pub message: Option<String>,
}

#[derive(Deserialize)]
pub struct Tone { pub hz:f32, pub ms:f32 }

pub struct Update {
    pub patch: Patch,
    pub view: Option<View>,
    pub replies: Vec<Reply>,
    pub tones: Vec<Tone>,
}

fn read_message<T:serde::de::DeserializeOwned>(data:&[u8])->Result<T,String>{
    serde_json::from_slice(data).map_err(|e|format!("Invalid panel message: {e}"))
}

fn data(writer:&mut impl Write, bytes:&[u8])->Result<(),String>{
    if bytes.len()>65536 { return Err("Panel response exceeds 64 KiB".into()); }
    write!(writer,"DATA {}\n",bytes.len()).and_then(|_|writer.write_all(bytes))
        .map_err(|e|e.to_string())
}

#[derive(Default)]
pub(crate) struct FrameBuffers {
    line: String,
    payload: Vec<u8>,
}

pub(crate) fn frame(
    buffers:&mut FrameBuffers,
    stream:&mut impl BufRead, writer:&mut impl Write, services:&mut dyn Services,
    sequence:usize, display:Display, closing:&AtomicBool, live:bool,
) -> Result<Update,String> {
    let (mut view, mut replies, mut tones) = (None,Vec::new(),Vec::new());
    let mut budget = 1 << 20;
    let FrameBuffers { line, payload } = buffers;
    for _ in 0..192 {
        line.clear();
        (&mut *stream).take(128).read_line(line).map_err(|e|e.to_string())?;
        if closing.load(Ordering::Acquire) { return Err("Panel closed".into()); }
        if !line.ends_with('\n') { return Err("Panel exited without a complete response".into()); }
        if line.starts_with("SB1 ") {
            let patch = Patch::rectangle(stream,sequence,display,line)?;
            if sequence==0 && view.is_none() {
                return Err("Replace the legacy panel helper with the packaged version".into());
            }
            if payload.capacity() > 65536 { *payload = Vec::new(); }
            return Ok(Update{patch,view,replies,tones});
        }
        let (kind,length) = line.strip_prefix("SB2 ").and_then(|s|s.trim_end().split_once(' '))
            .ok_or("Invalid panel message")?;
        let n = length.parse::<usize>().map_err(|_|"Invalid panel payload length")?;
        if n>262144 || n>budget { return Err("Panel effect budget exceeded".into()); }
        budget -= n;
        payload.resize(n, 0);
        stream.read_exact(payload).map_err(|e|e.to_string())?;
        match kind {
            "view" => {
                let mut v: View = read_message(payload)?;
                if v.nodes.len()>512 {return Err("Panel node limit".into());}
                v.retain_paired_coordinates();
                view=Some(v);
                continue;
            }
            "tone" if tones.len()<16 => {tones.push(read_message(payload)?);continue;}
            "reply" if replies.len()<64 => {replies.push(read_message(payload)?);continue;}
            "error" => return Err(String::from_utf8_lossy(payload).into_owned()),
            "settings" if n<=65536 => {
                let bytes=services.settings((n!=0).then_some(payload.as_slice()))?;
                data(writer,&bytes)?;
            }
            "edit" if n>0 && n<=65536 => {
                match services.screen_edit(payload){
                    Ok(bytes)=>data(writer,&bytes)?,
                    Err(message)=>data(writer,serde_json::json!({"error":message}).to_string().as_bytes())?,
                }
            }
            "media" if live && n<=16 => {
                match services.media(payload){
                    Ok(bytes)=>data(writer,&bytes)?,
                    Err(message)=>data(writer,serde_json::json!({"state":"error","message":message}).to_string().as_bytes())?,
                }
            }
            "qualification" if live && n==0 => data(writer,services.qualification())?,
            "observation" if live && n==0 => data(writer,&services.observation()?)?,
            "open" if live && n==0 => {
                services.open(closing)?;
                if closing.load(Ordering::Acquire) {
                    services.close();
                    return Err("Panel closed during startup".into());
                }
                writer.write_all(b"OK\n").map_err(|e|e.to_string())?;
            }
            "write" if live && n>0 && n<=65536 => {
                if closing.load(Ordering::Acquire) { return Err("Panel closed before send".into()); }
                services.write(payload)?;
                writer.write_all(b"OK\n").map_err(|_|"Board delivery uncertain".to_owned())?;
            }
            "read" if live && n==0 => match services.read()
                .map_err(|error|format!("{error} (controller read in panel frame {sequence})"))? {
                Some(bytes) if !bytes.is_empty() => data(writer,&bytes)?,
                _ => writer.write_all(b"NONE\n").map_err(|e|e.to_string())?,
            }
            "close" if live && n==0 => {
                services.close();
                writer.write_all(b"OK\n").map_err(|e|e.to_string())?;
            }
            _ => return Err(format!("Unexpected panel request {kind}")),
        }
        writer.flush().map_err(|e|e.to_string())?;
    }
    Err("Too many panel effects for one frame".into())
}

#[test]
fn encoded_inputs_preserve_framing_and_utf8_byte_counts() {
    use std::borrow::Cow;
    assert!(matches!(Input::Tick.encode(), Cow::Borrowed("SB1 tick\n")));
    assert_eq!(Input::Tap(17,29).encode(),"SB1 tap 17 29\n");
    for (event, expected) in [
        (Input::Menu, "menu:"), (Input::Home, "home:"),
        (Input::Back, "back:"), (Input::Media, "media:"),
        (Input::Key("Enter".into()), "key:Enter"),
        (Input::Text("µm".into()), "text:µm"),
        (Input::Touch(Phase::Move,3,7), "move:3,7"),
        (Input::Scroll(19,5,-10), "wheel:19,5,-10"),
    ] {
        let wire = event.encode();
        let (header, payload) = wire.split_once('\n').unwrap();
        assert_eq!(payload,expected);
        assert_eq!(header,format!("SB2 input {}",expected.len()));
    }
}

#[test]
fn coordinate_pair_is_optional_and_belongs_to_one_live_status() {
    let legacy: Observed = read_message(br#"{"session":2,"state":"Idle","status":15}"#).unwrap();
    assert_eq!((legacy.machine_xyz, legacy.work_xyz), (None, None));
    let accepted: Observed = read_message(br#"{"session":2,"status":16,"state":"Idle",
        "machine_xyz":[188,150,-30],"work_xyz":[28,50,-10]}"#).unwrap();
    let mut view = View { connected: true, machine: accepted, ..View::default() };
    view.retain_paired_coordinates();
    assert_eq!(view.machine.machine_xyz, Some([188., 150., -30.]));
    assert_eq!(view.machine.work_xyz, Some([28., 50., -10.]));
    for change in 0..6 {
        let mut invalid = view.clone();
        match change {
            0 => invalid.connected = false,
            1 => invalid.machine.session = 0,
            2 => invalid.machine.status = 0,
            3 => invalid.machine.work_xyz = None,
            4 => invalid.machine.machine_xyz = None,
            _ => invalid.machine.machine_xyz = Some([0., f64::NAN, 1.]),
        }
        invalid.retain_paired_coordinates();
        assert_eq!((invalid.machine.machine_xyz, invalid.machine.work_xyz), (None, None));
    }
    assert!(read_message::<Observed>(br#"{"machine_xyz":[1,2],"work_xyz":[3,4,5]}"#).is_err());
}

#[test]
fn successive_frames_reuse_small_buffers_and_release_large_messages() {
    struct Offline;
    impl Services for Offline {
        fn open(&mut self, _: &AtomicBool) -> Result<(), String> { unreachable!() }
        fn write(&mut self, _: &[u8]) -> Result<(), String> { unreachable!() }
        fn read(&mut self) -> Result<Option<Vec<u8>>, String> { unreachable!() }
        fn close(&mut self) { unreachable!() }
        fn settings(&mut self, _: Option<&[u8]>) -> Result<Vec<u8>, String> { unreachable!() }
    }

    let mut buffers = FrameBuffers::default();
    let closed = AtomicBool::new(false);
    let mut addresses = None;
    for (i, padding) in [128, 0, 70_000, 0].into_iter().enumerate() {
        let sequence = i + 1;
        let tone = format!(r#"{{"hz":{},"ms":10}}{}"#, sequence, " ".repeat(padding));
        let wire = format!("SB2 tone {}\n{tone}SB1 {sequence} 0 0 0 0\n", tone.len());
        let mut input = wire.as_bytes();
        let update = frame(&mut buffers, &mut input, &mut Vec::new(), &mut Offline,
            sequence, Display::Landscape, &closed, false).unwrap();
        assert!(input.is_empty());
        assert_eq!(update.tones.len(), 1);
        assert_eq!(update.tones[0].hz, sequence as f32);
        assert!(!update.patch.changed());
        let current = (buffers.line.as_ptr(), buffers.payload.as_ptr());
        match sequence {
            1 => addresses = Some(current),
            2 => assert_eq!(addresses, Some(current)),
            3 => assert_eq!(buffers.payload.capacity(), 0),
            _ => assert!(buffers.payload.capacity() < 128),
        }
    }
}

#[test]
fn controller_read_failure_preserves_cause_and_stops_before_next_write() {
    struct Disconnected;
    impl Services for Disconnected {
        fn open(&mut self, _: &AtomicBool) -> Result<(), String> { unreachable!() }
        fn write(&mut self, _: &[u8]) -> Result<(), String> { unreachable!() }
        fn read(&mut self) -> Result<Option<Vec<u8>>, String> {
            Err("sending on a closed channel".into())
        }
        fn close(&mut self) { unreachable!() }
        fn settings(&mut self, _: Option<&[u8]>) -> Result<Vec<u8>, String> { unreachable!() }
    }

    let mut requests = &b"SB2 read 0\nSB2 write 1\n?"[..];
    let mut output = Vec::new();
    let error = frame(
        &mut FrameBuffers::default(), &mut requests, &mut output, &mut Disconnected,
        13, Display::default(), &AtomicBool::new(false), true,
    ).err().unwrap();
    assert_eq!(error, "sending on a closed channel (controller read in panel frame 13)");
    assert!(output.is_empty());
    assert_eq!(requests, b"SB2 write 1\n?");
}

#[test]
fn closing_during_open_never_acknowledges_startup_or_writes() {
    #[derive(Default)]
    struct Retire {
        opens: usize,
        closed: usize,
    }
    impl Services for Retire {
        fn open(&mut self, closing: &AtomicBool) -> Result<(), String> {
            self.opens += 1;
            closing.store(true, Ordering::Release);
            Ok(())
        }
        fn write(&mut self, _: &[u8]) -> Result<(), String> { panic!("closed panel sent data") }
        fn read(&mut self) -> Result<Option<Vec<u8>>, String> { unreachable!() }
        fn close(&mut self) { self.closed += 1; }
        fn settings(&mut self, _: Option<&[u8]>) -> Result<Vec<u8>, String> { unreachable!() }
    }

    let mut requests = &b"SB2 open 0\nSB2 write 1\n?"[..];
    let mut output = Vec::new();
    let mut source = Retire::default();
    let error = frame(
        &mut FrameBuffers::default(), &mut requests, &mut output, &mut source,
        0, Display::default(), &AtomicBool::new(false), true,
    ).err().unwrap();
    assert_eq!(error, "Panel closed during startup");
    assert_eq!((source.opens, source.closed), (1, 1));
    assert!(output.is_empty());
    assert_eq!(requests, b"SB2 write 1\n?");
}

#[test]
fn temperature_profile_is_bounded_and_never_grants_extruder_motion(){
    let mut profile=Binding{command_url:"ws://127.0.0.1:23456/command".into(),axes:"XYZ".into(),outputs:3,
        grbl:false,temperatures:Temperatures{hotend:Some((1,280.)),bed:Some(110.)},filament:None,realtime_status_no_ack:false};
    profile.validate().unwrap();
    assert_eq!(profile.temperatures.arguments(),["1","280","110"].map(str::to_owned));
    profile.filament=Some(("known-build".into(),280.));
    assert!(profile.validate().is_err());
    profile.temperatures.hotend=Some((0,290.));
    assert!(profile.validate().is_err());
    profile.temperatures.hotend=Some((0,280.));
    profile.validate().unwrap();
    profile.filament=None;
    for pair in [(100,220.),(0,0.),(1,300.001),(1,f64::INFINITY),(0,f64::NAN)]{
        profile.temperatures.hotend=Some(pair);
        assert!(profile.validate().is_err());
    }
    profile.temperatures.hotend=None;
    profile.outputs=0;
    assert!(profile.validate().is_err());
    profile.outputs=2;
    profile.temperatures.bed=Some(121.);
    assert!(profile.validate().is_err());
    profile.temperatures=Temperatures::default();
    profile.validate().unwrap();
    assert_eq!(profile.temperatures.arguments(),["0","0","0"].map(str::to_owned));
    profile.outputs=0;
    profile.realtime_status_no_ack=true;
    profile.validate().unwrap();
    profile.command_url="ws://example.net:1234/command".into();
    assert!(profile.validate().is_err());
}
