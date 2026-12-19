//! FFI definitions for interacting with `LonoCGroup`

use core::ffi::c_int;
use core::marker::{PhantomData, PhantomPinned};
use std::ffi::c_float;

use crate::ffi::LonoC;

#[repr(C)]
pub struct LonoCGroup {
    _data: (),
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
}

unsafe extern "C" {
    pub fn lonoc_drop_group(group: *mut LonoCGroup);
    pub fn lonoc_create_group(lonoc: *mut LonoC, group: *mut *mut LonoCGroup) -> c_int;
    pub fn lonoc_set_volume_of_group(group: *mut LonoCGroup, volume: c_float) -> c_int;
    pub fn lonoc_get_volume_of_group(group: *const LonoCGroup, volume: *mut c_float) -> c_int;
}
