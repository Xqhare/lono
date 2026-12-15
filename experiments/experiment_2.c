#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>

#include "miniaudio.h"

enum ExitCodes {
    OK = 0,
    MALLOC_ERR = 1,
    INIT_MA_ERR = 2,
    CANT_GET_DEVICES = 3,
    NO_PLAYBACK_DEVICES = 4,
    DEVICE_ID_INVALID = 5,
};
enum InitState {
    INIT_OK = 0,
    INIT_ERR = 1,
};

typedef struct {
    uint32_t device_id;
    int is_default;
    char name[MA_MAX_DEVICE_NAME_LENGTH + 1];
} Device;


typedef struct {
    ma_device_info* all_devices_info;
    unsigned int all_devices_amount;
    ma_context* context;
    ma_engine* engine;
    ma_sound_group* stream_group;
    ma_sound_group* sfx_group;
    ma_sound* stream_sound;
} LonoC;

void lonoc_drop(LonoC* lonoc) {
    if (lonoc == NULL) return;
    if (lonoc->stream_sound) { ma_sound_uninit(lonoc->stream_sound);       free(lonoc->stream_sound); }
    if (lonoc->sfx_group)    { ma_sound_group_uninit(lonoc->sfx_group);    free(lonoc->sfx_group);    }
    if (lonoc->stream_group) { ma_sound_group_uninit(lonoc->stream_group); free(lonoc->stream_group); }
    if (lonoc->engine)       { ma_engine_uninit(lonoc->engine);            free(lonoc->engine);       }
    if (lonoc->context)      { ma_context_uninit(lonoc->context);          free(lonoc->context);      }
    free(lonoc);
}

void lono_set_master_volume(LonoC* lonoc, float volume) {
    ma_engine_set_volume(lonoc->engine, volume);
}

float lono_get_master_volume(LonoC* lonoc) {
    return ma_engine_get_volume(lonoc->engine);
}

// Internal init function; Use `all_devices` instead.
int lono_devices_init(LonoC* lonoc) {
    int result = OK;
    ma_uint32 playbackCount;
    ma_device_info* pPlaybackInfos;
    ma_device_info* pCaptureInfos;
    ma_uint32 captureCount;

    if (ma_context_get_devices(lonoc->context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
	result = CANT_GET_DEVICES;
	goto drop;
    }
    if (playbackCount == 0) {
	result = NO_PLAYBACK_DEVICES;
	goto drop;
    }

    if (result == OK) {
	lonoc->all_devices_amount = playbackCount;
	lonoc->all_devices_info = pPlaybackInfos;
    }

drop:
    if (result != OK) {
	free(pPlaybackInfos);
    }
    return result;
}
// Get all devices on the system.
int all_devices(LonoC* lonoc, Device **out_devices, int* out_devices_amount) {
    int result = OK;
    Device *all_devices;
    ma_device_info* pCaptureInfos;
    ma_uint32 captureCount;

    if (ma_context_get_devices(lonoc->context, &lonoc->all_devices_info, &lonoc->all_devices_amount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
	result = CANT_GET_DEVICES;
	goto drop;
    }
    if (lonoc->all_devices_amount == 0) {
	result = NO_PLAYBACK_DEVICES;
	goto drop;
    }

    all_devices = calloc(lonoc->all_devices_amount, sizeof(*all_devices));
    if (all_devices == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }

    for (ma_uint32 i = 0; i < lonoc->all_devices_amount; i += 1) {
	snprintf(all_devices[i].name, sizeof(all_devices[i].name), "%s", lonoc->all_devices_info[i].name);
	all_devices[i].device_id = i;
	all_devices[i].is_default = lonoc->all_devices_info[i].isDefault;
    }

    if (result == OK) {
	*out_devices = all_devices;
	*out_devices_amount = lonoc->all_devices_amount;
    }

drop:
    if (result != OK) {
	free(all_devices);
    }
    return result;
}
int lonoc_attach_device(LonoC* lonoc, uint32_t* device_id) {
    int result = OK;
    int engine_init = INIT_ERR;
    ma_engine_config engineConfig;
    ma_engine* pEngine = malloc(sizeof(*pEngine));
    if (pEngine == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }

    engineConfig = ma_engine_config_init();
    engineConfig.pContext = lonoc->context;

    if (device_id != NULL) {

	if (*device_id >= lonoc->all_devices_amount) {
	    result = DEVICE_ID_INVALID;
	    goto drop;
	}
	engineConfig.pPlaybackDeviceID = &lonoc->all_devices_info[*device_id].id;
    }

    if (ma_engine_init(&engineConfig, pEngine) != MA_SUCCESS) {
	result = INIT_MA_ERR;
	goto drop;
    }
    engine_init = INIT_OK;

    if (result == OK) {
	lonoc->engine = pEngine;
    }

drop: 
    if (result != OK) {
	if (engine_init == INIT_OK) {
	    ma_engine_uninit(pEngine);
	}
	free(pEngine);
    }
    return result;
}

int lonoc_create(LonoC** out_lonoc) {
    int result = OK;
    LonoC* lonoc = calloc(1, sizeof(*lonoc));
    ma_context* ctx = malloc(sizeof(*ctx));
    int ctx_malloc = INIT_ERR;
    int ctx_ma_init = INIT_ERR;

    if (lonoc == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }
    if (ctx == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }
    ctx_malloc = INIT_OK;
    if (ma_context_init(NULL, 0, NULL, ctx) != MA_SUCCESS) {
	result = INIT_MA_ERR;
	goto drop;
    }
    ctx_ma_init = INIT_OK;
    if (result == OK) {
	lonoc->context = ctx;
    }

    result = lono_devices_init(lonoc);
    if (result != OK) {
	goto drop;
    }

    if (result == OK) {
	*out_lonoc = lonoc; 
    }
drop:
    if (result != OK) {
	if (ctx_ma_init == INIT_OK) {
	    ma_context_uninit(ctx);
	}
	if (ctx_malloc == INIT_OK) {
	    free(ctx);
	}
	free(lonoc);
    }
    return result;
}

int lonoc_sys_default_init(LonoC** out_lonoc) {
    int result = OK;
    int res = lonoc_create(out_lonoc);
    if (res != OK) {
	result = res;
	goto drop;
    }
    res = lonoc_attach_device(*out_lonoc, NULL);
    if (res != OK) {
	result = res;
	goto drop;
    }

drop:
    return result;
}
int main(void) {
    //LonoC** lonoc = NULL;// <- If using this; comment out drop & free => Null pointing bullshit in drop? or smth.
    LonoC** lonoc = calloc(1, sizeof(*lonoc));
    int result = lonoc_sys_default_init(lonoc);
    if ( result == OK) {
	// Code doing stuff
	sleep(1);
    } else {
	fprintf(stderr, "Something went terribly wrong! Code: %i\n", result);
	result = 69;
    }
    lonoc_drop(*lonoc);
    free(lonoc);
    return result;
}
