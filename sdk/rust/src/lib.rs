#![no_std]
extern crate alloc;
pub mod abi;
mod raw;
mod codec;
mod client;
mod runtime;
pub use client::{Client, Error, HostEvent, PendingRequest, DeliveryMode, AssetEncoding, NavigationMode};
pub use runtime::{Application, Plugin};
pub use serde_json::Value;
pub use raw::{export_alloc, export_free};
/// Export glue only; applications provide their own allocator and panic handler.
#[macro_export]
macro_rules! export_plugin {
 ($application:ty) => {
  static mut SC_PLUGIN: Option<$crate::Plugin<$application>> = None;
  static mut SC_ENTERED: bool = false;
  #[no_mangle] pub extern "C" fn sc_abi_version()->i32 { 1 }
  #[no_mangle] pub extern "C" fn sc_alloc(size:u32)->u32 { $crate::export_alloc(size) }
  #[no_mangle] pub extern "C" fn sc_free(ptr:u32,size:u32) { $crate::export_free(ptr,size); }
  #[no_mangle] pub extern "C" fn sc_init(ptr:u32,len:u32)->i32 {
   // SAFETY: ABI v1 forbids threads and recursive exports. Guard remains set through user hooks.
   unsafe {
    if SC_ENTERED || SC_PLUGIN.is_some() { return -6; }
    SC_ENTERED=true;
    let result=$crate::Plugin::<$application>::initialize(ptr,len);
    let status=match result { Ok(plugin)=>{SC_PLUGIN=Some(plugin);0},Err(error)=>error.status() };
    SC_ENTERED=false;status
   }
  }
  #[no_mangle] pub extern "C" fn sc_on_event(ptr:u32,len:u32)->i32 {
   unsafe {
    if SC_ENTERED { return -6; } SC_ENTERED=true;
    let status=match SC_PLUGIN.as_mut() { Some(plugin)=>plugin.on_event(ptr,len).map(|_|0).unwrap_or_else(|e|e.status()),None=>-8 };
    SC_ENTERED=false;status
   }
  }
  #[no_mangle] pub extern "C" fn sc_shutdown()->i32 {
   unsafe {
    if SC_ENTERED { return -6; } SC_ENTERED=true;
    let status=match SC_PLUGIN.take() {Some(mut plugin)=>plugin.shutdown().map(|_|0).unwrap_or_else(|e|e.status()),None=>0};
    SC_ENTERED=false;status
   }
  }
 };
}
