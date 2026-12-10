#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "miniaudio.h"

ma_device all_devices(ma_engine* pEngine,ma_context context) {

	ma_device_info* pPlaybackInfos;
	ma_uint32 playbackCount;
	ma_device_info* pCaptureInfos;
	ma_uint32 captureCount;
	if (ma_context_get_devices(&context, &pPlaybackInfos, &playbackCount, &pCaptureInfos, &captureCount) != MA_SUCCESS) {
		printf("error 2!\n");
		exit(1);
	}

	// Loop over each device info and do something with it. Here we just print the name with their index. You may want
	// to give the user the opportunity to choose which device they'd prefer.
	for (ma_uint32 iDevice = 0; iDevice < playbackCount; iDevice += 1) {
		// Im gonna assume idx '0' is system default
		// ==> Nope, of the two I have the last is my system output...
		//
		// Ok:
		// Idx 0: Monitor (HDMI 3) out
		// Idx 1: HD audio controller (headphones)
		//
		// `.isDefault`!
		printf("%d; Default: %b - %s\n", iDevice,pPlaybackInfos[iDevice].isDefault, pPlaybackInfos[iDevice].name);
	}

	ma_device_config config = ma_device_config_init(ma_device_type_playback);
	// why does this output to headphones?
	int idx = 0;
	printf("Choosen: %s\n", pPlaybackInfos[idx].name); // does report HDMI 3
	config.playback.pDeviceID = &pPlaybackInfos[idx].id;
	
	// I don't think any of this is right;
	 config.playback.format    = ma_format_unknown;
	 config.playback.channels  = pPlaybackInfos[idx].nativeDataFormatCount;
	 config.sampleRate         = 48000;
	// Lets jsut hope I dont need all of this
	// config.dataCallback       = data_callback;
	// config.pUserData          = pMyCustomData;

	ma_device device;
	if (ma_device_init(&context, &config, &device) != MA_SUCCESS) {
		printf("error 3!\n");
		exit(1);
	}

	return device;
}
// Plays a sound often and simultaniously with each other
int play_spam(ma_engine* pEngine) {
	ma_result result;
	ma_sound sound;

	printf("Playing many!\n");
	result = ma_sound_init_from_file(pEngine, "ArbeiterVonWienClip.mp3", MA_SOUND_FLAG_DECODE, NULL, NULL, &sound);
	if (result != MA_SUCCESS) {
		return result;
	}

	ma_sound sounds[10]; 

	for (int count = 0; count < 10; count++) {
		ma_sound_init_copy(pEngine, &sound, 0, NULL, &sounds[count]);
		ma_sound_start(&sounds[count]);
		printf("Played sound: %d\n", count);
		sleep(1);
	}

	// Wait long enough for the final clip to finish before cleaning up
	sleep(6);

	for (int count = 0; count < 10; count++) {
		ma_sound_uninit(&sounds[count]);
	}
	ma_sound_uninit(&sound);

	return 0;
}
// Play any sound once
int play_once(ma_engine* pEngine) {
	ma_result result;

	printf("Playing once!\n");
	result = ma_engine_play_sound(pEngine, "ArbeiterVonWienClip.mp3",  NULL);
	if (result != MA_SUCCESS) {
		return result;
	}


	int count = 0;
	// Runs just a tad longer than the clip is
	int clip_length = 6;
	while (count != clip_length) {
		printf("Waiting %i/%i\n", count, clip_length);
		count = count + 1;
		sleep(1);
	}

	return 0;
}
int main() {
	printf("Hello, miniaudio!\n");
	ma_result result;

	ma_context context;
	if (ma_context_init(NULL, 0, NULL, &context) != MA_SUCCESS) {
		printf("error 1!\n");
		return 1;
	}
	ma_engine* pEngine = malloc(sizeof(*pEngine));
	ma_device device = all_devices(pEngine, context);

	ma_resource_manager_config rm_config = ma_resource_manager_config_init();
	ma_resource_manager resourceManager;
	result = ma_resource_manager_init(&rm_config, &resourceManager);
	if (result != MA_SUCCESS) {
		ma_device_uninit(&device);
		printf("Failed to initialize the resource manager.\n");
		return -1;
	}
	ma_engine_config engineConfig;
	engineConfig = ma_engine_config_init();

	result = ma_engine_init(&engineConfig, pEngine);
	if (result != MA_SUCCESS) {
		return result;
	}


	play_once(pEngine);
	play_spam(pEngine);
	ma_device_uninit(&device);
	ma_context_uninit(&context);
	printf("Goodbye, miniaudio!\n");
	return 0;
}
