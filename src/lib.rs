#![cfg_attr(doc, doc = include_str!("../README.md"))]
#![cfg_attr(not(doc), doc = "Lono audio backend library.")]
#![warn(missing_docs)]
#![warn(clippy::pedantic)]
#![warn(clippy::all)]
#![warn(clippy::restriction)]
#![expect(
    clippy::missing_docs_in_private_items,
    clippy::implicit_return,
    clippy::single_call_fn,
    clippy::question_mark_used,
    clippy::arbitrary_source_item_ordering,
    clippy::doc_paragraphs_missing_punctuation,
    clippy::min_ident_chars,
    clippy::as_conversions,
    clippy::shadow_reuse,
    clippy::blanket_clippy_restriction_lints,
    clippy::missing_inline_in_public_items,
    clippy::std_instead_of_core,
    clippy::std_instead_of_alloc,
    clippy::mod_module_files,
    clippy::multiple_inherent_impl,
    clippy::let_underscore_untyped,
    clippy::absolute_paths,
    clippy::module_name_repetitions,
    clippy::separated_literal_suffix,
    clippy::definition_in_module_root,
    reason = "Ignored warnings"
)]
#![expect(
    clippy::undocumented_unsafe_blocks,
    reason = "The entire library is one giant unsafe block really. The underlying C code and ffi are sound."
)]

use std::{
    ffi::{CStr, CString},
    path::Path,
    str::FromStr as _,
};

use athena::slot_map::{SlotMap, SlotMapIndex};
use nemesis::{NemesisError, NemesisResultExt as _};

use crate::{
    error::new_lono_error,
    ffi::{
        LonoC, LonoCDevice, RawLono,
        group::{LonoCGroup, RawGroup, lonoc_create_group},
        lonoc_all_devices, lonoc_attach_device, lonoc_create, lonoc_devices_drop,
        lonoc_get_master_volume, lonoc_set_master_volume, lonoc_sys_default_init,
        sound::{LonoCSound, RawSound, lonoc_copy_sound, lonoc_create_sound},
    },
    sound::Sound,
    utils::check,
};
mod error;
mod ffi;
mod group;
mod sound;
mod utils;

#[expect(
    clippy::useless_attribute,
    reason = "below is apperantly useless; Unless its missing, then clippy is unhappy!"
)]
#[expect(clippy::pub_use, reason = "public API")]
pub use crate::{error::LonoResult, group::GroupIndex, sound::SoundIndex};

/// The main audio engine struct.
///
/// All playback, group, sound, and volume functionality is exposed as methods on [`Lono`].
///
/// Use [`Lono::new()`] to attach directly to the system default playback device, or
/// [`Lono::new_custom()`] (returns [`LonoBuilder`]) to inspect and select a specific playback device.
///
/// # Volume
///
/// Volume is controlled in a 3-tiered multiplicative system:
///
/// 1. Master volume ([`Lono::set_master_volume()`])
/// 2. Group volume ([`Lono::set_group_volume()`])
/// 3. Sound volume ([`Lono::set_sound_volume()`])
///
/// Each tier can be adjusted independently.
///
/// Note that the final audible output is still affected by user OS mixer settings, other audio software, and hardware volume controls.
///
/// # Thread Safety
///
/// [`Lono`] is `!Send` and `!Sync` and must remain on the thread that created it.
///
/// # Example
///
/// ```rust,no_run
/// use lono::Lono;
///
/// let mut lono = Lono::new().unwrap();
/// let sound = lono
///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
///     .unwrap();
/// assert!(lono.sound_start(sound).is_ok());
/// ```
#[non_exhaustive]
pub struct Lono {
    sounds: SlotMap<Sound>,
    groups: SlotMap<RawGroup>,
    raw: RawLono,
}

/// Builder for constructing a [`Lono`] instance attached to a chosen playback device.
///
/// Constructed via [`Lono::new_custom()`] (or [`LonoBuilder::new()`]).
///
/// Call [`LonoBuilder::get_devices()`] to enumerate available [`LonoDevice`] entries,
/// then pass the selected `device_id` (or `None` for the system default) to [`LonoBuilder::build()`].
///
/// # Example
///
/// ```rust,no_run
/// use lono::Lono;
///
/// let mut builder = Lono::new_custom().unwrap();
/// let devices = builder.get_devices().unwrap();
/// assert!(!devices.is_empty());
/// let lono = builder.build(Some(devices[0].device_id));
/// assert!(lono.is_ok());
/// ```
#[non_exhaustive]
pub struct LonoBuilder {
    raw: RawLono,
}

/// Information describing a single system audio playback device.
///
/// Returned in a `Vec` by [`LonoBuilder::get_devices()`].
#[non_exhaustive]
#[derive(Debug, Clone)]
pub struct LonoDevice {
    /// Device identifier to pass to [`LonoBuilder::build()`].
    ///
    /// This id is not guaranteed to stay the same for the same device over subsequent runs
    /// (the `name` of the device will however!).
    /// E.g.: The system default device may have been `id=0`; but after a system restart it changed to `id=1`.
    pub device_id: u32,
    /// `true` if this device is currently configured as the system default playback device.
    pub is_default: bool,
    /// Display-ready name of the playback device.
    ///
    /// In most cases this name will *not* change between runs, and can be used to store, and later load by matching, a specific device.
    /// Also note that disconnected device are not reported at all.
    pub name: String,
}

impl LonoBuilder {
    /// Creates a new [`LonoBuilder`] backed by a fresh `miniaudio` context.
    ///
    /// Consider calling [`Lono::new_custom()`] as the primary entry point.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the initialised [`LonoBuilder`].
    ///
    /// # Errors
    ///
    /// Returns an error if the C backend fails to allocate memory, initialise the `miniaudio`
    /// context, enumerate playback devices, or if the system reports no playback devices.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::LonoBuilder;
    ///
    /// let builder = LonoBuilder::new();
    /// assert!(builder.is_ok());
    /// ```
    pub fn new() -> LonoResult<LonoBuilder> {
        let mut lonoc_ptr: *mut LonoC = std::ptr::null_mut();
        check(unsafe { lonoc_create(&raw mut lonoc_ptr) })?;
        Ok(LonoBuilder {
            raw: RawLono::new(lonoc_ptr),
        })
    }
    /// Lists all available audio playback devices on the system.
    ///
    /// The returned [`LonoDevice`] entries are owned copies and are no longer needed once
    /// [`LonoBuilder::build()`] has been called.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing a `Vec` of [`LonoDevice`] descriptors.
    ///
    /// # Errors
    ///
    /// Returns an error if the C backend cannot query system devices, no playback devices are
    /// available, or allocating the temporary C device list fails.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut builder = Lono::new_custom().unwrap();
    /// let devices = builder.get_devices().unwrap();
    /// assert!(!devices.is_empty());
    /// ```
    #[expect(
        clippy::multiple_unsafe_ops_per_block,
        reason = "creating the devices vec needs two steps."
    )]
    pub fn get_devices(&mut self) -> LonoResult<Vec<LonoDevice>> {
        let mut ptr: *mut LonoCDevice = std::ptr::null_mut();
        let mut count: u32 = 0;
        check(unsafe { lonoc_all_devices(self.raw.as_ptr(), &raw mut ptr, &raw mut count) })?;

        let devices: Vec<LonoDevice> = unsafe {
            let slice = std::slice::from_raw_parts(ptr, count as usize);
            slice
                .iter()
                .map(|d| LonoDevice {
                    device_id: d.device_id,
                    is_default: d.is_default != 0_i32,
                    name: CStr::from_ptr(d.name.as_ptr())
                        .to_string_lossy()
                        .into_owned(),
                })
                .collect()
        };
        unsafe {
            lonoc_devices_drop(ptr);
        };

        Ok(devices)
    }
    /// Finalises the [`Lono`] instance by attaching an audio playback device.
    ///
    /// Consumes the builder so a device can only be attached once. If you always want the system
    /// default device, consider calling [`Lono::new()`] directly instead.
    ///
    /// # Arguments
    ///
    /// * `device_id` - `Some(id)` using a [`LonoDevice::device_id`] from
    ///   [`LonoBuilder::get_devices()`], or `None` to attach the system default playback device.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the ready-to-use [`Lono`] instance.
    ///
    /// # Errors
    ///
    /// Returns an error if `device_id` is out of range for the enumerated devices, memory
    /// allocation fails, or `miniaudio` fails to initialise the audio engine on the chosen device.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut builder = Lono::new_custom().unwrap();
    /// let devices = builder.get_devices().unwrap();
    /// let default_id = devices.iter().find(|d| d.is_default).map(|d| d.device_id);
    /// let lono = builder.build(default_id);
    /// assert!(lono.is_ok());
    /// ```
    pub fn build(mut self, device_id: Option<u32>) -> LonoResult<Lono> {
        let id_ptr = device_id
            .as_ref()
            .map_or(std::ptr::null(), std::ptr::from_ref::<u32>);
        check(unsafe { lonoc_attach_device(self.raw.as_ptr(), id_ptr) })?;
        Ok(Lono {
            sounds: SlotMap::new(),
            groups: SlotMap::new(),
            raw: self.raw,
        })
    }
}

impl Lono {
    /// Creates a new [`Lono`] instance attached to the system default audio playback device.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the ready-to-use [`Lono`] instance.
    ///
    /// # Errors
    ///
    /// Returns an error if memory allocation fails, no playback devices exist on the system, or
    /// `miniaudio` fails to initialise the context or audio engine.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let lono = Lono::new();
    /// assert!(lono.is_ok());
    /// ```
    pub fn new() -> LonoResult<Lono> {
        let mut lonoc_ptr: *mut LonoC = std::ptr::null_mut();
        check(unsafe { lonoc_sys_default_init(&raw mut lonoc_ptr) })?;
        Ok(Lono {
            raw: RawLono::new(lonoc_ptr),
            groups: SlotMap::new(),
            sounds: SlotMap::new(),
        })
    }
    /// Creates a [`LonoBuilder`] for choosing a specific audio playback device.
    ///
    /// See [`LonoBuilder`] for the full device-selection workflow.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing a [`LonoBuilder`].
    ///
    /// # Errors
    ///
    /// Returns an error if the C backend fails to allocate memory, initialise the `miniaudio`
    /// context, or enumerate playback devices.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let builder = Lono::new_custom();
    /// assert!(builder.is_ok());
    /// ```
    pub fn new_custom() -> LonoResult<LonoBuilder> {
        LonoBuilder::new()
    }
    /// Creates a new sound group for controlling the volume of attached sounds together.
    ///
    /// Attach sounds to the returned [`GroupIndex`] via [`Lono::sound_create()`] or
    /// [`Lono::sound_copy()`], and adjust the group's volume via [`Lono::set_group_volume()`].
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing a generational [`GroupIndex`] handle for the new group.
    ///
    /// # Errors
    ///
    /// Returns an error if memory allocation fails or `miniaudio` fails to initialise the sound
    /// group.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let group = lono.group_create().unwrap();
    /// assert!(lono.group_exists(group));
    /// ```
    pub fn group_create(&mut self) -> LonoResult<GroupIndex> {
        let mut group: *mut LonoCGroup = std::ptr::null_mut();
        check(unsafe { lonoc_create_group(self.raw.as_ptr(), &raw mut group) })?;
        Ok(GroupIndex::new(self.groups.insert(RawGroup::new(group))))
    }
    /// Removes a sound group if no sounds are still attached to it.
    ///
    /// If `group_id` does not exist (e.g., it was already removed), this succeeds as a no-op.
    /// To remove a group along with all of its attached sounds, use [`Lono::group_force_remove()`].
    ///
    /// # Arguments
    ///
    /// * `group_id` - The [`GroupIndex`] of the group to remove.
    ///
    /// # Returns
    ///
    /// `Ok(())` if the group was removed or did not exist.
    ///
    /// # Errors
    ///
    /// Returns an error if one or more sounds are still associated with `group_id`.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let group = lono.group_create().unwrap();
    /// assert!(lono.group_remove(group).is_ok());
    /// assert!(!lono.group_exists(group));
    /// ```
    pub fn group_remove(&mut self, group_id: GroupIndex) -> LonoResult<()> {
        if self.sounds.iter().any(|sound| {
            if let Some(g_idx) = sound.1.associated_group()
                && g_idx == group_id
            {
                true
            } else {
                false
            }
        }) {
            Err(new_lono_error(
                "Cannot remove group, sounds associated with it still exist.",
            ))
        } else {
            let _ = self.groups.remove(group_id.as_idx());
            Ok(())
        }
    }
    /// Removes a sound group and all sounds currently attached to it.
    ///
    /// Sounds attached to `group_id` are dropped before the group itself is torn down. If
    /// `group_id` does not exist, this is a no-op.
    ///
    /// # Arguments
    ///
    /// * `group_id` - The [`GroupIndex`] of the group to force-remove.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let group = lono.group_create().unwrap();
    /// let sound = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, Some(group))
    ///     .unwrap();
    /// lono.group_force_remove(group);
    /// assert!(!lono.group_exists(group));
    /// assert!(!lono.sound_exists(sound));
    /// ```
    pub fn group_force_remove(&mut self, group_id: GroupIndex) {
        if !self.groups.contains_key(group_id.as_idx()) {
            return;
        }
        for s_idx in self
            .sounds
            .iter()
            .filter_map(|sound| {
                if let Some(g_idx) = sound.1.associated_group()
                    && g_idx == group_id
                {
                    Some(sound.0)
                } else {
                    None
                }
            })
            .collect::<Vec<SlotMapIndex>>()
        {
            let _ = self.sounds.remove(s_idx);
        }
        let _ = self.groups.remove(group_id.as_idx());
    }
    /// Checks whether a [`GroupIndex`] still refers to an active group.
    ///
    /// # Arguments
    ///
    /// * `group` - The [`GroupIndex`] to check.
    ///
    /// # Returns
    ///
    /// `true` if the group exists, `false` if it has been removed.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let group = lono.group_create().unwrap();
    /// assert!(lono.group_exists(group));
    /// ```
    #[must_use]
    pub fn group_exists(&self, group: GroupIndex) -> bool {
        self.groups.contains_key(group.as_idx())
    }
    /// Loads a sound from an audio file (`.wav`, `.mp3`, or `.flac`).
    ///
    /// Set `streamed` to `false` to pre-decode short sound effects into memory (allowing cheap
    /// overlapping copies via [`Lono::sound_copy()`]), or `true` to stream long tracks from disk.
    /// Streamed sounds cannot be copied with [`Lono::sound_copy()`], create a new sound to
    /// play streamed sounds concurrently.
    ///
    /// # Arguments
    ///
    /// * `file_path` - Path to an existing `.wav`, `.mp3`, or `.flac` audio file.
    /// * `streamed` - `true` to stream from disk; `false` to decode into memory at load time.
    /// * `sound_group` - Optional [`GroupIndex`] to route this sound through, or `None` for direct
    ///   output to the master bus.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing a generational [`SoundIndex`] handle for the new sound.
    ///
    /// # Errors
    ///
    /// Returns an error if `file_path` does not exist, is not valid `UTF-8`, contains an interior
    /// `NUL` byte, `sound_group` refers to a removed/invalid group, memory allocation fails, or
    /// `miniaudio` fails to load or decode the file.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let group = lono.group_create().unwrap();
    /// let sound = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, Some(group))
    ///     .unwrap();
    /// assert!(lono.sound_exists(sound));
    /// ```
    pub fn sound_create<P>(
        &mut self,
        file_path: P,
        streamed: bool,
        sound_group: Option<GroupIndex>,
    ) -> LonoResult<SoundIndex>
    where
        P: AsRef<Path>,
    {
        let file_path = file_path.as_ref();
        if !file_path.exists() {
            return Err(new_lono_error(format!(
                "File path '{}' does not exist!",
                file_path.display()
            )));
        }
        let file_path = CString::from_str(
            file_path
                .as_os_str()
                .to_str()
                .ok_or_else(|| new_lono_error("Path is invalid utf8!"))?,
        )
        .map_err(|err| NemesisError::new("Lono error", err))
        .add_ctx("Cannot convert file path into a valid 'C string'!")?;
        let mut sound: *mut LonoCSound = std::ptr::null_mut();
        let group_ptr = match sound_group {
            None => std::ptr::null_mut(),
            Some(idx) => self.get_group_ptr(idx)?,
        };
        check(unsafe {
            lonoc_create_sound(
                self.raw.as_ptr(),
                &raw mut sound,
                file_path.as_ptr(),
                streamed,
                group_ptr,
            )
        })?;
        Ok(SoundIndex::new(self.sounds.insert(Sound::new(
            RawSound::new(sound),
            sound_group,
            streamed,
        ))))
    }
    /// Creates an independent playable copy of an existing non-streamed sound.
    ///
    /// Copies share the underlying decoded audio buffer in `miniaudio`, allowing the same sound
    /// effect to play multiple times simultaneously with minimal memory overhead.
    ///
    /// # Arguments
    ///
    /// * `base_sound` - The [`SoundIndex`] of the non-streamed sound to copy.
    /// * `sound_group` - Optional [`GroupIndex`] to route the copy through, or `None` for direct
    ///   output to the master bus.
    /// * `pre_decode` - `true` to decode at load/copy time (`MA_SOUND_FLAG_DECODE`); `false` to
    ///   decode on demand during playback.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing a generational [`SoundIndex`] handle for the copied sound.
    ///
    /// # Errors
    ///
    /// Returns an error if `base_sound` is invalid or was created with `streamed = true`,
    /// `sound_group` is invalid, memory allocation fails, or `miniaudio` fails to copy the sound.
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
    /// let copy = lono.sound_copy(sfx, None, true).unwrap();
    /// assert!(lono.sound_exists(copy));
    /// assert_ne!(sfx, copy);
    /// ```
    pub fn sound_copy(
        &mut self,
        base_sound: SoundIndex,
        sound_group: Option<GroupIndex>,
        pre_decode: bool,
    ) -> LonoResult<SoundIndex> {
        let base_sound = if let Some(sound) = self.sounds.get_mut(base_sound.as_idx()) {
            sound
        } else {
            return Err(new_lono_error(
                "Invalid 'SoundIndex'. The sound pointed to was probably removed earlier.",
            ));
        };
        if base_sound.is_streamed() {
            return Err(new_lono_error("Cannot copy a streamed sound!"));
        }
        let base_sound = base_sound.raw().as_ptr();
        let mut sound: *mut LonoCSound = std::ptr::null_mut();
        let group_ptr = match sound_group {
            None => std::ptr::null_mut(),
            Some(idx) => self.get_group_ptr(idx)?,
        };
        check(unsafe {
            lonoc_copy_sound(
                self.raw.as_ptr(),
                &raw mut sound,
                base_sound,
                group_ptr,
                pre_decode,
            )
        })?;
        Ok(SoundIndex::new(self.sounds.insert(Sound::new(
            RawSound::new(sound),
            sound_group,
            false,
        ))))
    }
    /// Removes and drops a sound.
    ///
    /// If `sound` does not exist (e.g., it was already removed), this is a no-op.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] of the sound to remove.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sound = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// lono.sound_remove(sound);
    /// assert!(!lono.sound_exists(sound));
    /// ```
    pub fn sound_remove(&mut self, sound: SoundIndex) {
        let _ = self.sounds.remove(sound.as_idx());
    }
    /// Checks whether a [`SoundIndex`] still refers to an active sound.
    ///
    /// # Arguments
    ///
    /// * `sound` - The [`SoundIndex`] to check.
    ///
    /// # Returns
    ///
    /// `true` if the sound exists, `false` if it has been removed.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let sound = lono
    ///     .sound_create("./examples/data/QuayMotionClip.mp3", false, None)
    ///     .unwrap();
    /// assert!(lono.sound_exists(sound));
    /// ```
    #[must_use]
    pub fn sound_exists(&self, sound: SoundIndex) -> bool {
        self.sounds.contains_key(sound.as_idx())
    }
    /// Sets the master output volume for the entire [`Lono`] engine.
    ///
    /// Scales all groups and sounds uniformly. See [`Lono`] for details on the 3-tier volume
    /// system.
    ///
    /// # Arguments
    ///
    /// * `volume` - Linear volume multiplier (`0.0` for silence, `1.0` for unity gain; values
    ///   above `1.0` amplify).
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if the underlying `LonoC` engine is uninitialised.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// assert!(lono.set_master_volume(0.5).is_ok());
    /// ```
    pub fn set_master_volume(&mut self, volume: f32) -> LonoResult<()> {
        check(unsafe { lonoc_set_master_volume(self.raw.as_ptr(), volume) })
    }
    /// Gets the current master output volume of the [`Lono`] engine.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the current linear volume multiplier (typically `0.0..=1.0`).
    ///
    /// # Errors
    ///
    /// Returns an error if the underlying `LonoC` engine is uninitialised.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// lono.set_master_volume(0.75).unwrap();
    /// let vol = lono.get_master_volume().unwrap();
    /// assert!((vol - 0.75).abs() < f32::EPSILON);
    /// ```
    pub fn get_master_volume(&self) -> LonoResult<f32> {
        let mut volume = 0.0;
        check(unsafe { lonoc_get_master_volume(self.raw.as_const_ptr(), &raw mut volume) })?;
        Ok(volume)
    }
}
