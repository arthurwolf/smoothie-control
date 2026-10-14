use alloc::{alloc::{alloc,dealloc,Layout},vec::Vec};
use crate::client::Error;
#[link(wasm_import_module="smoothie_control_v1")]
extern "C" {
 #[link_name="host_request"] fn request_import(ptr:u32,len:u32)->i32;
 #[link_name="host_read_event"] fn event_import(ptr:u32,capacity:u32)->i32;
 #[link_name="host_log"] fn log_import(level:u32,ptr:u32,len:u32)->i32;
 #[link_name="host_now_ms"] fn now_import()->f64;
}
static mut ALLOCATIONS: [(u32,u32);32] = [(0,0);32];
/// Narrow raw-memory boundary; the host may retain no Rust pointer after the import returns.
pub(crate) fn request(bytes:&[u8])->i32 { unsafe {request_import(bytes.as_ptr() as u32,bytes.len() as u32)} }
pub(crate) fn log(level:u32,bytes:&[u8])->i32 { unsafe {log_import(level,bytes.as_ptr() as u32,bytes.len() as u32)} }
pub(crate) fn now()->f64 { unsafe {now_import()} }
pub(crate) fn next_event(maximum:usize)->Result<Option<Vec<u8>>,Error> {
 let size=unsafe {event_import(0,0)};if size<0{return Err(Error::Immediate(size));}if size==0{return Ok(None);}if size as usize>maximum{return Err(Error::Exhausted);}
 let mut bytes=alloc::vec![0;size as usize];let count=unsafe {event_import(bytes.as_mut_ptr() as u32,size as u32)};
 if count<0{return Err(Error::Immediate(count));}if count!=size{return Err(Error::Invalid);}Ok(Some(bytes))
}
/// Copy only live wasm32 linear memory. A zero span is allowed solely for the separately handled pull wake-up.
pub(crate) fn copy(ptr:u32,len:u32)->Result<Vec<u8>,Error> {
 if ptr==0||len==0||len>65536{return Err(Error::Invalid);}
 #[cfg(target_arch="wasm32")]
 let maximum=core::arch::wasm32::memory_size::<0>().checked_mul(65536).ok_or(Error::Invalid)?;
 #[cfg(not(target_arch="wasm32"))]
 let maximum=0usize;
 let begin=ptr as usize;if begin>maximum||len as usize>maximum-begin{return Err(Error::Invalid);}
 // SAFETY: current memory span checked above; no guest call occurs while borrowing it.
 Ok(unsafe {core::slice::from_raw_parts(ptr as *const u8,len as usize)}.to_vec())
}
/// Allocation ledger prevents mismatched host frees from corrupting the guest allocator.
pub fn export_alloc(size:u32)->u32 {
 if size==0||size>65536{return 0;}let layout=match Layout::from_size_align(size as usize,8){Ok(v)=>v,Err(_)=>return 0};
 unsafe {
  let mut slot=None;for n in 0..32 {if ALLOCATIONS[n].0==0{slot=Some(n);break;}}let n=match slot{Some(n)=>n,None=>return 0};
  let ptr=alloc(layout);if ptr.is_null(){return 0;}let address=ptr as u32;ALLOCATIONS[n]=(address,size);address
 }
}
pub fn export_free(ptr:u32,size:u32) {
 unsafe {
  for n in 0..32 {if ALLOCATIONS[n]==(ptr,size)&&ptr!=0 {ALLOCATIONS[n]=(0,0);if let Ok(layout)=Layout::from_size_align(size as usize,8){dealloc(ptr as *mut u8,layout);}return;}}
 }
}
