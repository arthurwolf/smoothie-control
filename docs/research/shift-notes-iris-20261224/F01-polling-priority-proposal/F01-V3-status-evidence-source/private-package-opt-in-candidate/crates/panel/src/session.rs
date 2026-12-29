//! The process is created and reaped on a dedicated thread. Closing the UI
//! revokes the outstanding exchange even if startup or a pipe read is stuck.
use crate::{Binding, Display, Input, Services, Update, bridge, distribution::PanelFiles};
use std::io::{BufReader, Write};
use std::process::{Child, Stdio};
use std::sync::{Arc, Mutex, OnceLock, atomic::{AtomicBool, Ordering}, mpsc};
use std::time::{Duration, Instant};

mod heartbeat;

pub struct Setup {
    pub family: String,
    pub theme: Option<String>,
    pub binding: Option<Binding>,
    pub services: Box<dyn Services>,
}

#[derive(Default)]
struct Process {
    closed: AtomicBool,
    child: Mutex<Option<Child>>,
    failure: OnceLock<String>,
}

impl Process {
    fn stopped(&self) -> String {
        self.failure.get().cloned().unwrap_or_else(||
            "Panel host stopped. Check the machine before resending commands.".into())
    }

    fn stop(&self) {
        self.closed.store(true,Ordering::Release);
        if let Some(child)=self.child.lock().unwrap_or_else(|e|e.into_inner()).as_mut() {
            let _=child.kill();
        }
    }

    fn reap(&self) {
        if let Some(mut child)=self.child.lock().unwrap_or_else(|e|e.into_inner()).take() {
            let _=child.kill();
            let _=child.wait();
        }
    }

    fn serve(&self, mut setup:Setup, display:Display, incoming:&mpsc::Receiver<(Instant,Input)>,
             send:&mpsc::SyncSender<Update>) -> Result<(),String> {
        let (cols,rows)=display.dimensions();
        let files=PanelFiles::locate(&setup.family, setup.theme.as_deref())?;
        let mut command=crate::distribution::helper(files.host);
        // Never trust an inherited helper opt-in. Only the captured exact
        // simulator Binding can convey it to this private package's child.
        command.env_remove("IRIS_PRIVATE_PANEL_REALTIME_STATUS_URL");
        command.arg("--run").arg(files.screens).args(["home.yaml",""])
            .arg(cols.to_string()).arg(rows.to_string()).arg("--theme").arg(files.theme)
            .stdin(Stdio::piped()).stdout(Stdio::piped());
        if let Some(profile)=&setup.binding {
            profile.validate()?;
            if profile.realtime_status_no_ack {
                command.env("IRIS_PRIVATE_PANEL_REALTIME_STATUS_URL",&profile.command_url);
            }
            command.arg("--board").arg(&profile.command_url).arg(&profile.axes)
                .arg(profile.outputs.to_string()).arg(if profile.grbl {"1"} else {"0"})
                .arg("--temperatures").args(profile.temperatures.arguments());
            if let Some((build,maximum))=&profile.filament{
                command.arg("--filament-build").arg(build).arg(maximum.to_string());
            }
        }
        #[cfg(windows)]
        {
            use std::os::windows::process::CommandExt;
            command.creation_flags(0x08000000); // CREATE_NO_WINDOW, pipes stay connected.
        }
        if self.closed.load(Ordering::Acquire) {return Ok(())}
        let mut child=command.spawn().map_err(|e|format!("Cannot launch panel helper: {e}"))?;
        let stdout=child.stdout.take();
        let stdin=child.stdin.take();
        *self.child.lock().unwrap_or_else(|e|e.into_inner())=Some(child);
        let mut stream=BufReader::new(stdout.ok_or("Missing panel stream")?);
        let mut writer=stdin.ok_or("Missing panel input")?;
        let mut buffers=bridge::FrameBuffers::default();
        let mut live=setup.binding.as_ref().map(|_|heartbeat::DisplayState::new(display));
        let mut publish=true;
        for sequence in 0.. {
            if self.closed.load(Ordering::Acquire) {break}
            let update=bridge::frame(&mut buffers, &mut stream, &mut writer, setup.services.as_mut(),
                sequence,display,&self.closed,setup.binding.is_some())?;
            let (when,input)=if let Some(state)=&mut live {
                if let Some(frame)=state.collect(update,publish)? && send.send(frame).is_err(){break}
                match incoming.recv_timeout(Duration::from_millis(80)){
                    Ok((when,input))=>{
                        state.validate(&input)?;
                        publish=true;
                        (when,input)
                    }
                    Err(mpsc::RecvTimeoutError::Disconnected)=>break,
                    Err(mpsc::RecvTimeoutError::Timeout)=>{
                        publish=false;
                        (Instant::now(),Input::Tick)
                    }
                }
            }else{
                if send.send(update).is_err(){break}
                let Ok(request)=incoming.recv() else{break};
                request
            };
            if self.closed.load(Ordering::Acquire) {break}
            if when.elapsed()>Duration::from_secs(1) {return Err("Panel input expired".into())}
            writer.write_all(input.encode().as_bytes()).and_then(|_|writer.flush())
                .map_err(|e|format!("Panel input was interrupted: {e}"))?;
        }
        setup.services.close();
        Ok(())
    }
}

pub struct Panel {
    process: Arc<Process>,
    display: Display,
    input: mpsc::SyncSender<(Instant,Input)>,
    output: Mutex<mpsc::Receiver<Update>>,
}

impl Panel {
    pub fn start(display:Display, prepare:impl FnOnce()->Result<Setup,String> + Send + 'static)
        -> Result<Self,String> {
        let process=Arc::new(Process::default());
        let worker=Arc::clone(&process);
        let (input,rx)=mpsc::sync_channel(1);
        let (tx,output)=mpsc::sync_channel(1);
        std::thread::Builder::new().name("control-panel".into()).spawn(move||{
            let result=prepare().and_then(|setup|worker.serve(setup,display,&rx,&tx));
            // A heartbeat can fail between UI requests. Publish the cause before
            // either channel disconnects, even when a frame fills the output slot.
            if let Err(message)=result {let _=worker.failure.set(message);}
            drop(rx);
            drop(tx);
            worker.reap();
        }).map_err(|e|e.to_string())?;
        Ok(Self{process,display,input,output:Mutex::new(output)})
    }

    pub fn send(&self, input:Input)->Result<(),String> {
        input.check(self.display)?;
        if let Some(error)=self.process.failure.get(){return Err(error.clone())}
        self.input.try_send((Instant::now(),input)).map_err(|e|match e {
            mpsc::TrySendError::Disconnected(_)=>self.process.stopped(),
            mpsc::TrySendError::Full(_)=>"Panel input queue is full. No retry was sent.".into(),
        })
    }

    pub fn receive(&mut self)->Result<Option<Update>,String> {
        if let Some(error)=self.process.failure.get(){return Err(error.clone())}
        match self.output.get_mut().unwrap_or_else(|e|e.into_inner()).try_recv(){
            Ok(update)=>Ok(Some(update)),
            Err(mpsc::TryRecvError::Empty)=>Ok(None),
            Err(_)=>Err(self.process.stopped()),
        }
    }
}

impl Drop for Panel {
    fn drop(&mut self) {self.process.stop();}
}

#[test]
fn heartbeat_failure_reaches_both_paths_without_queueing_a_tick() {
    let (input,rx)=mpsc::sync_channel(1);
    let (tx,output)=mpsc::sync_channel(1);
    let mut panel=Panel{process:Arc::default(),display:Display::default(),input,output:Mutex::new(output)};
    let cause="No reply from the board. Delivery is uncertain.";
    panel.process.failure.set(cause.into()).unwrap();
    assert_eq!(panel.send(Input::Tick).unwrap_err(),cause);
    assert!(matches!(rx.try_recv(),Err(mpsc::TryRecvError::Empty)));
    drop(rx);
    drop(tx);
    assert_eq!(panel.send(Input::Tick).unwrap_err(),cause);
    assert_eq!(panel.receive().err().as_deref(),Some(cause));
}
