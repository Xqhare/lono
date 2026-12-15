#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "miniaudio.h"

void drop(ma_context* context, ma_engine* pEngine, ma_sound* stream_sound, ma_sound_group* stream_group, ma_sound_group* sfx_group) {

	printf("Dropping the load!\n");
	ma_sound_uninit(stream_sound);
	free(stream_sound);
	ma_sound_group_uninit(sfx_group);
	free(sfx_group);
	ma_sound_group_uninit(stream_group);
	free(stream_group);
	ma_engine_uninit(pEngine);
	free(pEngine);
	ma_context_uninit(context);
	free(context);
}
int lono_devices_init(ma_context* context, ma_device_id* device) {

	ma_device_info* pPlaybackInfos;
	ma_uint32 playbackCount;
	ma_device_info* pCaptureInfos;
	ma_uint32 captureCount;
	if (ma_context_get_devices(context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
		fprintf(stderr, "error 2!\n");
		return 2;
	}

	if (playbackCount == 0) {
		return 1;
	}

	// Loop over each device info and do something with it. Here we just print the name with their index. You may want
	// to give the user the opportunity to choose which device they'd prefer.
	for (ma_uint32 iDevice = 0; iDevice < playbackCount; iDevice += 1) {
		printf("%u; Default: %u - %s\n", iDevice,pPlaybackInfos[iDevice].isDefault, pPlaybackInfos[iDevice].name);
	}

	int idx = 0;
	printf("Choosen: %s\n", pPlaybackInfos[idx].name);

	*device = pPlaybackInfos[idx].id;
	return 0;
}
int play_stream(ma_engine* pEngine, ma_sound* stream_sound, ma_sound_group* stream_group) {
	ma_result result;

	printf("Streaming one, with fade in!\n");
	result = ma_sound_init_from_file(pEngine, "cancan_by_xqhare.mp3", MA_SOUND_FLAG_STREAM, stream_group, NULL, stream_sound);
	if (result != MA_SUCCESS) {
		return result;
	}
	if (ma_sound_start(stream_sound) != MA_SUCCESS ) {
		return 1;
	}
	return 0;
}
// Example fn / unused code
int play_stream_simple_fade(ma_engine* pEngine, ma_sound* stream_sound) {
	ma_result result;

	printf("Streaming one, with simple fade in!\n");
	result = ma_sound_init_from_file(pEngine, "cancan_by_xqhare.mp3", MA_SOUND_FLAG_STREAM, NULL, NULL, stream_sound);
	if (result != MA_SUCCESS) {
		return result;
	}
	ma_sound_set_fade_in_milliseconds(stream_sound, 0.0, 1.0, 5*1000);
	if (ma_sound_start(stream_sound) != MA_SUCCESS ) {
		return 1;
	}
	return 0;
}
// Plays a sound often and simultaniously with each other
static ma_result play_spam(ma_engine *engine, ma_sound_group *sfx_group) {
	ma_result result = MA_SUCCESS;
	ma_sound base_sound;
	ma_bool32 base_initialized = MA_FALSE;

	const size_t sounds_amount = 5;
	ma_sound *sounds = NULL;
	size_t inits = 0;

	result = ma_sound_init_from_file(engine, "QuayMotionClip.mp3", MA_SOUND_FLAG_DECODE, sfx_group, NULL, &base_sound);
	if (result != MA_SUCCESS) {
		goto cleanup;
	}
	base_initialized = MA_TRUE;

	sounds = calloc(sounds_amount, sizeof(*sounds));
	if (sounds == NULL) {
		result = MA_OUT_OF_MEMORY;
		goto cleanup;
	}

	printf("Playing many!\n");
	for (size_t i = 0; i < sounds_amount; i++) {
		result = ma_sound_init_copy(engine, &base_sound, 0, sfx_group, &sounds[i]);
		if (result != MA_SUCCESS) {
			goto cleanup;
		}
		inits++;
		ma_sound_start(&sounds[i]);
		printf("Played sound: %zu\n", i);
		sleep(1);
	}

	sleep(2);

cleanup:
	for (size_t i = 0; i < inits; i++) {
		ma_sound_uninit(&sounds[i]);
	}
	free(sounds);
	if (base_initialized) {
		ma_sound_uninit(&base_sound);
	}

	return result;
}
int play_n(ma_engine* pEngine, ma_sound_group* sfx_group, int play_amount) {
	int result = 0;
	int sound_malloc = 0;
	ma_sound* sound = malloc(sizeof(*sound));
	if (sound == NULL) {
		result = 1;
		goto drop;
	} else {
		sound_malloc = 1;
	}

	printf("Playing n times!\n");
	int master_sound_init = 0;
	if ( ma_sound_init_from_file(pEngine, "QuayMotionClip.mp3", MA_SOUND_FLAG_DECODE, sfx_group, NULL, sound)!= MA_SUCCESS)
	{
		result = 1;
		goto drop;
	}
	master_sound_init = 1;

	if (!ma_sound_is_playing(sound)) {
		printf("1 play!\n");
		ma_sound_start(sound);
	}
	int n = 0;
	while (n < play_amount - 1) {
		if (ma_sound_at_end(sound)) {
			printf("%i play!\n", n + 2);
			if (ma_sound_seek_to_pcm_frame(sound, 0) != MA_SUCCESS ){
				result = 1;
				goto drop;
			}
			ma_sound_start(sound);
			n++;
		} else {
			printf("Still playing %i; sleep\n", n + 1);
			sleep(1);
		}
	}


	printf("Looping!\n");

	ma_sound_set_looping(sound, MA_TRUE);
	ma_sound_start(sound);
	sleep(8);
	if (ma_sound_is_playing(sound)) {
		printf("Still looping!\n");
		ma_sound_stop(sound);
	}

drop:
	if (master_sound_init != 0) {
		ma_sound_uninit(sound);
	}
	if (sound_malloc != 0) {
		free(sound);
	}
	return result;
}
// Play any sound once
int play_once(ma_engine* pEngine) {
	ma_result result;

	printf("Playing once!\n");
	result = ma_engine_play_sound(pEngine, "QuayMotionClip.mp3",  NULL);
	if (result != MA_SUCCESS) {
		return 1;
	}


	int count = 0;
	// Runs just a tad longer than the clip is
	int clip_length = 2;
	while (count != clip_length) {
		printf("Waiting %i/%i\n", count, clip_length);
		count = count + 1;
		sleep(1);
	}

	return 0;
}


// What I can do:
//
// - Init & drop the miniaudio data
// - Load a sound
// - play a sound
// - Streaming of long files
// - Choose a device (And get info to determine which is which)
// - Fade in & out for single files
// - Volume control
// - Multiple channels (music / sfx)
// - Fade in & out for groups
// - Master Volume
// - Reusing sounds
//
// Left to demonstate:
//
// - How to organise all of it for rust integration
int main() {
	printf("Hello, miniaudio!\n");
	ma_result result;

	ma_context* context = malloc(sizeof(*context));
	if (context == NULL) {
		return 1;
	}
	if (ma_context_init(NULL, 0, NULL, context) != MA_SUCCESS) {
		fprintf(stderr, "error 1!\n");
		return 1;
	}
	ma_device_id device;
	if (lono_devices_init(context, &device) != 0) {
		return 1;
	}

	ma_engine_config engineConfig;
	engineConfig = ma_engine_config_init();
	engineConfig.pPlaybackDeviceID = &device;
	engineConfig.pContext = context;

	ma_engine* pEngine = malloc(sizeof(*pEngine));
	if (pEngine == NULL) {
		return 1;
	}
	result = ma_engine_init(&engineConfig, pEngine);
	if (result != MA_SUCCESS) {
		return result;
	}

	ma_engine_set_volume(pEngine, 0.5);

	ma_sound* stream_sound = malloc(sizeof(*stream_sound));
	if (stream_sound == NULL) {
		return 1;
	}
	ma_sound_group* stream_group = malloc(sizeof(*stream_group));
	if (stream_group == NULL) {
		return 1;
	}
	if (ma_sound_group_init(pEngine, 0, NULL, stream_group) != MA_SUCCESS) {
		return 1;
	}
	ma_sound_group_set_fade_in_milliseconds(stream_group, 0, 1, 5*1000);
	ma_sound_group_set_volume(stream_group, 0.33);
	ma_sound_group* sfx_group = malloc(sizeof(*sfx_group));
	if (sfx_group == NULL) {
		return 1;
	}
	if (ma_sound_group_init(pEngine, 0, NULL, sfx_group) != MA_SUCCESS) {
		return 1;
	}
	ma_sound_group_set_volume(sfx_group, 1.0);


	if (play_stream(pEngine, stream_sound, stream_group) != 0 ) {
		return 1;
	}
	ma_engine_set_volume(pEngine, 1);
	if (play_once(pEngine) != 0 ) {
		return 1;
	}
	if (play_spam(pEngine, sfx_group) != MA_SUCCESS ) {
		return 1;
	}

	// Let the stream play a bit longer
	sleep(4);
	ma_sound_group_set_volume(stream_group, 0.5);

	if (play_n(pEngine, sfx_group, 4) != 0 ) {
		return 1;
	}
	ma_sound_group_set_volume(stream_group, 1.0);
	sleep(4);

	drop(context, pEngine, stream_sound, stream_group, sfx_group);

	printf("Goodbye, miniaudio!\n");
	return 0;
}
