//! FFI definitions for interacting with `LonoCGroup`
//! See lonoc/lonoc.h for full C API docs

use core::ffi::{c_float, c_int};
use core::marker::{PhantomData, PhantomPinned};

use crate::ffi::LonoC;

#[repr(C)]
pub struct LonoCGroup {
    _data: [u8; 0],
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
}

pub struct RawGroup(*mut LonoCGroup);
impl Drop for RawGroup {
    fn drop(&mut self) {
        unsafe {
            lonoc_drop_group(self.0);
        }
    }
}

impl RawGroup {
    pub fn new(ptr: *mut LonoCGroup) -> RawGroup {
        RawGroup(ptr)
    }
    pub fn as_ptr(&mut self) -> *mut LonoCGroup {
        self.0
    }
    pub fn as_const_ptr(&self) -> *const LonoCGroup {
        self.0
    }
}

unsafe extern "C" {
    pub fn lonoc_drop_group(group: *mut LonoCGroup);
    /// `group` must be freed manually via `lonoc_drop_group`
    pub fn lonoc_create_group(lonoc: *mut LonoC, group: *mut *mut LonoCGroup) -> c_int;
    pub fn lonoc_set_volume_of_group(group: *mut LonoCGroup, volume: c_float) -> c_int;
    pub fn lonoc_get_volume_of_group(group: *const LonoCGroup, volume: *mut c_float) -> c_int;
}
