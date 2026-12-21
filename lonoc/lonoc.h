
#ifndef LONOC_H
#define LONOC_H

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

#define LONOC_MAX_DEVICE_NAME_LEN   256

typedef struct LonoC      LonoC;
typedef struct LonoCGroup LonoCGroup;
typedef struct LonoCSound LonoCSound;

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
} LonoCResult;

typedef struct LonoCDevice {
    uint32_t device_id;
    int32_t  is_default;
    char     name[LONOC_MAX_DEVICE_NAME_LEN];
} LonoCDevice;

// Returns the maximum device name length.
//
// Used for testing and ensuring the same length across both the rust and C sides.
size_t lonoc_max_device_name_len(void);
// Uninitialise and free all memory held by a `LonoCGroup`
//
// # Arguments
//
// - `group`: ptr to the group
void lonoc_drop_group(LonoCGroup* group);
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
LonoCResult lonoc_create_group(LonoC* lonoc, LonoCGroup** group);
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
LonoCResult lonoc_set_volume_of_group(LonoCGroup* group, float volume);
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
LonoCResult lonoc_get_volume_of_group(const LonoCGroup* group, float* volume);
// Uninitialise and free all memory held by a `LonoCSound`
//
// # Arguments
//
// - `sound`: ptr to the sound
void lonoc_drop_sound(LonoCSound* sound);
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
LonoCResult lonoc_copy_sound(LonoC* lonoc, LonoCSound** new_sound, const LonoCSound* base_sound, LonoCGroup* sound_group, const bool pre_decode_sound);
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
LonoCResult lonoc_create_sound(LonoC* lonoc, LonoCSound** new_sound, const char* file_path, const bool streamed, LonoCGroup* sound_group);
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
LonoCResult lonoc_is_automatically_resetting_sound(const LonoCSound* sound, bool* is_automatic);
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
LonoCResult lonoc_automatic_reset_sound(LonoCSound* sound);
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
LonoCResult lonoc_manual_reset_sound(LonoCSound* sound);
// Check if a sound is playing.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `true` if the song is playing, `false` otherwise.
bool lonoc_is_sound_playing(const LonoCSound* sound);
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
bool lonoc_is_sound_at_end(const LonoCSound* sound);
// Check if a sound is looping.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `true` if the song is looping, `false` otherwise.
bool lonoc_is_sound_looping(const LonoCSound* sound);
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
LonoCResult lonoc_set_volume_of_sound(LonoCSound* sound, float volume);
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
LonoCResult lonoc_get_volume_of_sound(const LonoCSound* sound, float* volume);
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
LonoCResult lonoc_seek_to_start_of_sound(LonoCSound* sound);
// Stop a sound.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_stop_sound(LonoCSound* sound);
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
LonoCResult lonoc_reset_sound(LonoCSound* sound);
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
LonoCResult lonoc_start_sound(LonoCSound* sound);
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
LonoCResult lonoc_set_loop_sound(LonoCSound* sound, bool is_looping);
// Set a sound to loop.
//
// # Arguments
//
// - `sound`: ptr to the sound
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_loop_sound(LonoCSound* sound);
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
LonoCResult lonoc_unloop_sound(LonoCSound* sound);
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
LonoCResult lonoc_rest_playtime_of_sound(const LonoCSound* sound, float* playtime_seconds_left);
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
LonoCResult lonoc_fade_in_sound(LonoCSound* sound, float volume_start, float volume_end, uint64_t fade_length_in_milliseconds);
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
LonoCResult lonoc_fade_out_sound(LonoC* lonoc, LonoCSound* sound, uint64_t fade_length_milliseconds);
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
LonoCResult lonoc_fade_out_and_stop_sound(LonoCSound* sound, uint64_t fade_length_in_milliseconds);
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
LonoCResult lonoc_crossfade_sound(LonoC* lonoc, LonoCSound* current_sound, LonoCSound* next_sound, uint64_t crossfade_length_in_millisecond);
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
LonoCResult lonoc_start_in_milliseconds_sound(LonoC* lonoc, LonoCSound* sound, uint64_t milliseconds_until_start);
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
LonoCResult lonoc_stop_in_milliseconds_sound(LonoC* lonoc, LonoCSound* sound, uint64_t milliseconds_until_stop);
// Uninitialise and free all memory held by `LonoC`
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
void lonoc_drop(LonoC* lonoc);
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
LonoCResult lonoc_set_master_volume(LonoC* lonoc, float volume);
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
LonoCResult lonoc_get_master_volume(const LonoC* lonoc, float* out_float);
// Free the out parameter from `lonoc_all_devices`
//
// # Arguments
//
// - `devices`: ptr to the allocated array obtained from `lonoc_all_devices`.
void lonoc_devices_drop(LonoCDevice* devices);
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
LonoCResult lonoc_all_devices(LonoC* lonoc, LonoCDevice** out_devices, uint32_t* out_devices_amount);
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
LonoCResult lonoc_attach_device(LonoC* lonoc, const uint32_t* device_id);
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
LonoCResult lonoc_create(LonoC** lonoc);
// Simple, ready to use setup using the system default playback device
//
// # Out Parameters
//
// - `lonoc`: ptr to the lonoc instance
//
// # Returns
//
// `LONOC_OK` (0) if successful.
LonoCResult lonoc_sys_default_init(LonoC** lonoc);
#endif // !LONOC_H

