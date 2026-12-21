use crate::{GroupIndex, ffi::sound::RawSound};

pub struct Sound {
    raw: RawSound,
    group_idx: Option<GroupIndex>,
    streamed: bool,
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
