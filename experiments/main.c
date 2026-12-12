#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "miniaudio.h"

int all_devices(ma_context* context, ma_device_id* device) {

	ma_device_info* pPlaybackInfos;
	ma_uint32 playbackCount;
	ma_device_info* pCaptureInfos;
	ma_uint32 captureCount;
	if (ma_context_get_devices(context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
		printf("error 2!\n");
		return 2;
	}

	// Loop over each device info and do something with it. Here we just print the name with their index. You may want
	// to give the user the opportunity to choose which device they'd prefer.
	for (ma_uint32 iDevice = 0; iDevice < playbackCount; iDevice += 1) {
		printf("%d; Default: %b - %s\n", iDevice,pPlaybackInfos[iDevice].isDefault, pPlaybackInfos[iDevice].name);
	}

	int idx = 0;
	printf("Choosen: %s\n", pPlaybackInfos[idx].name);

	*device = pPlaybackInfos[idx].id;
	return 0;
}
// Plays a sound often and simultaniously with each other
int play_spam(ma_engine* pEngine) {
	ma_result result;
	ma_sound sound;

	printf("Playing many!\n");
	result = ma_sound_init_from_file(pEngine, "QuayMotionClip.mp3", MA_SOUND_FLAG_DECODE, NULL, NULL, &sound);
	if (result != MA_SUCCESS) {
		return result;
	}

	ma_sound sounds[5]; 

	for (int count = 0; count < 5; count++) {
		ma_sound_init_copy(pEngine, &sound, 0, NULL, &sounds[count]);
		ma_sound_start(&sounds[count]);
		printf("Played sound: %d\n", count);
		sleep(1);
	}

	// Wait long enough for the final clip to finish before cleaning up
	sleep(2);

	for (int count = 0; count < 5; count++) {
		ma_sound_uninit(&sounds[count]);
	}
	ma_sound_uninit(&sound);

	return 0;
}
// Play any sound once
int play_once(ma_engine* pEngine) {
	ma_result result;

	printf("Playing once!\n");
	result = ma_engine_play_sound(pEngine, "QuayMotionClip.mp3",  NULL);
	if (result != MA_SUCCESS) {
		return result;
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

// What I already can do:
//
// - Init & drop the miniaudio data
// - Load a sound
// - play a sound
// - Choose a device (And get info to determine which is which)
//
// Left to demonstate:
//
// - Volume control
// - Multiple channels (music / sfx)
// - Streaming of long files
//
// - How to organise all of it for rust integration
int main() {
	printf("Hello, miniaudio!\n");
	ma_result result;

	ma_context context;
	if (ma_context_init(NULL, 0, NULL, &context) != MA_SUCCESS) {
		printf("error 1!\n");
		return 1;
	}
	ma_engine* pEngine = malloc(sizeof(*pEngine));
	ma_device_id device;
	if (all_devices(&context, &device) != 0) {
		return 1;
	}

	ma_engine_config engineConfig;
	engineConfig = ma_engine_config_init();
	engineConfig.pPlaybackDeviceID = &device;
	engineConfig.pContext = &context;
	result = ma_engine_init(&engineConfig, pEngine);
	if (result != MA_SUCCESS) {
		return result;
	}

	play_once(pEngine);
	play_spam(pEngine);

	printf("Dropping the load!\n");
	ma_engine_uninit(pEngine);
	ma_context_uninit(&context);
	free(pEngine);

	printf("Goodbye, miniaudio!\n");
	return 0;
}
