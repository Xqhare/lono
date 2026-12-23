# Lono

An audio backend library based on miniaudio

It follows my "All code written by me or part of rust's standard library and libc" philosophy.
You can learn more about that [here](https://blog.xqhare.net/posts/why_solve_problems/).

## Features

- _**No dependencies**_: All code is written by me or part of std (plus `cc` as a build-time dependency for compiling the C backend).
- **Audio formats**: Built-in support for `.wav`, `.mp3`, and `.flac` via `miniaudio`.
- **Playback device selection**: Use the system default device via `Lono::new()`, or enumerate and choose any playback device via `Lono::new_custom()` (`LonoBuilder`).
- **3-tier volume control**: Independent master, group (e.g., music, SFX), and per-sound volume control.
- **Decoded & streamed audio**: Pre-decode short SFX into RAM for cheap overlapping copies (`Lono::sound_copy`), or stream long tracks directly from disk.
- **Fades, crossfades & scheduling**: Built-in fade-in, fade-out, crossfade, and future start/stop scheduling using `std::time::Duration`, with automatic sound reset on replay.

> **Thread safety:** `Lono` is `!Send` and `!Sync` — keep it on a single thread.

## Roadmap

`Lono` uses my [nomos](https://github.com/xqhare/nomos) project management system.

The roadmap for this project can be found in the [nomos.nomos](nomos.nomos) file.

All nomos files follow the syntax defined [here](https://github.com/Xqhare/nomos/blob/master/spec/).

## Naming

As with all my projects, `Lono` is named after an ancient deity.
Learn more about my naming scheme [here](https://blog.xqhare.net/posts/explaining_the_pantheon/).

The Hawaiian god Lono is associated with fertility, agriculture, rainfall, music and peace.

## Usage

### Importing

Add the following to your `Cargo.toml`:

```toml
[dependencies]
lono = { git = "https://github.com/xqhare/lono" }
```

### Example

```rust,no_run
use std::time::Duration;
use lono::Lono;

let mut lono = Lono::new().unwrap();
let sfx = lono.group_create().unwrap();
let clip = lono
    .sound_create("./examples/data/QuayMotionClip.mp3", false, Some(sfx))
    .unwrap();

assert!(lono.set_master_volume(0.8).is_ok());
assert!(lono.set_group_volume(sfx, 0.5).is_ok());
assert!(lono.sound_fade_in(clip, 0.0, 1.0, Duration::from_millis(250)).is_ok());
assert!(lono.sound_start(clip).is_ok());
```

### Testing & Examples

Because `Lono` opens a real OS audio playback device, rustdoc examples are marked `no_run` so they are compile-checked without failing in headless CI environments. For a full end-to-end audio test covering groups, streaming, overlapping copies, volume tiers, and crossfading, run [`examples/lono.rs`](examples/lono.rs):

```bash
cargo run --example lono
```

### Custom Playback Device

`Lono` can be told which playback device it should use.

Some important notes:

1. Device ID's may change between runs. (The ID is just the order the system reports all devices.)
2. After initialising `Lono` you cannot change the playback device of that `Lono` instance.

#### Persisting a User Defined Playback Device

Store the `name` of the chosen device, iterate through the devices and use the id of the device with a matching `name`.

A device name *can* change between runs (e.g. a software update to the playback device itself updating its reporting name), but is unlikely enough to be considered an edge-case (and handled the same way a missing device must be).

If no device can be found, it is highly likely that the user has disconnected the playback device from the system. Providing a fallback to the system default is advisable.

#### Changing the Playback Device

Sounds and groups are part of the `Lono` instance they are created in and cannot be moved into a new instance.

If you want to change the playback device, construct a new `Lono` instance (using the chosen device), recreate all needed sounds and groups on the new instance, and replace your old instance with the new one.

This may be computationally expensive if not handled carefully.

## Backend

`Lono` uses the C library `miniaudio` as its backend.

For this I have written a small C library `LonoC`: [Readme](lonoc/README.md).

Because of this, `Lono` also pulls in the [`cc`](https://crates.io/crates/cc) crate for building.
`cc` is maintained by the rust-lang team, and is thus part of the standard library. Fight me.

Tested with `gcc`. At least builds using `musl` as well.

## License

Lono is distributed under the [MIT](https://github.com/xqhare/lono/blob/master/LICENSE) license.

## Contributing

See [CONTRIBUTING](https://github.com/xqhare/lono/blob/master/CONTRIBUTING.md) for contribution guidelines.
