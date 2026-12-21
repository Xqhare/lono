//! FFI definitions for interacting with `LonoCSound`
//! See lonoc/lonoc.h for full C API docs

use core::ffi::{c_char, c_float, c_int};
use core::marker::{PhantomData, PhantomPinned};

use crate::ffi::LonoC;
use crate::ffi::group::LonoCGroup;

#[repr(C)]
pub struct LonoCSound {
    _data: [u8; 0],
    _marker: PhantomData<(*mut u8, PhantomPinned)>,
}

pub struct RawSound(*mut LonoCSound);
impl Drop for RawSound {
    fn drop(&mut self) {
        unsafe {
            lonoc_drop_sound(self.0);
        }
    }
}

impl RawSound {
    pub fn new(ptr: *mut LonoCSound) -> RawSound {
        RawSound(ptr)
    }
    pub fn as_ptr(&mut self) -> *mut LonoCSound {
        self.0
    }
    pub fn as_const_ptr(&self) -> *const LonoCSound {
        self.0
    }
}

unsafe extern "C" {
    pub fn lonoc_drop_sound(sound: *mut LonoCSound);
    /// `group` may be `NULL` for no group
    /// `new_sound` must be freed manually via `lonoc_drop_sound`
    pub fn lonoc_copy_sound(
        lonoc: *mut LonoC,
        new_sound: *mut *mut LonoCSound,
        base_sound: *const LonoCSound,
        group: *mut LonoCGroup,
        pre_decode_sound: bool,
    ) -> c_int;
    /// `group` may be `NULL` for no group
    /// `new_sound` must be freed manually via `lonoc_drop_sound`
    pub fn lonoc_create_sound(
        lonoc: *mut LonoC,
        new_sound: *mut *mut LonoCSound,
        file_path: *const c_char,
        streamed: bool,
        sound_group: *mut LonoCGroup,
    ) -> c_int;
    pub fn lonoc_is_automatically_resetting_sound(
        sound: *const LonoCSound,
        is_automatic: *mut bool,
    ) -> c_int;
    pub fn lonoc_automatic_reset_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_manual_reset_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_is_sound_playing(sound: *const LonoCSound) -> bool;
    pub fn lonoc_is_sound_at_end(sound: *const LonoCSound) -> bool;
    pub fn lonoc_is_sound_looping(sound: *const LonoCSound) -> bool;
    pub fn lonoc_set_volume_of_sound(sound: *mut LonoCSound, volume: c_float) -> c_int;
    pub fn lonoc_get_volume_of_sound(sound: *const LonoCSound, volume: *mut c_float) -> c_int;
    pub fn lonoc_seek_to_start_of_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_stop_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_reset_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_start_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_set_loop_sound(sound: *mut LonoCSound, is_looping: bool) -> c_int;
    pub fn lonoc_loop_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_unloop_sound(sound: *mut LonoCSound) -> c_int;
    pub fn lonoc_rest_playtime_of_sound(
        sound: *const LonoCSound,
        playtime_seconds_left: *mut c_float,
    ) -> c_int;
    pub fn lonoc_fade_in_sound(
        sound: *mut LonoCSound,
        volume_start: c_float,
        volume_end: c_float,
        fade_length_in_milliseconds: u64,
    ) -> c_int;
    pub fn lonoc_fade_out_sound(
        lonoc: *mut LonoC,
        sound: *mut LonoCSound,
        fade_length_in_milliseconds: u64,
    ) -> c_int;
    pub fn lonoc_fade_out_and_stop_sound(
        sound: *mut LonoCSound,
        fade_length_in_milliseconds: u64,
    ) -> c_int;
    pub fn lonoc_crossfade_sound(
        lonoc: *mut LonoC,
        current_sound: *mut LonoCSound,
        next_sound: *mut LonoCSound,
        fade_length_in_milliseconds: u64,
    ) -> c_int;
    pub fn lonoc_start_in_milliseconds_sound(
        lonoc: *mut LonoC,
        sound: *mut LonoCSound,
        milliseconds_until_start: u64,
    ) -> c_int;
    pub fn lonoc_stop_in_milliseconds_sound(
        lonoc: *mut LonoC,
        sound: *mut LonoCSound,
        milliseconds_until_stop: u64,
    ) -> c_int;
}
