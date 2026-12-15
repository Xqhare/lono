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
    int all_devices_amount;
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
    if (lonoc->all_devices_info)      { free(lonoc->all_devices_info);      }
    free(lonoc);
}
int get_device_list(LonoC* lonoc, ma_device_info* pPlaybackInfos, ma_uint32 playbackCount) {
    ma_device_info* pCaptureInfos;
    ma_uint32 captureCount;
    int result = OK;
    if (ma_context_get_devices(lonoc->context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
	result = CANT_GET_DEVICES;
	goto drop;
    }
    if (playbackCount == 0) {
	result = NO_PLAYBACK_DEVICES;
	goto drop;
    }

drop:
    return result;
}

// Does double duty:
//
// 1. Needed for `lonoc_create` to init `all_devices_*` fields
// 2. For the caller to get the list of devices
//
// My rust brain wants two functions, one pub one private; My gut tells me to split it no matter what. How? Time to experiment!
int all_devices(LonoC* lonoc, Device **out_devices, int* out_devices_amount) {
    int result = OK;
    ma_uint32 playbackCount;
    Device *all_devices = NULL;

    ma_device_info* pPlaybackInfos = malloc(sizeof(*pPlaybackInfos));
    if (pPlaybackInfos == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }

    all_devices = calloc(playbackCount, sizeof(*all_devices));
    if (all_devices == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }

    result = get_device_list(lonoc, pPlaybackInfos, playbackCount);
    if (result != OK) {
	goto drop;
    }


    for (ma_uint32 i = 0; i < playbackCount; i += 1) {
	snprintf(all_devices[i].name, sizeof(all_devices[i].name), "%s", pPlaybackInfos[i].name);
	all_devices[i].device_id = i;
	all_devices[i].is_default = pPlaybackInfos[i].isDefault;
    }

    if (result == OK) {
	*out_devices = all_devices;
	*out_devices_amount = playbackCount;
	lonoc->all_devices_amount = playbackCount;
	lonoc->all_devices_info = pPlaybackInfos;
    }

drop:
    if (result != OK) {
	free(all_devices);
	free(pPlaybackInfos);
    }
    return result;
}

int lonoc_attach_device(LonoC* lonoc, uint32_t* device_id) {
    int result = OK;
    int engine_init = INIT_ERR;
    ma_engine_config engineConfig;

    engineConfig = ma_engine_config_init();
    engineConfig.pContext = lonoc->context;

    if (*device_id >= lonoc->all_devices_amount) {
	result = DEVICE_ID_INVALID;
	goto drop;
    }
    engineConfig.pPlaybackDeviceID = &lonoc->all_devices_info[*device_id].id;

    ma_engine* pEngine = malloc(sizeof(*pEngine));
    if (pEngine == NULL) {
	result = MALLOC_ERR;
	goto drop;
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

    Device** all_devices_bind = NULL;
    int out_devices_amount = 0;

    result = all_devices(lonoc, all_devices_bind, &out_devices_amount);
    if (result != OK) {
	goto drop;
    }

    if (result == OK) {
	lonoc->context = ctx;
	*out_lonoc = lonoc; 
    }
drop:
    if (result != OK) {
	free(all_devices_bind);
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
    LonoC** lonoc = NULL;
    //LonoC** lonoc = malloc(sizeof(*lonoc));
    int result = OK;
    if ( lonoc_sys_default_init(lonoc) == OK) {
	// Code doing stuff
	sleep(1);
    } else {
	fprintf(stderr, "Something went terribly wrong!\n");
	result = 69;
    }
    lonoc_drop(*lonoc);
    //free(lonoc);
    return result;
}
