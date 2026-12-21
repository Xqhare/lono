use athena::slot_map::SlotMapIndex;

use crate::{
    Lono,
    error::{LonoResult, new_lono_error},
    ffi::group::{LonoCGroup, lonoc_get_volume_of_group, lonoc_set_volume_of_group},
    utils::check,
};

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

impl Lono {
    /// Set the current group volume.
    ///
    /// The volume may be between `0.0` (silence) and `1.0`.
    /// [`Lono`] has more information about the volume.
    pub fn set_group_volume(&mut self, group: GroupIndex, volume: f32) -> LonoResult<()> {
        let result = unsafe { lonoc_set_volume_of_group(self.get_group_ptr(group)?, volume) };
        check(result)
    }
    /// Get the current group volume.
    ///
    /// The returned value will be between `0.0` (silence) and `1.0`.
    /// [`Lono`] has more information about the volume.
    pub fn get_group_volume(&self, group: GroupIndex) -> LonoResult<f32> {
        let mut volume: f32 = 0.0f32;
        let result =
            unsafe { lonoc_get_volume_of_group(self.get_group_const_ptr(group)?, &mut volume) };
        check(result)?;
        Ok(volume)
    }
    pub(crate) fn get_group_ptr(&mut self, group: GroupIndex) -> LonoResult<*mut LonoCGroup> {
        Ok(self
            .groups
            .get_mut(group.as_idx())
            .ok_or(new_lono_error(
                "Invalid 'GroupIndex'. The group was probably removed earlier.",
            ))?
            .as_ptr())
    }
    pub(crate) fn get_group_const_ptr(&self, group: GroupIndex) -> LonoResult<*const LonoCGroup> {
        Ok(self
            .groups
            .get(group.as_idx())
            .ok_or(new_lono_error(
                "Invalid 'GroupIndex'. The group was probably removed earlier.",
            ))?
            .as_const_ptr())
    }
}
