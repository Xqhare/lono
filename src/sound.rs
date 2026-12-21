use athena::slot_map::SlotMapIndex;

use crate::{GroupIndex, ffi::sound::RawSound};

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
