#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "lonoc.h"
#include "lonoc_internal.h"

_Static_assert(LONOC_MAX_DEVICE_NAME_LEN == MA_MAX_DEVICE_NAME_LENGTH + 1,
               "LONOC_MAX_DEVICE_NAME_LEN must match miniaudio!");

size_t lonoc_max_device_name_len(void) { return LONOC_MAX_DEVICE_NAME_LEN; }

// Internal init function.
//
// Used during first init stage to load the devices cache into `lonoc`.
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
void lonoc_devices_drop(LonoCDevice* devices) { free(devices); }

void lonoc_drop(LonoC* lonoc) {
    if (lonoc == NULL) return;
    if (lonoc->engine)       { ma_engine_uninit(lonoc->engine);            free(lonoc->engine);       }
    if (lonoc->context)      { ma_context_uninit(lonoc->context);          free(lonoc->context);      }
    free(lonoc);
}
LonoCResult lonoc_set_master_volume(LonoC* lonoc, float volume) {
    if (lonoc == NULL || lonoc->engine == NULL) {
	return LONOC_UNINITIALISED;
    }
    ma_engine_set_volume(lonoc->engine, volume);
    return LONOC_OK;
}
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

