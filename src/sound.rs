use std::time::Duration;

use athena::slot_map::SlotMapIndex;
use nemesis::NemesisError;

use crate::{
    GroupIndex, Lono,
    error::{LonoResult, new_lono_error},
    ffi::sound::{
        LonoCSound, RawSound, lonoc_automatic_reset_sound, lonoc_crossfade_sound,
        lonoc_fade_in_sound, lonoc_fade_out_and_stop_sound, lonoc_fade_out_sound,
        lonoc_get_volume_of_sound, lonoc_is_automatically_resetting_sound, lonoc_is_sound_at_end,
        lonoc_is_sound_looping, lonoc_is_sound_playing, lonoc_loop_sound, lonoc_manual_reset_sound,
        lonoc_reset_sound, lonoc_rest_playtime_of_sound, lonoc_seek_to_start_of_sound,
        lonoc_set_loop_sound, lonoc_set_volume_of_sound, lonoc_start_in_milliseconds_sound,
        lonoc_start_sound, lonoc_stop_in_milliseconds_sound, lonoc_stop_sound, lonoc_unloop_sound,
    },
    utils::check,
};

pub struct Sound {
    raw: RawSound,
    group_idx: Option<GroupIndex>,
    streamed: bool,
}

/// The index of a `Sound` in `Lono`
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct SoundIndex(SlotMapIndex);

impl SoundIndex {
    pub(crate) fn as_idx(self) -> SlotMapIndex {
        self.0
    }
    pub(crate) fn new(idx: SlotMapIndex) -> SoundIndex {
        SoundIndex(idx)
    }
}

impl Sound {
    pub fn new(raw: RawSound, group_idx: Option<GroupIndex>, streamed: bool) -> Sound {
        Sound {
            raw,
            group_idx,
            streamed,
        }
    }
    pub fn raw(&mut self) -> &mut RawSound {
        &mut self.raw
    }
    pub fn associated_group(&self) -> Option<GroupIndex> {
        self.group_idx
    }
    pub fn is_streamed(&self) -> bool {
        self.streamed
    }
}

impl Lono {
    /// Check if a sound is automatically resetting itself.
    pub fn is_sound_auto_resetting(&self, sound: SoundIndex) -> LonoResult<bool> {
        let mut bool = false;
        check(unsafe {
            lonoc_is_automatically_resetting_sound(self.get_sound_const_ptr(sound)?, &raw mut bool)
        })?;
        Ok(bool)
    }
    /// Turn on the automatic reset of a sound (default behaviour)
    pub fn sound_auto_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_automatic_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Turn off the automatic reset of a sound
    pub fn sound_manual_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_manual_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Check if a sound is playing right now
    pub fn is_sound_playing(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_playing(self.get_sound_const_ptr(sound)?)) }
    }
    /// Check if a sound has reached its end
    pub fn is_sound_at_end(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_at_end(self.get_sound_const_ptr(sound)?)) }
    }
    /// Check if a sound is set to loop
    pub fn is_sound_looping(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_looping(self.get_sound_const_ptr(sound)?)) }
    }
    /// Set the current sound volume.
    ///
    /// The volume may be between `0.0` (silence) and `1.0`.
    /// [`Lono`] has more information about the volume.
    pub fn set_sound_volume(&mut self, sound: SoundIndex, volume: f32) -> LonoResult<()> {
        check(unsafe { lonoc_set_volume_of_sound(self.get_sound_ptr(sound)?, volume) })
    }
    /// Get the current sound volume.
    ///
    /// The volume may be between `0.0` (silence) and `1.0`.
    /// [`Lono`] has more information about the volume.
    pub fn get_sound_volume(&self, sound: SoundIndex) -> LonoResult<f32> {
        let mut vol = 0.0;
        check(unsafe {
            lonoc_get_volume_of_sound(self.get_sound_const_ptr(sound)?, &raw mut vol)
        })?;
        Ok(vol)
    }
    /// Seek to the start of a sound.
    ///
    /// Works with playing and stopped sounds.
    pub fn sound_seek_to_start(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_seek_to_start_of_sound(self.get_sound_ptr(sound)?) })
    }
    /// Stop a sound playing.
    pub fn sound_stop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_stop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Reset a sound.
    ///
    /// Only needed if automatic reset for a sound has been turned off.
    pub fn sound_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Start a sound.
    ///
    /// If automatic reset is turned off, and the sound was stopped during its playtime, it
    /// will continue from where it left off.
    pub fn sound_start(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_start_sound(self.get_sound_ptr(sound)?) })
    }
    /// Explicitly set if the sound should loop.
    pub fn sound_set_looping(&mut self, sound: SoundIndex, is_looping: bool) -> LonoResult<()> {
        check(unsafe { lonoc_set_loop_sound(self.get_sound_ptr(sound)?, is_looping) })
    }
    /// Set a sound to loop
    pub fn sound_loop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_loop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Set a sound to not loop
    pub fn sound_unloop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_unloop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Get the rest playtime of the sound.
    ///
    /// The returned float is in seconds, and accurate to ~10ms
    pub fn sound_rest_playtime(&self, sound: SoundIndex) -> LonoResult<f32> {
        let mut rest = 0.0;
        check(unsafe {
            lonoc_rest_playtime_of_sound(self.get_sound_const_ptr(sound)?, &raw mut rest)
        })?;
        Ok(rest)
    }
    /// Set a sound to be faded in when started.
    pub fn sound_fade_in(
        &mut self,
        sound: SoundIndex,
        volume_start: f32,
        volume_end: f32,
        fade_length: Duration,
    ) -> LonoResult<()> {
        let fade_length_milliseconds = u64::try_from(fade_length.as_millis())
            .map_err(|err| NemesisError::new("Lono error", err))?;
        check(unsafe {
            lonoc_fade_in_sound(
                self.get_sound_ptr(sound)?,
                volume_start,
                volume_end,
                fade_length_milliseconds,
            )
        })
    }
    /// Set a sound to fade out over its final N ms.
    pub fn sound_fade_out(&mut self, sound: SoundIndex, fade_length: Duration) -> LonoResult<()> {
        let fade_length_milliseconds = u64::try_from(fade_length.as_millis())
            .map_err(|err| NemesisError::new("Lono error", err))?;
        check(unsafe {
            lonoc_fade_out_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                fade_length_milliseconds,
            )
        })
    }
    /// Set a sound to fade out and stop right now.
    pub fn sound_fade_out_and_stop(
        &mut self,
        sound: SoundIndex,
        fade_length: Duration,
    ) -> LonoResult<()> {
        let fade_length_milliseconds = u64::try_from(fade_length.as_millis())
            .map_err(|err| NemesisError::new("Lono error", err))?;
        check(unsafe {
            lonoc_fade_out_and_stop_sound(self.get_sound_ptr(sound)?, fade_length_milliseconds)
        })
    }
    /// Crossfade two sounds into each other.
    pub fn sound_crossfade(
        &mut self,
        current_sound: SoundIndex,
        next_sound: SoundIndex,
        fade_length: Duration,
    ) -> LonoResult<()> {
        if current_sound == next_sound {
            return Err(new_lono_error("Cannot crossfade a sound with itself!"));
        }
        let fade_length_milliseconds = u64::try_from(fade_length.as_millis())
            .map_err(|err| NemesisError::new("Lono error", err))?;
        check(unsafe {
            lonoc_crossfade_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(current_sound)?,
                self.get_sound_ptr(next_sound)?,
                fade_length_milliseconds,
            )
        })
    }
    /// Schedule a sound to start in the future
    pub fn sound_start_in_milliseconds(
        &mut self,
        sound: SoundIndex,
        milliseconds_until_start: u64,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_start_in_milliseconds_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                milliseconds_until_start,
            )
        })
    }
    /// Schedule a sound to stop in the future
    pub fn sound_stop_in_milliseconds(
        &mut self,
        sound: SoundIndex,
        milliseconds_until_stop: u64,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_stop_in_milliseconds_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                milliseconds_until_stop,
            )
        })
    }
    pub(crate) fn get_sound_ptr(&mut self, sound: SoundIndex) -> LonoResult<*mut LonoCSound> {
        Ok(self
            .sounds
            .get_mut(sound.as_idx())
            .ok_or_else(|| {
                new_lono_error("Invalid 'SoundIndex'. The sound was probably removed earlier.")
            })?
            .raw
            .as_ptr())
    }
    pub(crate) fn get_sound_const_ptr(&self, sound: SoundIndex) -> LonoResult<*const LonoCSound> {
        Ok(self
            .sounds
            .get(sound.as_idx())
            .ok_or_else(|| {
                new_lono_error("Invalid 'SoundIndex'. The sound was probably removed earlier.")
            })?
            .raw
            .as_const_ptr())
    }
}
