//! FFI definitions for interacting with `LonoC` and `LonoCDevice`
//!
//! Kind of the base of `LonoC`
//! See lonoc/lonoc.h for full C API docs

use core::ffi::{c_char, c_float, c_int};
use core::marker::{PhantomData, PhantomPinned};

pub mod group;
pub mod sound;

pub const LONOC_MAX_DEVICE_NAME_LEN: usize = 256;

#[repr(C)]
pub struct LonoC {
    _data: [u8; 0],
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
}

pub struct RawLono(*mut LonoC);

impl Drop for RawLono {
    fn drop(&mut self) {
        unsafe {
            lonoc_drop(self.0);
        }
    }
}

impl RawLono {
    pub fn new(ptr: *mut LonoC) -> RawLono {
        RawLono(ptr)
    }
    pub fn as_ptr(&mut self) -> *mut LonoC {
        self.0
    }
    pub fn as_const_ptr(&self) -> *const LonoC {
        self.0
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
    #[expect(
        clippy::allow_attributes,
        reason = "expect doesnt work on the line below"
    )]
    #[allow(
        dead_code,
        reason = "Used only in the test `device_name_eq_across_c_and_rust`"
    )]
    pub fn lonoc_max_device_name_len() -> usize;
}

#[test]
fn device_name_eq_across_c_and_rust() {
    let c_length = unsafe { lonoc_max_device_name_len() };
    assert_eq!(c_length, LONOC_MAX_DEVICE_NAME_LEN)
}
