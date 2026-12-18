#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>

#include "miniaudio.h"

#define LONOC_MAX_DEVICE_NAME_LEN   MA_MAX_DEVICE_NAME_LENGTH + 1

_Static_assert(LONOC_MAX_DEVICE_NAME_LEN == MA_MAX_DEVICE_NAME_LENGTH + 1,
               "LONOC_MAX_DEVICE_NAME_LEN must match miniaudio!");

typedef enum LonoCResult {
    LONOC_OK = 0,
    LONOC_MALLOC_ERR = 1,
    LONOC_INIT_MINIAUDIO_ERR = 2,
    LONOC_CANT_GET_DEVICES = 3,
    LONOC_NO_PLAYBACK_DEVICES = 4,
    LONOC_DEVICE_ID_INVALID = 5,
    LONOC_UNINITIALISED = 6,
    LONOC_DOUBLE_INITIALISATION = 7,
    LONOC_UNINITIALISED_OUT_PARAMETER = 8,
    LONOC_UNINITIALISED_SOUND = 9,
    LONOC_UNINITIALISED_GROUP = 10,
    LONOC_MINIAUDIO_ERR = 11,
    LONOC_SOUND_ALREADY_PLAYING = 12,
    LONOC_SOUND_NOT_PLAYING = 13,
    LONOC_UNINITIALISED_PARAM = 14,
} LonoCResult ;

typedef struct LonoCDevice {
    uint32_t device_id;
    int is_default;
    char name[LONOC_MAX_DEVICE_NAME_LEN];
} LonoCDevice;

typedef struct LonoCDeviceCache {
    ma_device_info* infos;
    uint32_t count;
} LonoCDeviceCache;

typedef struct LonoC {
    LonoCDeviceCache device_cache;
    ma_context* context;
    ma_engine* engine;
} LonoC;

typedef struct LonoCGroup { ma_sound_group inner; } LonoCGroup;

// Uninitialise and free all memory held by a `LonoCGroup`
//
// # Arguments
//
// - `group`: ptr to the group
void lonoc_drop_group(LonoCGroup* group) {
    if (group == NULL) return;
    ma_sound_group_uninit(&group->inner); 
    free(group);
}

// Create a new sound group.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
//
// # Out Parameters
//
// - `group`: the new group
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_create_group(LonoC* lonoc, LonoCGroup** group) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (group == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }

    LonoCGroup* out_group = calloc(1, sizeof(*out_group));
    if (out_group == NULL) {
	return LONOC_MALLOC_ERR;
    }
    if (ma_sound_group_init(lonoc->engine, 0, NULL, &out_group->inner) != MA_SUCCESS) {
	free(out_group);
	return LONOC_INIT_MINIAUDIO_ERR;
    }

    *group = out_group;
    return LONOC_OK;
}

// Set the volume of a sound group.
//
// # Arguments
//
// - `group`: ptr to the group you want to set the volume of
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_set_volume_of_group(LonoCGroup* group, float volume) {
    if (group == NULL) {
	return LONOC_UNINITIALISED_GROUP;
    }
    ma_sound_group_set_volume(&group->inner, volume);
    return LONOC_OK;
}

// Get the volume of a sound group.
//
// # Arguments
//
// - `group`: ptr to the group you want to get the volume of
//
// # Out Parameters
//
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_get_volume_of_group(const LonoCGroup* group, float* volume) {
    if (group == NULL) {
	return LONOC_UNINITIALISED_GROUP;
    }
    if (volume == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    *volume = ma_sound_group_get_volume(&group->inner);
    return LONOC_OK;
}

typedef struct LonoCSound { 
    ma_sound inner;
    bool needs_reset;
    bool auto_reset;
} LonoCSound;

// Uninitialise and free all memory held by a `LonoCSound`
//
// # Arguments
//
// - `sound`: ptr to the sound
void lonoc_drop_sound(LonoCSound* sound) {
    if (sound == NULL) return;
    ma_sound_uninit(&sound->inner);
    free(sound);
}

// Copy an existing sound.
//
// Needed for simultaneous play.
//
// You cannot copy a sound you are streaming!
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `base_sound`: the sound to copy (No streaming!)
// - `sound_group`: the sound group you want the new sound to be part of. May be `Null` for no group
// - `pre_decode_sound`: `true` pushes the decoding into the loading time of the sound, `false` pushes it to the point of play of the sound
//
// # Out Parameters
//
// - `new_sound`: ptr to the new sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_copy_sound(LonoC* lonoc, LonoCSound** new_sound, const LonoCSound* base_sound, LonoCGroup* sound_group, const bool pre_decode_sound) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (new_sound == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    if (base_sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    LonoCResult result = LONOC_OK;
    ma_sound_group* group = NULL;
    if (sound_group != NULL) {
	group = &sound_group->inner;
    }
    ma_uint32 flag = 0;
    if (pre_decode_sound) {
	flag = MA_SOUND_FLAG_DECODE;
    }

    LonoCSound* sound = calloc(1, sizeof(*sound));
    if (sound == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }
    if (ma_sound_init_copy(lonoc->engine, &base_sound->inner, flag, group, &sound->inner) != MA_SUCCESS) {
	result = LONOC_INIT_MINIAUDIO_ERR;
	free(sound);
	goto drop;
    }

    sound->needs_reset = false;
    sound->auto_reset = true;
    *new_sound = sound;

drop:
    return result;
}

// Create a new sound.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `streamed`: for long sounds. Note you cannot copy it with `lonoc_copy_sound` later if set to true!
// - `file_path`: the path to the sound. Supports: WAV, MP3 and FLAC
// - `sound_group`: the sound group you want the new sound to be part of. May be `Null` for no group
//
// # Out Parameters
//
// - `new_sound`: ptr to the new sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_create_sound(LonoC* lonoc, LonoCSound** new_sound, const char* file_path, const bool streamed, LonoCGroup* sound_group) {
    if (new_sound == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (file_path == NULL) {
	return LONOC_UNINITIALISED_PARAM;
    }

    LonoCResult result = LONOC_OK;
    ma_uint32 flag = MA_SOUND_FLAG_DECODE;
    if (streamed) {
	flag = MA_SOUND_FLAG_STREAM;
    }
    ma_sound_group* group = NULL;
    if (sound_group != NULL) {
	group = &sound_group->inner;
    }
    LonoCSound* out_sound = calloc(1, sizeof(*out_sound));
    if (out_sound == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }

    if (ma_sound_init_from_file(lonoc->engine, file_path, flag, group, NULL, &out_sound->inner) != MA_SUCCESS) {
	result = LONOC_INIT_MINIAUDIO_ERR;
	free(out_sound);
	goto drop;
    }

    out_sound->needs_reset = false;
    out_sound->auto_reset = true;

    if (result == LONOC_OK) {
	*new_sound = out_sound;
    }
drop:
    return result;
}

// Check the auto reset setting of a sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Out Parameters
//
// - `is_automatic`: ptr to the boolean you want set. Is `true` if the automatic reset is active for the sound (default), `false` otherwise 
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_is_automatically_resetting_sound(const LonoCSound* sound, bool* is_automatic) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (is_automatic == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    *is_automatic = sound->auto_reset;
    return LONOC_OK;
}

// Activates the auto reset setting of a sound.
//
// This is the default behaviour of any freshly created sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_automatic_reset_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (sound->auto_reset) {
	return LONOC_OK;
    }
    sound->auto_reset = true;
    return LONOC_OK;
}

// Deactivates the auto reset setting of a sound.
//
// Useful of you want to pause a sound and continue to play it from the same frame.
//
// Call `lonoc_reset_sound` to manually reset a sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_manual_reset_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (!sound->auto_reset) {
	return LONOC_OK;
    }
    sound->auto_reset = false;
    return LONOC_OK;
}

// Check if a sound is playing.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `true` if the song is playing, `false` otherwise.
bool lonoc_is_sound_playing(const LonoCSound* sound) {
    if (sound == NULL) {
	return false;
    }
    if (ma_sound_is_playing(&sound->inner)) {
	return true;
    } else {
	return false;
    }
}

// Check if a sound has reached its end.
//
// Useful if the automatic reset of a sound was turned off.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `true` if the song has ended, `false` otherwise.
bool lonoc_is_sound_at_end(const LonoCSound* sound) {
    if (sound == NULL) {
	return false;
    }
    if (ma_sound_at_end(&sound->inner)) {
	return true;
    } else {
	return false;
    }
}

// Check if a sound is looping.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `true` if the song is looping, `false` otherwise.
bool lonoc_is_sound_looping(const LonoCSound* sound) {
    if (sound == NULL) {
	return false;
    }
    if (ma_sound_is_looping(&sound->inner)) {
	return true;
    } else {
	return false;
    }
}

// Set the sound volume.
//
// # Arguments
//
// - `sound`: ptr to the sound
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_set_volume_of_sound(LonoCSound* sound, float volume) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    ma_sound_set_volume(&sound->inner, volume);
    return LONOC_OK;
}

// Get the sound volume.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Out Parameters
//
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_get_volume_of_sound(const LonoCSound* sound, float* volume) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (volume == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    *volume = ma_sound_get_volume(&sound->inner);
    return LONOC_OK;
}

// Go to the start of the sound (Frame 0).
//
// Will seek to start no matter if the sound is playing or not.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_seek_to_start_of_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    LonoCResult result = LONOC_OK;

    if (ma_sound_seek_to_pcm_frame(&sound->inner, 0) != MA_SUCCESS) {
	result = LONOC_MINIAUDIO_ERR;
    }

    return result;
}

// Stop a sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_stop_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    if (!lonoc_is_sound_playing(sound)) {
	return LONOC_OK;
    }

    LonoCResult result = LONOC_OK;

    if (ma_sound_stop(&sound->inner) != MA_SUCCESS) {
	result = LONOC_MINIAUDIO_ERR;
    }

    sound->needs_reset = true;

    return result;
}

// Reset a sound.
//
// Only needed if the automatic reset of a sound was turned off.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_reset_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    LonoCResult result = LONOC_OK;

    if (lonoc_is_sound_playing(sound)) {
	result = lonoc_stop_sound(sound);
	if (result != LONOC_OK) {
	    goto drop;
	}
    }
    ma_sound_reset_stop_time_and_fade(&sound->inner);
    ma_sound_reset_start_time(&sound->inner);

    result = lonoc_seek_to_start_of_sound(sound);
    if (result != LONOC_OK) {
	goto drop;
    }
    sound->needs_reset = false;
drop:
    return result;
}

// Start a sound.
//
// Automatically resets the sound if needed (and automatic resets are turned on for the sound (default))
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_start_sound(LonoCSound* sound) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    if (lonoc_is_sound_playing(sound)) {
	return LONOC_OK;
    }

    LonoCResult result = LONOC_OK;

    if (sound->auto_reset && sound->needs_reset) {
	result = lonoc_reset_sound(sound);
	if (result != LONOC_OK) {
	    goto drop;
	}
    }

    if (ma_sound_start(&sound->inner) != MA_SUCCESS) {
	result = LONOC_MINIAUDIO_ERR;
	goto drop;
    }
    sound->needs_reset = true;

drop:
    return result;
}

// Set if a sound should loop.
//
// # Arguments
//
// - `sound`: ptr to the sound
// - `is_looping`: `true` to loop, `false` otherwise
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_set_loop_sound(LonoCSound* sound, bool is_looping) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (is_looping == lonoc_is_sound_looping(sound)) {
	return LONOC_OK;
    }

    ma_sound_set_looping(&sound->inner, is_looping);

    return LONOC_OK;
}

// Set a sound to loop.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_loop_sound(LonoCSound* sound) {
    return lonoc_set_loop_sound(sound, true);
}

// Set a sound to NOT loop.
//
// This is default behaviour for any new sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_unloop_sound(LonoCSound* sound) {
    return lonoc_set_loop_sound(sound, false);
}

// Get the rest playtime of a sound.
//
// Accurate to ~10ms.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Out Parameters
//
// - `playtime_seconds_left`: a float with the amount of seconds (accurate to about 10ms)
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_rest_playtime_of_sound(const LonoCSound* sound, float* playtime_seconds_left) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (playtime_seconds_left == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    if (!lonoc_is_sound_playing(sound)) {
	return LONOC_SOUND_NOT_PLAYING;
    }
    LonoCResult result = LONOC_OK;
    float cursorInSeconds = 0.0f;
    float lengthInSeconds = 0.0f;

    if (ma_sound_get_cursor_in_seconds(&sound->inner, &cursorInSeconds) != MA_SUCCESS) {
	result = LONOC_MINIAUDIO_ERR;
	goto drop;
    }
    if (ma_sound_get_length_in_seconds(&sound->inner, &lengthInSeconds) != MA_SUCCESS) {
	result = LONOC_MINIAUDIO_ERR;
	goto drop;
    }

    if (result == LONOC_OK) {
	*playtime_seconds_left = lengthInSeconds - cursorInSeconds;
    }
drop:
    return result;
}

// Set a sound to be faded in.
//
// Does not start the sound.
//
// Call `lonoc_reset_sound` to revert.
//
// # Arguments
//
// - `sound`: ptr to the sound
// - `volume_start`: a float between `0.0` (silence) and 1.0 (recommended to set to 0.0).
// - `volume_end`: a float between `0.0` (silence) and 1.0
// - `fade_length_in_milliseconds`: how long the fade should be
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_fade_in_sound(LonoCSound* sound, float volume_start, float volume_end, uint64_t fade_length_in_milliseconds) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (sound->auto_reset && sound->needs_reset && !lonoc_is_sound_playing(sound)) {
	LonoCResult result = lonoc_reset_sound(sound);
	if (result != LONOC_OK) {
	    return result;
	}
    }
    ma_sound_set_fade_in_milliseconds(&sound->inner, volume_start, volume_end, fade_length_in_milliseconds);
    return LONOC_OK;
}

// For sounds already playing.
//
// Sound continues to play normally, then it fades out over its final N ms.
//
// The sound is stopped at its end.
//
// # Arguments
//
// - `sound`: ptr to the sound
// - `fade_length_in_milliseconds`: how long the fade should be
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_fade_out_sound(LonoC* lonoc, LonoCSound* sound, uint64_t fade_length_milliseconds) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    float rest_playtime = 0.0;
    LonoCResult result = lonoc_rest_playtime_of_sound(sound, &rest_playtime);
    if (result != LONOC_OK) {
	goto drop;
    }

    if (rest_playtime < 0.0f) rest_playtime = 0.0f;

    ma_uint64 now = ma_engine_get_time_in_milliseconds(lonoc->engine);
    ma_sound_set_stop_time_with_fade_in_milliseconds(&sound->inner, now + (uint64_t)(rest_playtime * 1000.0f), fade_length_milliseconds);

    sound->needs_reset = true;
drop:
    return result;
}

// For sounds already playing.
//
// Fades out a sound and stops it immediately
//
// # Arguments
//
// - `sound`: ptr to the sound
// - `fade_length_in_milliseconds`: how long the fade should be
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_fade_out_and_stop_sound(LonoCSound* sound, uint64_t fade_length_in_milliseconds) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    if (ma_sound_stop_with_fade_in_milliseconds(&sound->inner, fade_length_in_milliseconds) != MA_SUCCESS) {
	return LONOC_MINIAUDIO_ERR;
    } 
    sound->needs_reset = true;
    return LONOC_OK;
}

// Crossfade two sounds.
//
// Fade will start as soon as the function is called.
//
// Automatically resets the next_sound if needed (and automatic resets are turned on for the sound (default))
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `current_sound`: ptr to the sound currently playing (and to crossfade out of)
// - `next_sound`: ptr to the next sound to play (and crossfade into)
// - `crossfade_length_in_milliseconds`: how long the fade should be
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_crossfade_sound(LonoC* lonoc, LonoCSound* current_sound, LonoCSound* next_sound, uint64_t crossfade_length_in_millisecond) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (current_sound == NULL || next_sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    if (ma_sound_stop_with_fade_in_milliseconds(&current_sound->inner, crossfade_length_in_millisecond) != MA_SUCCESS) {
	return LONOC_MINIAUDIO_ERR;
    }

    if (next_sound->auto_reset && next_sound->needs_reset) {

	LonoCResult result = lonoc_reset_sound(next_sound);
	if (result != LONOC_OK) {
	    return result;
	}
    }

    ma_sound_set_fade_in_milliseconds(&next_sound->inner, 0.0f, 1.0f, crossfade_length_in_millisecond);

    if (ma_sound_start(&next_sound->inner) != MA_SUCCESS) {
	return LONOC_MINIAUDIO_ERR;
    }
    current_sound->needs_reset = true;
    next_sound->needs_reset = true;

    return LONOC_OK;
}

// Start a sound in the future.
//
// Automatically resets the sound if needed (and automatic resets are turned on for the sound (default))
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `sound`: ptr to the sound 
// - `milliseconds_until_start`: when the sound is supposed to start
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_start_in_milliseconds_sound(LonoC* lonoc, LonoCSound* sound, uint64_t milliseconds_until_start) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    if (lonoc_is_sound_playing(sound)) {
	return LONOC_SOUND_ALREADY_PLAYING;
    }

    ma_uint64 now = ma_engine_get_time_in_milliseconds(lonoc->engine);

    if (sound->auto_reset && sound->needs_reset) {

	LonoCResult result = lonoc_reset_sound(sound);
	if (result != LONOC_OK) {
	    return result;
	}
    }

    ma_sound_set_start_time_in_milliseconds(&sound->inner, now + milliseconds_until_start);
    sound->needs_reset = true;
    if ( ma_sound_start(&sound->inner) != MA_SUCCESS) {
	return LONOC_MINIAUDIO_ERR;
    }
    return LONOC_OK;
}

// Stop a sound in the future.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `sound`: ptr to the sound 
// - `milliseconds_until_start`: when the sound is supposed to stop
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_stop_in_milliseconds_sound(LonoC* lonoc, LonoCSound* sound, uint64_t milliseconds_until_stop) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }

    if (!lonoc_is_sound_playing(sound)) {
	return LONOC_SOUND_NOT_PLAYING;
    }

    ma_uint64 now = ma_engine_get_time_in_milliseconds(lonoc->engine);
    ma_sound_set_stop_time_in_milliseconds(&sound->inner, now + milliseconds_until_stop);
    sound->needs_reset = true;
    return LONOC_OK;
}

// Uninitialise and free all memory held by `LonoC`
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
void lonoc_drop(LonoC* lonoc) {
    if (lonoc == NULL) return;
    if (lonoc->engine)       { ma_engine_uninit(lonoc->engine);            free(lonoc->engine);       }
    if (lonoc->context)      { ma_context_uninit(lonoc->context);          free(lonoc->context);      }
    free(lonoc);
}

// Set the master volume.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_set_master_volume(LonoC* lonoc, float volume) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    ma_engine_set_volume(lonoc->engine, volume);
    return LONOC_OK;
}

// Get the master volume.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
//
// # Out Parameters
//
// - `volume`: a float between 0.0 (silence) & 1.0.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_get_master_volume(const LonoC* lonoc, float* out_float) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (out_float == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    *out_float = ma_engine_get_volume(lonoc->engine);
    return LONOC_OK;
}

// Internal init function; Use `lonoc_all_devices` instead.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
//
// # Returns
//
// `LONOC_OK` (0) if successful.
static LonoCResult lonoc_devices_init(LonoC* lonoc) {
    if (lonoc == NULL || lonoc->context == NULL) {
	return LONOC_UNINITIALISED;
    }
    if (lonoc->device_cache.infos != NULL) {
	return LONOC_DOUBLE_INITIALISATION;
    }
    LonoCResult result = LONOC_OK;
    ma_uint32 playbackCount;
    ma_device_info* pPlaybackInfos;

    if (ma_context_get_devices(lonoc->context, &pPlaybackInfos, &playbackCount, NULL, NULL) != MA_SUCCESS) {
	result = LONOC_CANT_GET_DEVICES;
	goto drop;
    }
    if (playbackCount == 0) {
	result = LONOC_NO_PLAYBACK_DEVICES;
	goto drop;
    }

    if (result == LONOC_OK) {
	lonoc->device_cache.count = playbackCount;
	lonoc->device_cache.infos = pPlaybackInfos;
    }

drop:
    return result;
}

// Free the out parameter from `lonoc_all_devices`
//
// # Arguments
//
// - `devices`: ptr to the allocated array obtained from `lonoc_all_devices`.
void lonoc_devices_drop(LonoCDevice* devices) { free(devices); }

// Get all devices on the system.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
//
// # Out Parameters
//
// - `out_devices`: ptr to an array of all devices of the system.
// - `out_devices_amount`: the length of the array of all devices.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_all_devices(LonoC* lonoc, LonoCDevice** out_devices, uint32_t* out_devices_amount) {
    if (lonoc == NULL || lonoc->context == NULL ) {
	return LONOC_UNINITIALISED;
    }
    if (out_devices == NULL || out_devices_amount == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    LonoCResult result = LONOC_OK;
    LonoCDevice *devices = NULL;

    if (ma_context_get_devices(lonoc->context, &lonoc->device_cache.infos, &lonoc->device_cache.count, NULL, NULL) != MA_SUCCESS) {
	result = LONOC_CANT_GET_DEVICES;
	goto drop;
    }
    if (lonoc->device_cache.count == 0) {
	result = LONOC_NO_PLAYBACK_DEVICES;
	goto drop;
    }

    devices = calloc(lonoc->device_cache.count, sizeof(*devices));
    if (devices == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }

    for (ma_uint32 i = 0; i < lonoc->device_cache.count; i += 1) {
	snprintf(devices[i].name, sizeof(devices[i].name), "%s", lonoc->device_cache.infos[i].name);
	devices[i].device_id = i;
	devices[i].is_default = lonoc->device_cache.infos[i].isDefault;
    }

    if (result == LONOC_OK) {
	*out_devices = devices;
	*out_devices_amount = lonoc->device_cache.count;
    }

drop:
    if (result != LONOC_OK) {
	free(devices);
    }
    return result;
}

// Second initialisation stage.
//
// # Notes
//
// Only call after `lonoc_create`.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance.
// - `device_id`: obtained from the elements of the array from `lonoc_all_devices`. Pass `NULL` for system default.
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_attach_device(LonoC* lonoc, const uint32_t* device_id) {
    if (lonoc == NULL || lonoc->context == NULL || lonoc->device_cache.infos == NULL ) {
	return LONOC_UNINITIALISED;
    }
    if (lonoc->engine != NULL) {
	return LONOC_DOUBLE_INITIALISATION;
    }
    LonoCResult result = LONOC_OK;
    bool engine_init = false;
    ma_engine_config engineConfig;
    ma_engine* pEngine = malloc(sizeof(*pEngine));
    if (pEngine == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }

    engineConfig = ma_engine_config_init();
    engineConfig.pContext = lonoc->context;

    if (device_id != NULL) {
	if (*device_id >= lonoc->device_cache.count) {
	    result = LONOC_DEVICE_ID_INVALID;
	    goto drop;
	}
	engineConfig.pPlaybackDeviceID = &lonoc->device_cache.infos[*device_id].id;
    }

    if (ma_engine_init(&engineConfig, pEngine) != MA_SUCCESS) {
	result = LONOC_INIT_MINIAUDIO_ERR;
	goto drop;
    }
    engine_init = true;

    if (result == LONOC_OK) {
	lonoc->engine = pEngine;
    }

drop: 
    if (result != LONOC_OK) {
	if (engine_init) {
	    ma_engine_uninit(pEngine);
	}
	free(pEngine);
    }
    return result;
}

// First initialisation stage.
//
// # Notes
//
// Call `lonoc_attach_device` with the device_id (obtained from `lonoc_all_devices`) of the desired device after this to finish initialisation.
//
// # Out Parameters
//
// - `lonoc`: ptr to the lonoc instance
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_create(LonoC** lonoc) {
    if (lonoc == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    LonoCResult result = LONOC_OK;
    LonoC* inner_lonoc = calloc(1, sizeof(*inner_lonoc));
    ma_context* ctx = malloc(sizeof(*ctx));
    bool ctx_ma_init = false;

    if (inner_lonoc == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }
    if (ctx == NULL) {
	result = LONOC_MALLOC_ERR;
	goto drop;
    }
    if (ma_context_init(NULL, 0, NULL, ctx) != MA_SUCCESS) {
	result = LONOC_INIT_MINIAUDIO_ERR;
	goto drop;
    }
    ctx_ma_init = true;
    if (result == LONOC_OK) {
	inner_lonoc->context = ctx;
    }

    result = lonoc_devices_init(inner_lonoc);
    if (result != LONOC_OK) {
	goto drop;
    }

    if (result == LONOC_OK) {
	*lonoc = inner_lonoc; 
    }
drop:
    if (result != LONOC_OK) {
	if (ctx_ma_init) {
	    ma_context_uninit(ctx);
	}
	free(ctx);
	free(inner_lonoc);
    }
    return result;
}

// Simple, ready to use setup using the system default playback device
//
// # Out Parameters
//
// - `lonoc`: ptr to the lonoc instance
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_sys_default_init(LonoC** lonoc) {
    if (lonoc == NULL) {
	return LONOC_UNINITIALISED_OUT_PARAMETER;
    }
    LonoCResult result = LONOC_OK;
    LonoC* inner_lonoc = NULL;
    LonoCResult res = lonoc_create(&inner_lonoc);
    if (res != LONOC_OK) {
	result = res;
	goto drop;
    }
    res = lonoc_attach_device(inner_lonoc, NULL);
    if (res != LONOC_OK) {
	result = res;
	goto drop;
    }

    if (result == LONOC_OK) {
	*lonoc = inner_lonoc;
    }
drop:
    if (result != LONOC_OK) {
	lonoc_drop(inner_lonoc);
    }
    return result;
}

int main(void) {
    LonoC* lonoc = NULL;
    LonoCGroup* music_group = NULL;
    LonoCSound* long_piece = NULL;
    LonoCSound* other_long_piece = NULL;
    LonoCGroup* sfx_group = NULL;
    LonoCSound* short_piece = NULL;
    LonoCSound* short_piece_copy = NULL;

    LonoCResult result = lonoc_sys_default_init(&lonoc);
    if ( result != LONOC_OK) {
	fprintf(stderr, "Something went terribly wrong! Code: %i\n", result);
	goto drop;
    }

    result = lonoc_create_group(lonoc, &music_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &long_piece, "../examples/data/cancan_by_xqhare.mp3", true, music_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &other_long_piece, "../examples/data/latenight_by_xqhare.mp3", true, music_group);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_create_group(lonoc, &sfx_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &short_piece, "../examples/data/QuayMotionClip.mp3", false, sfx_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_copy_sound(lonoc, &short_piece_copy, short_piece, sfx_group, true);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_set_master_volume(lonoc, 0.5);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(music_group, 0.33);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(sfx_group, 1.0);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_fade_in_sound(long_piece, 0.0, 1.0, 2000);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Started playing long piece!\n");
    result = lonoc_start_sound(long_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep(2);
    result = lonoc_set_master_volume(lonoc, 1.0);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(music_group, 0.5);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Started playing short piece overlapping!\n");
    result = lonoc_start_sound(short_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep(1);
    result = lonoc_start_sound(short_piece_copy);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep(4);

    printf("Crossfade!\n");
    result = lonoc_crossfade_sound(lonoc, long_piece, other_long_piece, 2500);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep(4);

    result = lonoc_stop_sound(other_long_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Silence at last!\n");
    sleep(1);
drop:
    lonoc_drop_sound(short_piece_copy);
    lonoc_drop_sound(short_piece);
    lonoc_drop_group(sfx_group);
    lonoc_drop_sound(other_long_piece);
    lonoc_drop_sound(long_piece);
    lonoc_drop_group(music_group);
    lonoc_drop(lonoc);
    if ( result != LONOC_OK) {
	fprintf(stderr, "Something went terribly wrong! Code: %i\n", result);
    }
    return result;
}
