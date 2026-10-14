//! Synthetic interoperability fixture. No transport or machine connection exists.
#![no_std]
use core::{alloc::{GlobalAlloc, Layout}, cell::UnsafeCell};
use smoothie_control_plugin::{Application, Client, Error, HostEvent, Value};

// Test-only bounded allocator: fixed aligned slots make reuse and exhaustion explicit.
// This is deliberately not advertised as a production SDK allocator.
#[repr(align(4096))]
struct Slot([u8; 4096]);
struct Arena { slots: UnsafeCell<[Slot; 256]>, used: UnsafeCell<[bool; 256]> }
unsafe impl Sync for Arena {} // ABI admission rejects threads and recursive export entry.
unsafe impl GlobalAlloc for Arena {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        if layout.size() > 4096 || layout.align() > 4096 { return core::ptr::null_mut(); }
        let used = &mut *self.used.get();
        for index in 0..256 {
            if !used[index] {
                used[index] = true;
                return (*self.slots.get())[index].0.as_mut_ptr();
            }
        }
        core::ptr::null_mut()
    }
    unsafe fn dealloc(&self, pointer: *mut u8, _: Layout) {
        let base = (*self.slots.get()).as_ptr() as usize;
        let offset = (pointer as usize).wrapping_sub(base);
        if offset < 256 * 4096 && offset % 4096 == 0 {
            (*self.used.get())[offset / 4096] = false;
        }
    }
}
#[global_allocator]
static ALLOCATOR: Arena = Arena {
    slots: UnsafeCell::new([const { Slot([0; 4096]) }; 256]),
    used: UnsafeCell::new([false; 256]),
};
#[panic_handler]
fn panic(_: &core::panic::PanicInfo<'_>) -> ! { core::arch::wasm32::unreachable() }
static mut COMPLETIONS: u32 = 0;
static mut FAILURES: u32 = 0;
static mut RETIRED: u32 = 0;
static mut INVALID_RESULTS: u32 = 0;
static mut HAS_STATE: bool = false;
#[derive(Default)]
struct Fixture;
impl Application for Fixture {
    fn initialize(&mut self, client: &mut Client, _: Value) -> Result<(), Error> {
        unsafe { HAS_STATE=client.has_capability("state"); }
        client.state_get("fixture")?;
        client.state_set("fixture", Value::from(42))?;
        client.back()?;
        client.dialog_open(serde_json::json!({"id":"fixture","text":"Fixture","choices":[{"id":"ok","label":"OK"}],"cancelable":true}))?;
        client.dialog_close("fixture", None)?;
        client.machine_request(serde_json::json!({"kind":"refresh_status"}))?;
        client.sound_tone(440.0, 20)?;
        client.asset_read("assets/fixture.txt", 5, 8, smoothie_control_plugin::AssetEncoding::Utf8)?;
        client.scene_present(serde_json::json!({"schema_version":"0.1","id":"fixture","root":{"id":"root","kind":"container"}}))?;
        client.finish(None)?;
        Ok(())
    }
    fn event(&mut self, client: &mut Client, event: HostEvent) -> Result<(), Error> {
        unsafe { HAS_STATE=client.has_capability("state"); }
        if let HostEvent::Terminal { result, .. } = event {
            unsafe {
                COMPLETIONS += 1;
                if let Err(error)=result {
                    FAILURES += 1;
                    match error { Error::Retired=>RETIRED+=1, Error::Host {..}=>{}, _=>INVALID_RESULTS+=1 }
                }
            }
        }
        Ok(())
    }
    fn shutdown(&mut self, _: &mut Client) -> Result<(), Error> { unsafe { HAS_STATE=false; } Ok(()) }
}
smoothie_control_plugin::export_plugin!(Fixture);
#[no_mangle]
pub extern "C" fn fixture_completions() -> u32 { unsafe { COMPLETIONS } }
#[no_mangle]
pub extern "C" fn fixture_failures() -> u32 { unsafe { FAILURES } }
#[no_mangle]
pub extern "C" fn fixture_retired() -> u32 { unsafe { RETIRED } }
#[no_mangle]
pub extern "C" fn fixture_invalid_results() -> u32 { unsafe { INVALID_RESULTS } }
#[no_mangle]
pub extern "C" fn fixture_has_state() -> i32 { unsafe { HAS_STATE as i32 } }
