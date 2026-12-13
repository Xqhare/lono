#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "miniaudio.h"

typedef struct {
    ma_context* context;
    ma_engine* engine;
    ma_sound_group* stream_group;
    ma_sound_group* sfx_group;
    ma_sound* stream_sound;
} LonoC;

void audio_drop(LonoC* lonoc) {
    // Because every non-NULL field is GUARANTEED to be initialized,
    // this single function safely cleans up BOTH partial-init failures AND normal shutdown!
    if (lonoc->stream_sound) { ma_sound_uninit(lonoc->stream_sound);       free(lonoc->stream_sound); }
    if (lonoc->sfx_group)    { ma_sound_group_uninit(lonoc->sfx_group);    free(lonoc->sfx_group);    }
    if (lonoc->stream_group) { ma_sound_group_uninit(lonoc->stream_group); free(lonoc->stream_group); }
    if (lonoc->engine)       { ma_engine_uninit(lonoc->engine);            free(lonoc->engine);       }
    if (lonoc->context)      { ma_context_uninit(lonoc->context);          free(lonoc->context);      }
}

LonoC* lonoc_init(void) {}
