#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

#include "lonoc.h"
#include "lonoc_internal.h"

void lonoc_drop_group(LonoCGroup* group) {
    if (group == NULL) return;
    ma_sound_group_uninit(&group->inner); 
    free(group);
}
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
LonoCResult lonoc_set_volume_of_group(LonoCGroup* group, float volume) {
    if (group == NULL) {
	return LONOC_UNINITIALISED_GROUP;
    }
    ma_sound_group_set_volume(&group->inner, volume);
    return LONOC_OK;
}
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

