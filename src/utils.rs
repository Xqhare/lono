use std::{ffi::c_int, time::Duration};

use nemesis::NemesisError;

use crate::error::LonoResult;

pub fn check(result: c_int) -> LonoResult<()> {
    let name = "LonoC Error";
    match result {
        0 => Ok(()),
        1 => Err(NemesisError::new(name, "Malloc error")),
        2 => Err(NemesisError::new(name, "Initialising miniaudio error")),
        3 => Err(NemesisError::new(name, "Can't get devices")),
        4 => Err(NemesisError::new(name, "No playback devices")),
        5 => Err(NemesisError::new(name, "DeviceID invalid")),
        6 => Err(NemesisError::new(name, "LonoC uninitialised")),
        7 => Err(NemesisError::new(name, "Double initialisation")),
        8 => Err(NemesisError::new(name, "Uninitialised out parameter")),
        9 => Err(NemesisError::new(name, "Uninitialised sound")),
        10 => Err(NemesisError::new(name, "Uninitialised group")),
        11 => Err(NemesisError::new(name, "Miniaudio internal error")),
        12 => Err(NemesisError::new(name, "Sound already playing")),
        13 => Err(NemesisError::new(name, "Sound not playing")),
        14 => Err(NemesisError::new(name, "Uninitialised parameter")),
        _ => Err(NemesisError::new(name, "Unknown error code")),
    }
}

pub fn dur_to_ms(dur: Duration) -> LonoResult<u64> {
    u64::try_from(dur.as_millis()).map_err(|err| NemesisError::new("Lono error", err))
}
