use crate::{Client,Error,HostEvent,DeliveryMode,Value,codec,raw};
/// Hooks must return promptly. No callback may block for a terminal result.
pub trait Application:Default {
 fn initialize(&mut self,client:&mut Client,initialization:Value)->Result<(),Error>;
 fn event(&mut self,client:&mut Client,event:HostEvent)->Result<(),Error>;
 fn shutdown(&mut self,client:&mut Client)->Result<(),Error>;
}
pub struct Plugin<A:Application>{application:A,client:Client}
impl<A:Application> Plugin<A>{
 pub fn initialize(ptr:u32,len:u32)->Result<Self,Error>{let bytes=raw::copy(ptr,len)?;let init=codec::decode(&bytes)?;let mut client=Client::new(&init)?;let application=A::default();let mut plugin=Self{application,client};if let Err(error)=plugin.application.initialize(&mut plugin.client,init){let _=plugin.shutdown();return Err(error);}Ok(plugin)}
 pub fn on_event(&mut self,ptr:u32,len:u32)->Result<(),Error>{
  match self.client.mode {
   DeliveryMode::Push=>{let bytes=raw::copy(ptr,len)?;let event=self.client.receive(&bytes)?;self.application.event(&mut self.client,event)},
   DeliveryMode::Pull=>{if ptr!=0||len!=0{return Err(Error::Invalid);}for _ in 0..self.client.work_budget{match raw::next_event(crate::abi::MAX_JSON)?{Some(bytes)=>{let event=self.client.receive(&bytes)?;self.application.event(&mut self.client,event)?;},None=>break}}Ok(())}
  }
 }
 pub fn shutdown(&mut self)->Result<(),Error>{let mut failure=None;for event in self.client.retire(){if let Err(error)=self.application.event(&mut self.client,event){if failure.is_none(){failure=Some(error);}}}if let Err(error)=self.application.shutdown(&mut self.client){if failure.is_none(){failure=Some(error);}}match failure{Some(error)=>Err(error),None=>Ok(())}}
}
