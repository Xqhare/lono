use athena::slot_map::SlotMapIndex;

use crate::{
    Lono,
    error::{LonoResult, new_lono_error},
    ffi::group::{LonoCGroup, lonoc_get_volume_of_group, lonoc_set_volume_of_group},
    utils::check,
};

/// Generational handle identifying a sound group inside [`Lono`].
///
/// Created by [`Lono::group_create()`]. This handle is cheap to `Copy` and prevents accidental
/// aliasing if a group is removed and a new group is later created in the same slot.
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
    /// Sets the volume multiplier of a sound group.
    ///
    /// Scales all sounds routed through `group` without changing their individual volumes. See
    /// [`Lono`] for details on the 3-tier volume system.
    ///
    /// # Arguments
    ///
    /// * `group` - The [`GroupIndex`] of the target group.
    /// * `volume` - Linear volume multiplier (`0.0` for silence, `1.0` for unity gain; values
    ///   above `1.0` amplify).
    ///
    /// # Returns
    ///
    /// `Ok(())` on success.
    ///
    /// # Errors
    ///
    /// Returns an error if `group` is invalid or was removed earlier, or if the C backend rejects
    /// the handle.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let music = lono.group_create().unwrap();
    /// assert!(lono.set_group_volume(music, 0.35).is_ok());
    /// ```
    pub fn set_group_volume(&mut self, group: GroupIndex, volume: f32) -> LonoResult<()> {
        check(unsafe { lonoc_set_volume_of_group(self.get_group_ptr(group)?, volume) })
    }
    /// Gets the current volume multiplier of a sound group.
    ///
    /// # Arguments
    ///
    /// * `group` - The [`GroupIndex`] of the target group.
    ///
    /// # Returns
    ///
    /// A [`LonoResult`] containing the group's current linear volume multiplier.
    ///
    /// # Errors
    ///
    /// Returns an error if `group` is invalid or was removed earlier, or if the C backend rejects
    /// the handle.
    ///
    /// # Example
    ///
    /// ```rust,no_run
    /// use lono::Lono;
    ///
    /// let mut lono = Lono::new().unwrap();
    /// let music = lono.group_create().unwrap();
    /// lono.set_group_volume(music, 0.5).unwrap();
    /// let vol = lono.get_group_volume(music).unwrap();
    /// assert!((vol - 0.5).abs() < f32::EPSILON);
    /// ```
    pub fn get_group_volume(&self, group: GroupIndex) -> LonoResult<f32> {
        let mut volume = 0.0;
        check(unsafe {
            lonoc_get_volume_of_group(self.get_group_const_ptr(group)?, &raw mut volume)
        })?;
        Ok(volume)
    }
    pub(crate) fn get_group_ptr(&mut self, group: GroupIndex) -> LonoResult<*mut LonoCGroup> {
        Ok(self
            .groups
            .get_mut(group.as_idx())
            .ok_or_else(|| {
                new_lono_error("Invalid 'GroupIndex'. The group was probably removed earlier.")
            })?
            .as_ptr())
    }
    pub(crate) fn get_group_const_ptr(&self, group: GroupIndex) -> LonoResult<*const LonoCGroup> {
        Ok(self
            .groups
            .get(group.as_idx())
            .ok_or_else(|| {
                new_lono_error("Invalid 'GroupIndex'. The group was probably removed earlier.")
            })?
            .as_const_ptr())
    }
}
