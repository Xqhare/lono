#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <stdbool.h>

#include "miniaudio.h"

typedef enum {
    LONOC_OK = 0,
    LONOC_MALLOC_ERR = 1,
    LONOC_INIT_MINIAUDIO_ERR = 2,
    LONOC_CANT_GET_DEVICES = 3,
    LONOC_NO_PLAYBACK_DEVICES = 4,
    LONOC_DEVICE_ID_INVALID = 5,
    LONOC_UNINITIALISED = 6,
    LONOC_DOUBLE_INITIALISATION = 7,
    LONOC_UNINITIALISED_OUT_PARAMETER = 8,
} LonoCResult ;

typedef struct {
    uint32_t device_id;
    int is_default;
    char name[MA_MAX_DEVICE_NAME_LENGTH + 1];
} LonoCDevice;

typedef struct {
    ma_device_info* infos;
    uint32_t count;
} LonoCDeviceCache;

typedef struct {
    LonoCDeviceCache device_cache;
    ma_context* context;
    ma_engine* engine;
    ma_sound_group* stream_group;
    ma_sound_group* sfx_group;
    ma_sound* stream_sound;
} LonoC;

// Uninitialise and free all memory held by `LonoC`
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
void lonoc_drop(LonoC* lonoc) {
    if (lonoc == NULL) return;
    if (lonoc->stream_sound) { ma_sound_uninit(lonoc->stream_sound);       free(lonoc->stream_sound); }
    if (lonoc->sfx_group)    { ma_sound_group_uninit(lonoc->sfx_group);    free(lonoc->sfx_group);    }
    if (lonoc->stream_group) { ma_sound_group_uninit(lonoc->stream_group); free(lonoc->stream_group); }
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
void lonoc_devices_free(LonoCDevice* devices) { free(devices); }

// Get all devices on the system.
//
// # Arguments
//
// - `lonoc`: ptr to the lonoc instance
//
// # Out Parameters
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
    LonoCResult result = lonoc_sys_default_init(&lonoc);
    if ( result == LONOC_OK) {
	// Code doing stuff
	sleep(1);
    } else {
	fprintf(stderr, "Something went terribly wrong! Code: %i\n", result);
	result = 69;
    }
    lonoc_drop(lonoc);
    return result;
}
