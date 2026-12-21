//! FFI definitions for interacting with `LonoC` and `LonoCDevice`
//!
//! Kind of the base of `LonoC`
//! See lonoc/lonoc.h for full C API docs

use core::ffi::{c_char, c_float, c_int};
use core::marker::{PhantomData, PhantomPinned};

pub mod group;
pub mod sound;

// TODO: Consider: Add a function to lonoc, exposing the `LONOC_MAX_DEVICE_NAME_LEN` const -> Add a simple test to ensure the below number is correct.
//
// Also: Maybe that can be pushed to compile time?
//
// `const uint32_t lonoc_max_device_name_len() {
//      return LONOC_MAX_DEVICE_NAME_LEN; // <- May be a size_t? unsure
// }`
//
// Well:
// `main.c:5:1: warning: type qualifiers ignored on function return type [-Wignored-qualifiers]
//     5 | const int funny() {
//       | ^~~~~
// `
//
pub const LONOC_MAX_DEVICE_NAME_LEN: usize = 256;

#[repr(C)]
pub struct LonoC {
    _data: [u8; 0],
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
}

impl Drop for LonoC {
    fn drop(&mut self) {
        unsafe {
            lonoc_drop(self);
        }
    }
}

#[repr(C)]
pub struct LonoCDevice {
    pub device_id: u32,
    pub is_default: i32,
    pub name: [c_char; LONOC_MAX_DEVICE_NAME_LEN],
}

unsafe extern "C" {
    pub fn lonoc_drop(lonoc: *mut LonoC);
    pub fn lonoc_set_master_volume(lonoc: *mut LonoC, volume: c_float) -> c_int;
    pub fn lonoc_get_master_volume(lonoc: *const LonoC, volume: *mut c_float) -> c_int;
    pub fn lonoc_devices_drop(devices: *mut LonoCDevice);
    /// `out_devices` is heap allocated and must be freed with `lonoc_devices_drop` manually
    pub fn lonoc_all_devices(
        lonoc: *mut LonoC,
        out_devices: *mut *mut LonoCDevice,
        out_devices_amount: *mut u32,
    ) -> c_int;
    /// `device_id` may be `NULL` to attach the system default audio playback device
    pub fn lonoc_attach_device(lonoc: *mut LonoC, device_id: *const u32) -> c_int;
    /// `lonoc` must be freed manually via `lonoc_drop`
    pub fn lonoc_create(lonoc: *mut *mut LonoC) -> c_int;
    pub fn lonoc_sys_default_init(lonoc: *mut *mut LonoC) -> c_int;
}
