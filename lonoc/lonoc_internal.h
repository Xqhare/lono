
#ifndef LONOC_INTERNAL_H
#define LONOC_INTERNAL_H

#include "lonoc.h"
#include "./miniaudio/miniaudio.h"

typedef struct LonoCSound { 
    ma_sound inner;
    bool needs_reset;
    bool auto_reset;
} LonoCSound;

typedef struct LonoCGroup { ma_sound_group inner; } LonoCGroup;

typedef struct LonoCDeviceCache {
    ma_device_info* infos;
    uint32_t count;
} LonoCDeviceCache;

typedef struct LonoC {
    LonoCDeviceCache device_cache;
    ma_context* context;
    ma_engine* engine;
} LonoC;

#endif // !LONOC_INTERNAL_H

