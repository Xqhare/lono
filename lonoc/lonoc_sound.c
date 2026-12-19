#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "lonoc.h"
#include "lonoc_internal.h"


void lonoc_drop_sound(LonoCSound* sound) {
    if (sound == NULL) return;
    ma_sound_uninit(&sound->inner);
    free(sound);
}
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
LonoCResult lonoc_set_volume_of_sound(LonoCSound* sound, float volume) {
    if (sound == NULL) {
	return LONOC_UNINITIALISED_SOUND;
    }
    ma_sound_set_volume(&sound->inner, volume);
    return LONOC_OK;
}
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
LonoCResult lonoc_loop_sound(LonoCSound* sound) {
    return lonoc_set_loop_sound(sound, true);
}
LonoCResult lonoc_unloop_sound(LonoCSound* sound) {
    return lonoc_set_loop_sound(sound, false);
}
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
