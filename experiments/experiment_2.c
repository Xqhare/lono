#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "miniaudio.h"

enum ExitCodes {
    OK = 0,
    MALLOC_ERR = 1,
    INIT_MA_ERR = 2,
    CANT_GET_DEVICES = 3,
    NO_PLAYBACK_DEVICES = 4,
};
enum InitState {
    INIT_OK = 0,
    INIT_ERR = 1,
};

typedef struct {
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

typedef struct {
    ma_device_id device_id;
    int is_default;
    char name[257]; // 256 + NULL as per doc
} Device;

int all_devices(Device *devices, ma_context* context) {
    ma_device_info* pPlaybackInfos;
    ma_uint32 playbackCount;
    ma_device_info* pCaptureInfos;
    ma_uint32 captureCount;
    int result = OK;
    if (ma_context_get_devices(context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
	result = CANT_GET_DEVICES;
	goto drop;
    }
    if (playbackCount == 0) {
	result = NO_PLAYBACK_DEVICES;
	goto drop;
    }

    Device *all_devices = NULL;
    all_devices = calloc(playbackCount, sizeof(*all_devices));
    if (all_devices == NULL) {
	result = MALLOC_ERR;
	goto drop;
    }

    for (ma_uint32 iDevice = 0; iDevice < playbackCount; iDevice += 1) {
	Device a_device = {0};
	strcpy(a_device.name, pPlaybackInfos[iDevice].name);
	a_device.device_id = pPlaybackInfos[iDevice].id;
	a_device.is_default = pPlaybackInfos[iDevice].isDefault;
	all_devices[iDevice] = a_device;
    }

    if (result == OK) {
	*devices = *all_devices;
    }
drop: 
    return result;
}

int lonoc_attach_device(LonoC* lonoc, ma_device_id* device_id) {
    ma_engine_config engineConfig;

    engineConfig = ma_engine_config_init();
    if (device_id != NULL) {
	engineConfig.pPlaybackDeviceID = device_id;
    }
    engineConfig.pContext = lonoc->context;

    int result = OK;
    int engine_init = INIT_ERR;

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
	if (engine_init != INIT_OK) {
	    ma_engine_uninit(pEngine);
	}
	free(pEngine);
    }
    return result;
}

int lonoc_create(LonoC** out_lonoc) {
    LonoC* lonoc = calloc(1, sizeof(*lonoc));
    if (lonoc == NULL) {
        return MALLOC_ERR;
    }

    ma_context* ctx = malloc(sizeof(*ctx));
    if (ctx == NULL) {
        free(lonoc);
        return MALLOC_ERR;
    }
    if (ma_context_init(NULL, 0, NULL, ctx) != MA_SUCCESS) {
        free(ctx);
        free(lonoc);
        return INIT_MA_ERR;
    }

    lonoc->context = ctx;
    *out_lonoc = lonoc; 
    return OK;
}

int lonoc_sys_default_init(LonoC** lonoc) {
    int result = OK;
    int res = lonoc_create(lonoc);
    if (res != OK) {
	result = res;
	goto drop;
    }
    res = lonoc_attach_device(*lonoc, NULL);
    if (res != OK) {
	result = res;
	goto drop;
    }

drop:
    return result;
}
int main(void) {
    LonoC** lonoc = malloc(sizeof(*lonoc));
    int result = OK;
    if ( lonoc_sys_default_init(lonoc) == OK) {
	// Code doing stuff
	sleep(1);
    } else {
	fprintf(stderr, "Something went terribly wrong!\n");
	result = 69;
    }
    lonoc_drop(*lonoc);
    free(lonoc);
    return result;
}
