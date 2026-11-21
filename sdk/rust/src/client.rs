use alloc::{collections::BTreeSet,string::{String,ToString},vec::Vec};
use serde_json::{json,Value};
use crate::{codec,raw};
#[derive(Debug,Clone,PartialEq)]
pub enum Error {Invalid,Unsupported,Denied,Exhausted,State,Identity,Retired,Unavailable,Internal,Immediate(i32),Host{code:String,message:String,retryable:bool,details:Value}}
impl Error{pub fn status(&self)->i32{use crate::abi::*;match self{Self::Invalid=>STATUS_INVALID,Self::Unsupported=>STATUS_UNSUPPORTED,Self::Denied=>STATUS_DENIED,Self::Exhausted=>STATUS_EXHAUSTED,Self::State=>STATUS_INVALID_STATE,Self::Identity=>STATUS_IDENTITY,Self::Retired=>STATUS_RETIRED,Self::Unavailable=>STATUS_UNAVAILABLE,Self::Internal=>STATUS_INTERNAL,Self::Immediate(n)=>*n,Self::Host{..}=>STATUS_INTERNAL}}}
#[derive(Debug,Clone,Copy,PartialEq,Eq)]pub struct PendingRequest(pub u32);
#[derive(Debug,Clone,Copy,PartialEq,Eq)]pub enum DeliveryMode{Push,Pull}
#[derive(Debug,Clone,Copy)]pub enum AssetEncoding{Bytes,Utf8}
#[derive(Debug,Clone,Copy)]pub enum NavigationMode{Push,Replace}
#[derive(Debug,Clone)]pub enum HostEvent{Terminal{request:PendingRequest,result:Result<Value,Error>},Event{name:String,sequence:u64,payload:Value}}
pub struct Client{pending:BTreeSet<u32>,capabilities:BTreeSet<String>,active:bool,authorization_active:bool,pub(crate) mode:DeliveryMode,pub(crate) work_budget:usize,last_sequence:u64}
impl Client{
 pub(crate) fn new(init:&Value)->Result<Self,Error>{
  if init.get("abi_version").and_then(Value::as_u64)!=Some(1){return Err(Error::Unsupported);}
  let mode=match init.get("delivery_mode").and_then(Value::as_str){Some("push")=>DeliveryMode::Push,Some("pull")=>DeliveryMode::Pull,_=>return Err(Error::Invalid)};
  let mut capabilities=BTreeSet::new();for c in init.get("capabilities").and_then(Value::as_array).ok_or(Error::Invalid)?{capabilities.insert(c.as_str().ok_or(Error::Invalid)?.to_string());}
  let work_budget=init.get("limits").and_then(|l|l.get("calls_per_turn")).and_then(Value::as_u64).unwrap_or(8).clamp(1,32) as usize;
  Ok(Self{pending:BTreeSet::new(),capabilities,active:true,authorization_active:true,mode,work_budget,last_sequence:0})
 }
 pub fn has_capability(&self,name:&str)->bool{self.active&&self.authorization_active&&self.capabilities.contains(name)}
 pub fn request(&mut self,operation:&str,payload:Value)->Result<PendingRequest,Error>{
  if !self.active{return Err(Error::Retired);}if self.pending.len()>=crate::abi::MAX_PENDING{return Err(Error::Exhausted);}if !payload.is_object(){return Err(Error::Invalid);}
  if !crate::abi::is_operation(operation){return Err(Error::Unsupported);}
  let bytes=codec::encode(&json!({"abi_version":1,"request_id":0,"operation":operation,"payload":payload}))?;
  let id=raw::request(&bytes);if id<=0{return Err(Error::Immediate(if id==0{-10}else{id}));}if !self.pending.insert(id as u32){return Err(Error::Identity);}Ok(PendingRequest(id as u32))
 }
 pub fn scene_present(&mut self,screen:Value)->Result<PendingRequest,Error>{self.request("scene.present",json!({"screen":screen}))}
 pub fn navigate(&mut self,target:&str,mode:NavigationMode)->Result<PendingRequest,Error>{self.request("navigation.request",json!({"action":{"kind":"navigate","target":target,"mode":match mode{NavigationMode::Push=>"push",NavigationMode::Replace=>"replace"}}}))}
 pub fn back(&mut self)->Result<PendingRequest,Error>{self.request("navigation.request",json!({"action":{"kind":"back"}}))}
 pub fn dialog_open(&mut self,dialog:Value)->Result<PendingRequest,Error>{self.request("dialog.open",json!({"dialog":dialog}))}
 pub fn dialog_close(&mut self,id:&str,result:Option<Value>)->Result<PendingRequest,Error>{let mut p=json!({"dialog_id":id});if let Some(value)=result{p["result"]=value;}self.request("dialog.close",p)}
 pub fn state_get(&mut self,key:&str)->Result<PendingRequest,Error>{self.request("state.get",json!({"key":key}))}
 pub fn state_set(&mut self,key:&str,value:Value)->Result<PendingRequest,Error>{self.request("state.set",json!({"key":key,"value":value}))}
 pub fn machine_request(&mut self,intent:Value)->Result<PendingRequest,Error>{self.request("machine.request",json!({"intent":intent}))}
 pub fn sound_asset(&mut self,path:&str)->Result<PendingRequest,Error>{self.request("sound.play",json!({"asset":path}))}
 pub fn sound_tone(&mut self,frequency_hz:f64,duration_ms:u32)->Result<PendingRequest,Error>{if !frequency_hz.is_finite()||!(20.0..=20000.0).contains(&frequency_hz)||!(1..=10000).contains(&duration_ms){return Err(Error::Invalid);}self.request("sound.play",json!({"tone":{"frequency_hz":frequency_hz,"duration_ms":duration_ms}}))}
 pub fn asset_read(&mut self,path:&str,offset:u32,length:u32,encoding:AssetEncoding)->Result<PendingRequest,Error>{if !(1..=1024).contains(&length){return Err(Error::Invalid);}self.request("asset.read",json!({"path":path,"offset":offset,"length":length,"encoding":match encoding{AssetEncoding::Bytes=>"bytes",AssetEncoding::Utf8=>"utf8"}}))}
 pub fn finish(&mut self,result:Option<Value>)->Result<PendingRequest,Error>{self.request("lifecycle.finish",match result{Some(value)=>json!({"result":value}),None=>json!({})})}
 pub fn log(&self,level:u32,message:&str)->Result<(),Error>{if level>4||message.len()>1024{return Err(Error::Invalid);}let status=raw::log(level,message.as_bytes());if status<0{Err(Error::Immediate(status))}else{Ok(())}}
 pub fn now_ms(&self)->f64{raw::now()}
 pub(crate) fn receive(&mut self,bytes:&[u8])->Result<HostEvent,Error>{
  let value=codec::decode(bytes)?;let object=value.as_object().ok_or(Error::Invalid)?;
  if object.get("abi_version").and_then(Value::as_u64)!=Some(1){return Err(Error::Unsupported);}let id=object.get("request_id").and_then(Value::as_u64).ok_or(Error::Identity)?;
  if id>0{
   if id>0x7fffffff{return Err(Error::Identity);}let ok=object.get("ok").and_then(Value::as_bool).ok_or(Error::Invalid)?;
   if object.len()!=4||object.contains_key("result")!=ok||object.contains_key("error")==ok{return Err(Error::Invalid);}
   let result=if ok{Ok(object["result"].clone())}else{let e=object["error"].as_object().ok_or(Error::Invalid)?;Err(Error::Host{code:e.get("code").and_then(Value::as_str).ok_or(Error::Invalid)?.to_string(),message:e.get("message").and_then(Value::as_str).ok_or(Error::Invalid)?.to_string(),retryable:e.get("retryable").and_then(Value::as_bool).ok_or(Error::Invalid)?,details:e.get("details").cloned().unwrap_or(Value::Null)})};
   if !self.pending.remove(&(id as u32)){return Err(Error::Identity);}return Ok(HostEvent::Terminal{request:PendingRequest(id as u32),result});
  }
  if object.len()!=5{return Err(Error::Invalid);}let name=object.get("event").and_then(Value::as_str).ok_or(Error::Invalid)?.to_string();let sequence=object.get("sequence").and_then(Value::as_u64).ok_or(Error::Invalid)?;if sequence<=self.last_sequence||sequence>0xffffffff{return Err(Error::Identity);}self.last_sequence=sequence;let payload=object.get("payload").ok_or(Error::Invalid)?.clone();
  if name=="capabilities_changed"{self.capabilities.clear();for item in payload.get("capabilities").and_then(Value::as_array).ok_or(Error::Invalid)?{self.capabilities.insert(item.as_str().ok_or(Error::Invalid)?.to_string());}self.authorization_active=payload.get("active").and_then(Value::as_bool).ok_or(Error::Invalid)?;}
  Ok(HostEvent::Event{name,sequence,payload})
 }
 pub(crate) fn retire(&mut self)->Vec<HostEvent>{self.active=false;let pending=core::mem::take(&mut self.pending);pending.into_iter().map(|id|HostEvent::Terminal{request:PendingRequest(id),result:Err(Error::Retired)}).collect()}
}
