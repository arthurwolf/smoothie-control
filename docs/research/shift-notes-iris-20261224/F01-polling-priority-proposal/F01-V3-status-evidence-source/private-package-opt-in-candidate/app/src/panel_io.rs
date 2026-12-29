//! A single board incarnation is captured when the panel opens. An exited
//! firmware process retires the socket. Reopening resolves a new binding.
use crate::{connection::{read,Server}, control_io, profile};
use bench_client::{binding::{self,Instance,PanelDefinition}, boards, card, shop::Workshop};
use bench_panel::{Binding,Services,Setup};
use serde::Deserialize;
mod listing;
mod silence;
mod wire_trace;
pub(crate) mod playback;
pub(crate) mod status;

#[derive(Clone,Debug,PartialEq,Eq)]
pub struct Selection {
    pub endpoint:String,
    pub item:Option<String>,
    pub direct:Option<(bench_client::session::Source,usize)>,
    pub revision:u64,
    pub session:Option<String>,
    pub family:Option<String>,
    pub theme:Option<String>,
}

struct Adapter {
    endpoint:String,
    instance:Option<Instance>,
    stream:Option<bench_connection::socket::Channel>,
    silence:silence::Silence,
    wire_trace:wire_trace::Trace,
    listing:listing::Listing,
    playback:playback::Playback,
    lines:playback::Lines,
    observer:status::Observer,
    realtime_status_no_ack:bool,
    profile:bench_storage::Profile,
    settings_key:String,
    revision:i64,
    probe:Option<crate::probe_io::Probe>,
    media:crate::panel_services::Media,
}

// The private runner requests only its randomly allocated loopback endpoint.
// The API resolution must also be the one exact F01 synthetic board incarnation.
// The existing connect_panel revalidates this same Instance after handshake.
fn f01_realtime_opt_in(endpoint:&str, target:&Instance, family:&str, axes:&str,
                       outputs:u8, grbl:bool, requested:Option<&str>)->bool{
    fn loopback(value:&str,prefix:&str,suffix:&str)->bool{
        value.strip_prefix(prefix).and_then(|s|s.strip_suffix(suffix))
            .is_some_and(|p|!p.is_empty()&&p.len()<=5&&!p.starts_with('0')&&p.bytes().all(|b|b.is_ascii_digit())
                &&p.parse::<u16>().is_ok_and(|n|n>0))
    }
    requested==Some(endpoint) && loopback(endpoint,"http://127.0.0.1:","")
        && loopback(&target.console,"ws://127.0.0.1:","/command")
        && target.exact && target.pid>0 && target.restarts==0
        && target.started_at.as_ref().is_some_and(|v|!v.is_empty())
        && target.id=="board0" && target.machine=="generic_corexy_pen_plotter_400_item_5"
        && target.session=="live_generic_corexy_pen_plotter_400_item_5"
        && family=="plotter" && axes=="XYZ" && outputs==0 && !grbl
}

impl Selection {
    pub fn prepare(self,approval:Option<binding::filament::Approval>,playback:playback::Playback)->Result<Setup,String>{
        let mut instance=None;
        let mut binding=None;
        let mut probe=None;
        let mut family="universal";
        let room;
        let address=match (&self.item,&self.direct){
            (Some(item),None)=>{
                room=Server(self.endpoint.clone()).room()?;
                Some(boards::resolve(&room,item,self.revision)?)
            }
            (None,Some((session,index)))=>{
                let api=crate::api::Api(self.endpoint.clone());
                api.verify_source(session)?;
                let id=session.board(*index)?;
                Some((session.machine_id.as_str(),id))
            }
            (None,None) if self.session.is_none()=>None,
            _=>return Err("Ambiguous operator screen identity".into()),
        };
        if let Some((machine,id))=address{
            let target=control_io::instance(&self.endpoint,machine,id)?;
            if self.session.as_ref().is_some_and(|session|target.session!=*session){
                return Err("The operator screen belongs to a different live session. Refresh the room.".into());
            }
            let source:serde_json::Value=read(&self.endpoint,&format!("sessions/{}/machine_definition",
                bench_client::route::segment(&target.session)?))?;
            probe=crate::probe_io::Probe::prepare(&self.endpoint,&target,&source)?;
            let definition=PanelDefinition::deserialize(&source).map_err(|e|e.to_string())?;
            if definition.machine_id!=machine {return Err("Machine changed during panel startup".into())}
            let configuration:card::View=read(&self.endpoint,&format!("boards/{}/config",bench_client::route::segment(id)?))?;
            family=definition.family();
            let filament=approval.map(|permit|permit.qualify(&self.endpoint,&target,&source,&configuration.text))
                .transpose()?.flatten();
            let limits=definition.heater_limits(&configuration.text);
            let outputs=definition.outputs();
            let temperatures=bench_panel::Temperatures{hotend:limits.hotend,bed:limits.bed};
            playback.set_heater_access(outputs,temperatures);
            let axes=definition.axes();
            let grbl=binding::grbl_mode(&configuration.text);
            let requested=std::env::var("IRIS_SIM_F01_REALTIME_ENDPOINT").ok();
            let realtime_status_no_ack=f01_realtime_opt_in(&self.endpoint,&target,family,&axes,
                outputs,grbl,requested.as_deref()) && filament.is_none() && probe.is_none();
            binding=Some(Binding{command_url:target.console.clone(),axes,
                outputs,temperatures,filament,grbl,realtime_status_no_ack});
            instance=Some(target);
        }
        let family=self.family.unwrap_or_else(||family.into());
        let database=profile::open(&self.endpoint)?;
        let identity=instance.as_ref().map_or("preview",|v|v.id.as_str());
        let settings_key=format!("{identity}/{family}");
        let thermal=binding.as_ref().is_some_and(|b|b.outputs&3!=0);
        let realtime_status_no_ack=binding.as_ref().is_some_and(|b|b.realtime_status_no_ack);
        let services=Box::new(Adapter{endpoint:self.endpoint,instance,stream:None,listing:Default::default(),
            silence:silence::Silence::new(thermal),
            wire_trace:wire_trace::Trace::new(),
            playback,lines:Default::default(),observer:Default::default(),realtime_status_no_ack,
            profile:database,settings_key,revision:0,probe,media:Default::default()});
        Ok(Setup{family,theme:self.theme,binding,services})
    }
}

impl Services for Adapter {
    fn open(&mut self, closing: &std::sync::atomic::AtomicBool)->Result<(),String>{
        if self.stream.is_some(){return Err("Panel already connected".into())}
        let board=self.instance.as_ref().ok_or("Select a powered board")?;
        let socket=control_io::connect_panel(&self.endpoint,board,closing)?;
        self.silence.opened(board);
        self.wire_trace.opened(board);
        // The private realtime channel is mode-only. Never retain a previous
        // raw paired-coordinate witness or publish its unqualified bracket
        // into the Bench mailbox. The ordinary adapter remains unchanged.
        if self.realtime_status_no_ack {self.playback.reports.invalidate();}
        self.stream=Some(socket);
        Ok(())
    }

    fn write(&mut self,data:&[u8])->Result<(),String>{
        let text=std::str::from_utf8(data).map_err(|_|"Invalid command encoding")?;
        let stream=self.stream.as_mut().ok_or("Board disconnected before command")?;
        let result=control_io::send(stream,text);
        if result.is_err(){self.wire_trace.error("send_failed");}
        result?;
        self.wire_trace.write(text);
        self.silence.wrote(std::time::Instant::now(),text);
        self.listing.command(text);
        self.playback.command(text);
        Ok(())
    }

    fn read(&mut self)->Result<Option<Vec<u8>>,String>{
        if let Some(probe)=self.probe.as_mut() && let Some(data)=probe.take()?{return Ok(Some(data))}
        let stream=self.stream.as_mut().ok_or("Board disconnected")?;
        let result=stream.read_panel();
        if result.is_err(){self.wire_trace.error("read_failed");}
        let packet=result?;
        let Some(bytes)=packet else{
            self.silence.check(std::time::Instant::now(),&self.playback)?;
            return Ok(None)
        };
        self.silence.reset();
        self.wire_trace.receive(&bytes);
        if !self.realtime_status_no_ack {
            if let Some(board) = &self.instance {
                self.observer.receive(&self.playback.reports, board, &bytes);
            }
        }
        self.lines.observe(&self.playback,&bytes);
        let Some(bytes)=self.listing.receive(bytes)? else{return Ok(None)};
        let Some(probe)=self.probe.as_mut()else{return Ok(Some(bytes))};
        probe.accept(bytes)?;
        probe.take()
    }

    fn screen_edit(&mut self,request:&[u8])->Result<Vec<u8>,String>{
        crate::panel_services::customize(&mut self.profile,&self.settings_key,request)
    }

    fn media(&mut self,action:&[u8])->Result<Vec<u8>,String>{
        let board=self.instance.as_ref().ok_or("Select a powered board first")?;
        self.media.handle(&self.endpoint,board,action)
    }

    fn qualification(&self)->&[u8]{self.probe.as_ref().map_or(&[],|probe|probe.limits())}

    fn observation(&mut self)->Result<Vec<u8>,String>{
        self.probe.as_mut().map_or(Ok(Vec::new()),crate::probe_io::Probe::reading)
    }

    fn close(&mut self){
        self.wire_trace.closed();
        self.lines=Default::default();
        self.observer=Default::default();
        self.playback.reports.invalidate();
        self.playback.reset();
        self.silence.reset();
        self.listing=Default::default();
        if let Some(probe)=&mut self.probe{probe.reset()}
        if let Some(mut stream)=self.stream.take(){stream.close();}
    }

    fn settings(&mut self,update:Option<&[u8]>)->Result<Vec<u8>,String>{
        if let Some(data)=update {
            let object:serde_json::Map<String,serde_json::Value>=serde_json::from_slice(data).map_err(|e|e.to_string())?;
            self.revision=self.profile.save("panel",&self.settings_key,self.revision,&object).map_err(|e|e.to_string())?;
            return Ok(data.to_vec())
        }
        let row=self.profile.read("panel",&self.settings_key).map_err(|e|e.to_string())?;
        self.revision=row.revision;
        Ok(row.data.unwrap_or_else(||b"{}".to_vec()))
    }
}

#[cfg(test)]
mod f01_realtime_identity_tests {
    use super::*;
    #[test]
    fn only_exact_private_plotter_identity() {
        let endpoint="http://127.0.0.1:48363";
        let target=Instance { id:"board0".into(), machine:"generic_corexy_pen_plotter_400_item_5".into(),
            session:"live_generic_corexy_pen_plotter_400_item_5".into(), console:"ws://127.0.0.1:20352/command".into(),
            pid:123, started_at:Some("test-incarnation".into()), restarts:0, exact:true };
        let test=|target:&Instance| f01_realtime_opt_in(endpoint,target,"plotter","XYZ",0,false,Some(endpoint));
        assert!(test(&target));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,false,None));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,false,Some("http://127.0.0.1:48364")));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZA",0,false,Some(endpoint)));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",1,false,Some(endpoint)));
        assert!(!f01_realtime_opt_in(endpoint,&target,"plotter","XYZ",0,true,Some(endpoint)));
        for mutate in 0..8 {
            let mut wrong=target.clone();
            match mutate {
                0=>wrong.exact=false, 1=>wrong.pid=0, 2=>wrong.restarts=1,
                3=>wrong.started_at=None, 4=>wrong.id="board1".into(), 5=>wrong.machine="other".into(),
                6=>wrong.session="wrong".into(), _=>wrong.console="ws://example.net:1234/command".into()
            }
            assert!(!test(&wrong));
        }
    }
}
