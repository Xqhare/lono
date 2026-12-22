use std::time::Duration;

use athena::slot_map::SlotMapIndex;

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
    utils::{check, dur_to_ms},
};

pub struct Sound {
    raw: RawSound,
    group_idx: Option<GroupIndex>,
    streamed: bool,
}

/// Generational handle identifying a loaded sound inside [`Lono`].
///
/// Created by [`Lono::sound_create()`] or [`Lono::sound_copy()`]. This handle is cheap to `Copy`
/// and prevents accidental aliasing if a sound is removed and a new sound later reuses the slot.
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
    /// Checks whether automatic reset is enabled for a sound.
    ///
    /// When enabled (the default), restarting a previously played, stopped, or faded sound
    /// automatically resets its scheduled start/stop times, fades, and playback cursor back to
    /// frame `0`.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to query.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing `true` if auto-reset is enabled, or `false` if manual reset is
    /// active.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, or if the C backend rejects
    /// the handle.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(lono.is_sound_auto_resetting(sfx).unwrap());
    /// ```
    pub fn is_sound_auto_resetting(&self, sound: SoundIndex) -> LonoResult<bool> {
        let mut bool = false;
        check(unsafe {
            lonoc_is_automatically_resetting_sound(self.get_sound_const_ptr(sound)?, &raw mut bool)
        })?;
        Ok(bool)
    }
    /// Enables automatic reset on replay for a sound (the default behaviour).
    ///
    /// With automatic reset enabled, calling [`Lono::sound_start()`],
    /// [`Lono::sound_start_in_future()`], [`Lono::sound_fade_in()`], or
    /// [`Lono::sound_crossfade()`] lazily resets stale stop/start schedules, fades, and cursor
    /// position before playback begins.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to configure.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.sound_manual_reset(sfx).unwrap();
    /// assert!(lono.sound_auto_reset(sfx).is_ok());
    /// assert!(lono.is_sound_auto_resetting(sfx).unwrap());
    /// ```
    pub fn sound_auto_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_automatic_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Disables automatic reset for a sound so it can be paused and resumed in place.
    ///
    /// When manual reset is active, stopping a sound preserves its playback cursor so a subsequent
    /// [`Lono::sound_start()`] resumes from the same frame. Call [`Lono::sound_reset()`] manually
    /// after scheduled stops or fades.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to configure.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// assert!(lono.sound_manual_reset(track).is_ok());
    /// assert!(!lono.is_sound_auto_resetting(track).unwrap());
    /// ```
    pub fn sound_manual_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_manual_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Checks whether a sound is currently playing.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to query.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing `true` if the sound is currently playing, `false` otherwise.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(!lono.is_sound_playing(sfx).unwrap());
    /// lono.sound_start(sfx).unwrap();
    /// assert!(lono.is_sound_playing(sfx).unwrap());
    /// ```
    pub fn is_sound_playing(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_playing(self.get_sound_const_ptr(sound)?)) }
    }
    /// Checks whether a sound has reached the end of its audio data.
    ///
    /// Useful for reclaiming finished one-shot sound copies or checking completion when automatic
    /// reset is disabled.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to query.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing `true` if the sound has reached its end, `false` otherwise.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(!lono.is_sound_at_end(sfx).unwrap());
    /// ```
    pub fn is_sound_at_end(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_at_end(self.get_sound_const_ptr(sound)?)) }
    }
    /// Checks whether a sound is configured to loop continuously.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to query.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing `true` if looping is enabled, `false` otherwise.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// assert!(!lono.is_sound_looping(track).unwrap());
    /// lono.sound_loop(track).unwrap();
    /// assert!(lono.is_sound_looping(track).unwrap());
    /// ```
    pub fn is_sound_looping(&self, sound: SoundIndex) -> LonoResult<bool> {
        unsafe { Ok(lonoc_is_sound_looping(self.get_sound_const_ptr(sound)?)) }
    }
    /// Sets the individual volume multiplier of a sound.
    ///
    /// This value is preserved across automatic resets. See [`Lono`] for details on the 3-tier
    /// volume system.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of the target sound.
    /// * `volume` - Linear volume multiplier (`0.0` for silence, `1.0` for unity gain; values
    ///   above `1.0` amplify).
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(lono.set_sound_volume(sfx, 0.6).is_ok());
    /// ```
    pub fn set_sound_volume(&mut self, sound: SoundIndex, volume: f32) -> LonoResult<()> {
        check(unsafe { lonoc_set_volume_of_sound(self.get_sound_ptr(sound)?, volume) })
    }
    /// Gets the current individual volume multiplier of a sound.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of the target sound.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the sound's current linear volume multiplier.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.set_sound_volume(sfx, 0.4).unwrap();
    /// let vol = lono.get_sound_volume(sfx).unwrap();
    /// assert!((vol - 0.4).abs() < f32::EPSILON);
    /// ```
    pub fn get_sound_volume(&self, sound: SoundIndex) -> LonoResult<f32> {
        let mut vol = 0.0;
        check(unsafe {
            lonoc_get_volume_of_sound(self.get_sound_const_ptr(sound)?, &raw mut vol)
        })?;
        Ok(vol)
    }
    /// Seeks a sound's playback cursor back to frame `0`.
    ///
    /// Works whether the sound is currently playing or stopped.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to rewind.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, or if `miniaudio` fails to
    /// seek the underlying data source.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.sound_start(sfx).unwrap();
    /// assert!(lono.sound_seek_to_start(sfx).is_ok());
    /// ```
    pub fn sound_seek_to_start(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_seek_to_start_of_sound(self.get_sound_ptr(sound)?) })
    }
    /// Stops a currently playing sound immediately.
    ///
    /// If the sound is already stopped, this succeeds as a no-op. Stopping does not rewind the
    /// cursor immediately; if auto-reset is enabled, the sound will rewind on the next
    /// [`Lono::sound_start()`].
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to stop.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, or if `miniaudio` fails to
    /// stop the sound.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.sound_start(sfx).unwrap();
    /// assert!(lono.sound_stop(sfx).is_ok());
    /// assert!(!lono.is_sound_playing(sfx).unwrap());
    /// ```
    pub fn sound_stop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_stop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Stops a sound and resets its scheduled start/stop times, fades, and cursor to frame `0`.
    ///
    /// Only needed manually when automatic reset has been turned off via
    /// [`Lono::sound_manual_reset()`], or when you want to cancel a pending fade immediately.
    /// Does not modify the sound's configured volume.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to reset.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, or if `miniaudio` fails to
    /// stop or seek the sound.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.sound_manual_reset(sfx).unwrap();
    /// lono.sound_start(sfx).unwrap();
    /// assert!(lono.sound_reset(sfx).is_ok());
    /// assert!(!lono.is_sound_playing(sfx).unwrap());
    /// ```
    pub fn sound_reset(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_reset_sound(self.get_sound_ptr(sound)?) })
    }
    /// Starts playing a sound immediately.
    ///
    /// If the sound is already playing, this succeeds as a no-op. If automatic reset is enabled
    /// (the default) and the sound was previously played, stopped, or faded, it is lazily reset to
    /// frame `0` before starting. If automatic reset is disabled, a stopped sound resumes from
    /// where it left off.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to start.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, or if `miniaudio` fails to
    /// reset or start the sound.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(lono.sound_start(sfx).is_ok());
    /// assert!(lono.is_sound_playing(sfx).unwrap());
    /// ```
    pub fn sound_start(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_start_sound(self.get_sound_ptr(sound)?) })
    }
    /// Explicitly enables or disables looping for a sound.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to configure.
    /// * `is_looping` - `true` to loop continuously, `false` to stop at the end of the file.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// assert!(lono.sound_set_looping(track, true).is_ok());
    /// assert!(lono.is_sound_looping(track).unwrap());
    /// ```
    pub fn sound_set_looping(&mut self, sound: SoundIndex, is_looping: bool) -> LonoResult<()> {
        check(unsafe { lonoc_set_loop_sound(self.get_sound_ptr(sound)?, is_looping) })
    }
    /// Enables continuous looping for a sound.
    ///
    /// Shorthand for `lono.sound_set_looping(sound, true)`.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to loop.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// assert!(lono.sound_loop(track).is_ok());
    /// assert!(lono.is_sound_looping(track).unwrap());
    /// ```
    pub fn sound_loop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_loop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Disables looping for a sound (the default behaviour).
    ///
    /// Shorthand for `lono.sound_set_looping(sound, false)`.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to stop looping.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_loop(track).unwrap();
    /// assert!(lono.sound_unloop(track).is_ok());
    /// assert!(!lono.is_sound_looping(track).unwrap());
    /// ```
    pub fn sound_unloop(&mut self, sound: SoundIndex) -> LonoResult<()> {
        check(unsafe { lonoc_unloop_sound(self.get_sound_ptr(sound)?) })
    }
    /// Returns the remaining playback time of a currently playing sound in seconds.
    ///
    /// Accurate to approximately 10 ms.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of a currently playing sound.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the remaining playtime in seconds (`f32`).
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, the sound is not currently
    /// playing, or `miniaudio` fails to query the sound's cursor or total length.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_start(track).unwrap();
    /// let remaining = lono.sound_rest_playtime(track).unwrap();
    /// assert!(remaining >= 0.0);
    /// ```
    pub fn sound_rest_playtime(&self, sound: SoundIndex) -> LonoResult<f32> {
        let mut rest = 0.0;
        check(unsafe {
            lonoc_rest_playtime_of_sound(self.get_sound_const_ptr(sound)?, &raw mut rest)
        })?;
        Ok(rest)
    }
    /// Configures a volume fade-in ramp on a sound without starting playback.
    ///
    /// Call [`Lono::sound_start()`] afterward to begin playing with the fade. If the sound is
    /// stopped and automatic reset is enabled, any stale stop/fade state is cleared before the new
    /// fade-in is applied.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to fade in.
    /// * `volume_start` - Starting fade multiplier (typically `0.0`, or `-1.0` to start from the
    ///   current fade level).
    /// * `volume_end` - Ending fade multiplier (typically `1.0`).
    /// * `fade_length` - Duration of the fade-in ramp.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, `fade_length` exceeds
    /// `u64::MAX` milliseconds, or an automatic reset fails in `miniaudio`.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// assert!(lono.sound_fade_in(track, 0.0, 1.0, Duration::from_secs(2)).is_ok());
    /// assert!(lono.sound_start(track).is_ok());
    /// ```
    pub fn sound_fade_in(
        &mut self,
        sound: SoundIndex,
        volume_start: f32,
        volume_end: f32,
        fade_length: Duration,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_fade_in_sound(
                self.get_sound_ptr(sound)?,
                volume_start,
                volume_end,
                dur_to_ms(fade_length)?,
            )
        })
    }
    /// Schedules a playing sound to fade out over its final `fade_length` before stopping.
    ///
    /// Playback continues at normal volume until `fade_length` before the end of the file, then
    /// smoothly ramps down to silence and stops.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of a currently playing sound.
    /// * `fade_length` - Duration of the fade-out ramp at the end of the track.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, the sound is not currently
    /// playing, `fade_length` exceeds `u64::MAX` milliseconds, or `miniaudio` fails to query the
    /// sound's remaining playtime.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_start(track).unwrap();
    /// assert!(lono.sound_fade_out(track, Duration::from_secs(2)).is_ok());
    /// ```
    pub fn sound_fade_out(&mut self, sound: SoundIndex, fade_length: Duration) -> LonoResult<()> {
        check(unsafe {
            lonoc_fade_out_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                dur_to_ms(fade_length)?,
            )
        })
    }
    /// Immediately begins fading out a sound and stops it once the fade completes.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to fade out and stop.
    /// * `fade_length` - Duration of the fade-out ramp before stopping.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, `fade_length` exceeds
    /// `u64::MAX` milliseconds, or `miniaudio` fails to schedule the fade-out stop.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_start(track).unwrap();
    /// assert!(lono.sound_fade_out_and_stop(track, Duration::from_secs(1)).is_ok());
    /// ```
    pub fn sound_fade_out_and_stop(
        &mut self,
        sound: SoundIndex,
        fade_length: Duration,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_fade_out_and_stop_sound(self.get_sound_ptr(sound)?, dur_to_ms(fade_length)?)
        })
    }
    /// Crossfades from `current_sound` into `next_sound` over `fade_length`.
    ///
    /// `current_sound` immediately begins fading out to a stop while `next_sound` simultaneously
    /// fades in from `0.0` to `1.0` and starts playing. If automatic reset is enabled on
    /// `next_sound`, it is reset before starting.
    ///
    /// # Arguments
    ///
    /// * `current_sound` - The [`SoundIndex`] currently playing to fade out.
    /// * `next_sound` - A distinct [`SoundIndex`] to fade in and start.
    /// * `fade_length` - Duration of the overlapping crossfade.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `current_sound == next_sound`, either [`SoundIndex`] is invalid or was
    /// removed earlier, `fade_length` exceeds `u64::MAX` milliseconds, or `miniaudio` fails to
    /// fade, reset, or start either sound.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track_a = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// let track_b = lono
    ///     .sound_create("./examples/data/latenight_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_start(track_a).unwrap();
    /// assert!(lono.sound_crossfade(track_a, track_b, Duration::from_millis(2500)).is_ok());
    /// ```
    pub fn sound_crossfade(
        &mut self,
        current_sound: SoundIndex,
        next_sound: SoundIndex,
        fade_length: Duration,
    ) -> LonoResult<()> {
        if current_sound == next_sound {
            return Err(new_lono_error("Cannot crossfade a sound with itself!"));
        }
        check(unsafe {
            lonoc_crossfade_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(current_sound)?,
                self.get_sound_ptr(next_sound)?,
                dur_to_ms(fade_length)?,
            )
        })
    }
    /// Schedules a stopped sound to begin playing after `time_until_start`.
    ///
    /// If automatic reset is enabled (the default), any stale stop/fade state is reset before
    /// scheduling.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of a stopped sound.
    /// * `time_until_start` - Delay from the current engine time until playback begins.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, the sound is already
    /// playing, `time_until_start` exceeds `u64::MAX` milliseconds, or `miniaudio` fails to reset
    /// or start the sound.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sfx = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(lono.sound_start_in_future(sfx, Duration::from_secs(1)).is_ok());
    /// ```
    pub fn sound_start_in_future(
        &mut self,
        sound: SoundIndex,
        time_until_start: Duration,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_start_in_milliseconds_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                dur_to_ms(time_until_start)?,
            )
        })
    }
    /// Schedules a currently playing sound to stop after `time_until_stop`.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of a currently playing sound.
    /// * `time_until_stop` - Delay from the current engine time until playback stops.
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `sound` is invalid or was removed earlier, the sound is not currently
    /// playing, or `time_until_stop` exceeds `u64::MAX` milliseconds.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use std::time::Duration;
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let track = lono
    ///     .sound_create("./examples/data/cancan_by_xqhare.mp3", true, None)
    ///     .unwrap();
    /// lono.sound_start(track).unwrap();
    /// assert!(lono.sound_stop_in_future(track, Duration::from_secs(3)).is_ok());
    /// ```
    pub fn sound_stop_in_future(
        &mut self,
        sound: SoundIndex,
        time_until_stop: Duration,
    ) -> LonoResult<()> {
        check(unsafe {
            lonoc_stop_in_milliseconds_sound(
                self.raw.as_ptr(),
                self.get_sound_ptr(sound)?,
                dur_to_ms(time_until_stop)?,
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
