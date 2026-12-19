//! FFI definitions for interacting with `LonoC` and `LonoCDevice`
//!
//! Kind of the base of `LonoC`

use core::ffi::{c_char, c_int};
use core::marker::{PhantomData, PhantomPinned};
use std::ffi::c_float;

pub mod group;
pub mod sound;

pub const LONOC_MAX_DEVICE_NAME_LEN: usize = 256;

#[repr(C)]
pub struct LonoC {
    _data: (),
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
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
    pub fn lonoc_get_master_volume(lonoc: *mut LonoC, volume: *mut c_float) -> c_int;
    pub fn lonoc_devices_drop(devices: *mut LonoCDevice);
    pub fn lonoc_all_devices(
        lonoc: *mut LonoC,
        out_devices: *mut *mut LonoCDevice,
        out_devices_amount: *mut u32,
    ) -> c_int;
    pub fn lonoc_attach_device(lonoc: *mut LonoC, device_id: u32) -> c_int;
    pub fn lonoc_create(lonoc: *mut *mut LonoC) -> c_int;
    pub fn lonoc_sys_default_init(lonoc: *mut *mut LonoC) -> c_int;
}
