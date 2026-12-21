#![cfg_attr(doc, doc = include_str!("../README.md"))]
#![cfg_attr(not(doc), doc = "Lono audio backend library.")]
#![warn(missing_docs)]
#![warn(clippy::pedantic)]
#![warn(clippy::all)]
#![warn(clippy::restriction)]
#![expect(
    clippy::missing_docs_in_private_items,
    clippy::print_stdout,
    clippy::implicit_return,
    clippy::single_call_fn,
    clippy::str_to_string,
    clippy::question_mark_used,
    clippy::indexing_slicing,
    clippy::pattern_type_mismatch,
    clippy::arbitrary_source_item_ordering,
    clippy::doc_paragraphs_missing_punctuation,
    clippy::exhaustive_enums,
    clippy::min_ident_chars,
    clippy::missing_trait_methods,
    clippy::impl_trait_in_params,
    clippy::as_conversions,
    clippy::cast_lossless,
    clippy::shadow_reuse,
    clippy::blanket_clippy_restriction_lints,
    clippy::doc_include_without_cfg,
    clippy::missing_inline_in_public_items,
    clippy::std_instead_of_core,
    clippy::std_instead_of_alloc,
    clippy::mod_module_files,
    reason = "Ignored warnings"
)]

use std::{
    ffi::{CStr, CString},
    path::Path,
    str::FromStr,
};

use athena::slot_map::{SlotMap, SlotMapIndex};
use nemesis::{NemesisError, NemesisResultExt};

use crate::{
    error::{LonoResult, new_lono_error},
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
mod sound;
mod utils;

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

/// The index of a `Group` in `Lono`
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct GroupIndex(SlotMapIndex);

impl GroupIndex {
    pub(crate) fn as_idx(self) -> SlotMapIndex {
        self.0
    }
    pub(crate) fn new(idx: SlotMapIndex) -> GroupIndex {
        GroupIndex(idx)
    }
}

/// The main [`Lono`] struct.
///
/// All the needed functionality is implemented on this struct.
///
/// For construction use [`Lono::new()`] for the system default playback device.
///
/// To use a custom playback device, see [`LonoBuilder`] and [`Lono::new_custom()`].
///
/// # Volume
///
/// Volume is controlled in a 3 tiered system:
///
/// 1. Master Volume
/// 2. Group Volume
/// 3. Sound Volume
///
/// Each tier can be controlled separately.
///
/// Please note that the final output volume of [`Lono`] is not the real final playback volume.
/// User system configurations, other software interacting with the audio stream,
/// and things like the physical volume dial of the speaker can still affect the volume.
#[non_exhaustive]
pub struct Lono {
    sounds: SlotMap<Sound>,
    groups: SlotMap<RawGroup>,
    raw: RawLono,
}

/// Struct to build a new [`Lono`] instance with any playback device of the system.
///
/// Constructed by calling [`Lono::new_custom()`].
///
/// Get all playback devices of the system via [`LonoBuilder::get_devices()`].
/// See [`LonoDevice`] for more information.
///
/// Pass the appropriate `LonoDevice.device_id` to [`LonoBuilder::add_device()`].
///
/// Call [`LonoBuilder::build()`] afterward to get the [`Lono`] instance.
pub struct LonoBuilder {
    raw: RawLono,
}

/// Struct containing all information about a single system audio playback device.
///
/// # Fields:
///
/// - `device_id`: the id needed to pass into [`LonoBuilder::add_device()`]
/// - `is_default`: `true` for the device that is set as the system default audio playback device. `false` otherwise
/// - `name`: a user display ready string containing the name of the device
pub struct LonoDevice {
    /// The device id needed for [`LonoBuilder::add_device()`]
    pub device_id: u32,
    /// `true` for the system default audio playback device
    pub is_default: bool,
    /// The name of the device
    pub name: String,
}

impl LonoBuilder {
    /// Create a new [`LonoBuilder`].
    ///
    /// Use [`Lono::new_custom()`] instead.
    pub fn new() -> LonoResult<LonoBuilder> {
        let mut lonoc_ptr: *mut LonoC = std::ptr::null_mut();
        let result = unsafe { lonoc_create(&mut lonoc_ptr) };
        check(result)?;
        Ok(LonoBuilder {
            raw: RawLono::new(lonoc_ptr),
        })
    }
    /// Get all audio playback devices on the system.
    ///
    /// See [`LonoDevice`] for more information.
    ///
    /// You will not need the returned value after creating [`Lono`].
    pub fn get_devices(&mut self) -> LonoResult<Vec<LonoDevice>> {
        let mut ptr: *mut LonoCDevice = std::ptr::null_mut();
        let mut count: u32 = 0;
        let res = unsafe { lonoc_all_devices(self.raw.as_ptr(), &mut ptr, &mut count) };
        check(res)?;

        let devices: Vec<LonoDevice> = unsafe {
            let slice = std::slice::from_raw_parts(ptr, count as usize);
            slice
                .iter()
                .map(|d| LonoDevice {
                    device_id: d.device_id,
                    is_default: d.is_default != 0,
                    name: CStr::from_ptr(d.name.as_ptr())
                        .to_string_lossy()
                        .into_owned(),
                })
                .collect()
        };
        unsafe { lonoc_devices_drop(ptr) };

        Ok(devices)
    }
    /// Finalise the [`Lono`] instance by defining the audio playback device.
    ///
    /// Use the `device_id` contained in the [`LonoDevice`] obtained from
    /// [`LonoBuilder::get_devices()`].
    ///
    /// If you want to automatically use the system default set `device_id` to `None`, and consider using [`Lono::new()`] instead.
    pub fn build(mut self, device_id: Option<u32>) -> LonoResult<Lono> {
        let id_ptr = device_id
            .as_ref()
            .map_or(std::ptr::null(), |id| id as *const u32);
        let result = unsafe { lonoc_attach_device(self.raw.as_ptr(), id_ptr) };
        check(result)?;
        Ok(Lono {
            sounds: SlotMap::new(),
            groups: SlotMap::new(),
            raw: self.raw,
        })
    }
}

impl Lono {
    /// Create a new [`Lono`] instance attached to the system default audio playback device.
    pub fn new() -> LonoResult<Lono> {
        let mut lonoc_ptr: *mut LonoC = std::ptr::null_mut();
        let result = unsafe { lonoc_sys_default_init(&mut lonoc_ptr) };
        check(result)?;
        Ok(Lono {
            raw: RawLono::new(lonoc_ptr),
            groups: SlotMap::new(),
            sounds: SlotMap::new(),
        })
    }
    /// Create a new [`Lono`] instance builder.
    ///
    /// Use if you want to choose the audio playback device [`Lono`] should use.
    ///
    /// See [`LonoBuilder`] for more information.
    pub fn new_custom() -> LonoResult<LonoBuilder> {
        LonoBuilder::new()
    }
    /// Create a new sound group.
    ///
    /// You can attach sounds to this group (see [`Lono::sound_create()`] and
    /// [`Lono::sound_copy`] for more information).
    ///
    /// Groups are only used to control the volume of the attached sounds.
    ///
    /// [`Lono`] has more information about the volume.
    ///
    /// # Returns
    ///
    /// A simple index to the internally held group.
    /// Keep track of it, you will need it to interact with the group, and to attach sounds to
    /// it.
    pub fn group_create(&mut self) -> LonoResult<GroupIndex> {
        let mut group: *mut LonoCGroup = std::ptr::null_mut();
        let result = unsafe { lonoc_create_group(self.raw.as_ptr(), &mut group) };
        check(result)?;
        Ok(GroupIndex::new(self.groups.insert(RawGroup::new(group))))
    }
    /// Removes a Group.
    ///
    /// Does not care if the Index exists. If it doesn't, nothing happens.
    ///
    /// Will error if the group still has sounds attached.
    ///
    /// Consider using [`Lono::force_group_remove`].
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
    /// Force the removal of a Group.
    ///
    /// All sounds still attached to this group will also be removed.
    ///
    /// Does not care if the Index exists. If it doesn't, nothing happens.
    pub fn force_group_remove(&mut self, group_id: GroupIndex) {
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
    /// Checks if the index still exists.
    /// Helpful for debugging, and if you are removing groups often.
    pub fn group_exists(&self, group: GroupIndex) -> bool {
        self.groups.contains_key(group.as_idx())
    }
    /// Create a new sound.
    ///
    /// You can attach a group to this sound (see [`Lono::group_create()`] for more information).
    ///
    /// Groups are only used to control the volume of the attached sounds.
    /// [`Lono`] has more information about the volume.
    ///
    /// # Returns
    ///
    /// A simple index to the internally held sound.
    /// Keep track of it, you will need it to interact with the sound, and to attach it to a group.
    ///
    /// # Note
    /// `streamed` sounds cannot be copied with [`Lono::sound_copy()`].
    pub fn sound_create<P: AsRef<Path>>(
        &mut self,
        file_path: P,
        streamed: bool,
        sound_group: Option<GroupIndex>,
    ) -> LonoResult<SoundIndex> {
        let file_path = file_path.as_ref();
        if !file_path.exists() {
            return Err(new_lono_error(format!(
                "File path '{}' does not exist!",
                file_path.display()
            )));
        }
        let file_path = CString::from_str(
            &file_path
                .as_os_str()
                .to_str()
                .ok_or(new_lono_error("Path is invalid utf8!"))?,
        )
        .map_err(|err| NemesisError::new("Lono error", err))
        .add_ctx("Cannot convert file path into a valid 'C string'!")?;
        let mut sound: *mut LonoCSound = std::ptr::null_mut();
        let group_ptr = match sound_group {
            None => std::ptr::null_mut(),
            Some(idx) => self
                .groups
                .get_mut(idx.as_idx())
                .ok_or_else(|| {
                    new_lono_error("Invalid 'GroupIndex'. The group was probably removed earlier.")
                })?
                .as_ptr(),
        };
        let result = unsafe {
            lonoc_create_sound(
                self.raw.as_ptr(),
                &mut sound,
                file_path.as_ptr(),
                streamed,
                group_ptr,
            )
        };
        check(result)?;
        Ok(SoundIndex::new(self.sounds.insert(Sound::new(
            RawSound::new(sound),
            sound_group,
            streamed,
        ))))
    }
    /// Copy an existing sound.
    ///
    /// You can attach a group to this sound (see [`Lono::group_create()`] for more information).
    ///
    /// Groups are only used to control the volume of the attached sounds.
    /// [`Lono`] has more information about the volume.
    ///
    /// # Returns
    ///
    /// A simple index to the internally held sound.
    /// Keep track of it, you will need it to interact with the sound, and to attach it to a group.
    ///
    /// # Note
    /// `streamed` sounds cannot be copied with [`Lono::sound_copy()`].
    /// Trying to do so will error.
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
        let mut sound: *mut LonoCSound = std::ptr::null_mut();
        let group_ptr = match sound_group {
            None => std::ptr::null_mut(),
            Some(idx) => self
                .groups
                .get_mut(idx.as_idx())
                .ok_or_else(|| {
                    new_lono_error("Invalid 'GroupIndex'. The group was probably removed earlier.")
                })?
                .as_ptr(),
        };
        let result = unsafe {
            lonoc_copy_sound(
                self.raw.as_ptr(),
                &mut sound,
                base_sound.raw().as_ptr(),
                group_ptr,
                pre_decode,
            )
        };
        check(result)?;
        Ok(SoundIndex::new(self.sounds.insert(Sound::new(
            RawSound::new(sound),
            sound_group,
            false,
        ))))
    }
    /// Removes a sound.
    ///
    /// Does not care if the Index exists. If it doesn't, nothing happens.
    pub fn sound_remove(&mut self, sound: SoundIndex) {
        let _ = self.sounds.remove(sound.as_idx());
    }
    /// Checks if the index still exists.
    /// Helpful for debugging, and if you are removing sounds often.
    pub fn sound_exists(&self, sound: SoundIndex) -> bool {
        self.sounds.contains_key(sound.as_idx())
    }
    /// Set the master volume.
    ///
    /// [`Lono`] has more information about the volume.
    pub fn set_master_volume(&mut self, volume: f32) -> LonoResult<()> {
        let result = unsafe { lonoc_set_master_volume(self.raw.as_ptr(), volume) };
        check(result)
    }
    /// Get the master volume.
    ///
    /// [`Lono`] has more information about the volume.
    pub fn get_master_volume(&self) -> LonoResult<f32> {
        let mut volume: f32 = 0.0f32;
        let result = unsafe { lonoc_get_master_volume(self.raw.as_const_ptr(), &mut volume) };
        check(result)?;
        Ok(volume)
    }
}
