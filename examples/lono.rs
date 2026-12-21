//! A 1 to 1 translation of `lonoc_example.c`

use std::{thread::sleep, time::Duration};

use lono::Lono;

fn main() {
    let mut lono = Lono::new().unwrap();

    let music_group = lono.group_create().unwrap();
    let long_piece = lono
        .sound_create(
            "./examples/data/cancan_by_xqhare.mp3",
            true,
            Some(music_group),
        )
        .unwrap();
    let other_long_piece = lono
        .sound_create(
            "./examples/data/latenight_by_xqhare.mp3",
            true,
            Some(music_group),
        )
        .unwrap();

    let sfx_group = lono.group_create().unwrap();
    let short_piece = lono
        .sound_create("./examples/data/QuayMotionClip.mp3", false, Some(sfx_group))
        .unwrap();
    let short_piece_copy = lono.sound_copy(short_piece, Some(sfx_group), true).unwrap();

    lono.set_master_volume(0.5).unwrap();
    lono.set_group_volume(music_group, 0.33).unwrap();
    lono.set_group_volume(sfx_group, 1.0).unwrap();

    lono.sound_fade_in(long_piece, 0.0, 1.0, Duration::from_secs(2))
        .unwrap();
    println!("Started playing long piece!");
    lono.sound_start(long_piece).unwrap();
    sleep(Duration::from_secs(2));

    lono.set_master_volume(1.0).unwrap();
    lono.set_group_volume(music_group, 0.5).unwrap();

    println!("Started playing short piece overlapping!");
    lono.sound_start(short_piece).unwrap();
    sleep(Duration::from_secs(1));
    lono.sound_start(short_piece_copy).unwrap();
    sleep(Duration::from_secs(4));

    println!("Crossfade!");
    lono.sound_crossfade(long_piece, other_long_piece, Duration::from_millis(2500))
        .unwrap();
    sleep(Duration::from_secs(4));

    lono.sound_stop(other_long_piece).unwrap();
    println!("Silence at last!");
}
