#include <stdbool.h>
#include <stdio.h>
#ifdef _WIN32
    #include <windows.h>
    static void sleep_seconds(unsigned int seconds) {
        Sleep(seconds * 1000);
    }
#else
    #include <unistd.h>
    static void sleep_seconds(unsigned int seconds) {
        sleep(seconds);
    }
#endif
#include "lonoc.h"

int main(void) {
    LonoC* lonoc = NULL;
    LonoCGroup* music_group = NULL;
    LonoCSound* long_piece = NULL;
    LonoCSound* other_long_piece = NULL;
    LonoCGroup* sfx_group = NULL;
    LonoCSound* short_piece = NULL;
    LonoCSound* short_piece_copy = NULL;

    LonoCResult result = lonoc_sys_default_init(&lonoc);
    if ( result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_create_group(lonoc, &music_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &long_piece, "../examples/data/cancan_by_xqhare.mp3", true, music_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &other_long_piece, "../examples/data/latenight_by_xqhare.mp3", true, music_group);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_create_group(lonoc, &sfx_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_create_sound(lonoc, &short_piece, "../examples/data/QuayMotionClip.mp3", false, sfx_group);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_copy_sound(lonoc, &short_piece_copy, short_piece, sfx_group, true);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_set_master_volume(lonoc, 0.5);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(music_group, 0.33);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(sfx_group, 1.0);
    if (result != LONOC_OK) {
	goto drop;
    }

    result = lonoc_fade_in_sound(long_piece, 0.0, 1.0, 2000);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Started playing long piece!\n");
    result = lonoc_start_sound(long_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep_seconds(2);
    result = lonoc_set_master_volume(lonoc, 1.0);
    if (result != LONOC_OK) {
	goto drop;
    }
    result = lonoc_set_volume_of_group(music_group, 0.5);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Started playing short piece overlapping!\n");
    result = lonoc_start_sound(short_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep_seconds(1);
    result = lonoc_start_sound(short_piece_copy);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep_seconds(4);

    printf("Crossfade!\n");
    result = lonoc_crossfade_sound(lonoc, long_piece, other_long_piece, 2500);
    if (result != LONOC_OK) {
	goto drop;
    }
    sleep_seconds(4);

    result = lonoc_stop_sound(other_long_piece);
    if (result != LONOC_OK) {
	goto drop;
    }
    printf("Silence at last!\n");
    sleep_seconds(1);
drop:
    lonoc_drop_sound(short_piece_copy);
    lonoc_drop_sound(short_piece);
    lonoc_drop_group(sfx_group);
    lonoc_drop_sound(other_long_piece);
    lonoc_drop_sound(long_piece);
    lonoc_drop_group(music_group);
    lonoc_drop(lonoc);
    if ( result != LONOC_OK) {
	fprintf(stderr, "Something went terribly wrong! Code: %i\n", result);
    }
    return result;
}
