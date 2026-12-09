
Built in support:

- .wav
- .mp3
- .flac

More than enough for me.

# High Level API

- Resource management for loading and streaming sounds. (exactly what I want!)
- A node graph for advanced mixing and effect processing. (For the different 'channels' (music, sfx, master,…) I would think)
- A high level "engine" that wraps around the resource manager and node graph.

## Engine

### Init

Need to create an engine.

There is `ma_engine`:

greping for it there is a wall of :

```bash
miniaudio.h:11363:MA_API ma_node_graph* ma_engine_get_node_graph(ma_engine* pEngine);
miniaudio.h:11365:MA_API ma_resource_manager* ma_engine_get_resource_manager(ma_engine* pEngine);
miniaudio.h:11367:MA_API ma_device* ma_engine_get_device(ma_engine* pEngine);
miniaudio.h:11368:MA_API ma_log* ma_engine_get_log(ma_engine* pEngine);
miniaudio.h:11369:MA_API ma_node* ma_engine_get_endpoint(ma_engine* pEngine);
miniaudio.h:11370:MA_API ma_uint64 ma_engine_get_time_in_pcm_frames(const ma_engine* pEngine);
miniaudio.h:11371:MA_API ma_uint64 ma_engine_get_time_in_milliseconds(const ma_engine* pEngine);
miniaudio.h:11372:MA_API ma_result ma_engine_set_time_in_pcm_frames(ma_engine* pEngine, ma_uint64 globalTime);
miniaudio.h:11373:MA_API ma_result ma_engine_set_time_in_milliseconds(ma_engine* pEngine, ma_uint64 globalTime);
miniaudio.h:11374:MA_API ma_uint64 ma_engine_get_time(const ma_engine* pEngine);                  /* Deprecated. Use ma_engine_get_time_in_pcm_frames(). Will be removed in version 0.12. */
```

I think C uses UFCS so all of that are 'provided' associated functions so to say.
Brings up the issue of the structure of this 'pEngine' type.

In the examples, they simply `ma_engine engine;`; And if I read the grep right there seems to be a default impl. Hopefully that one is enough?

`The engine itself is a node graph (ma_node_graph) which means you can pass a pointer to the engine object into any of the ma_node_graph APIs (with a cast).` -> I understand some of these words!

`Note that all objects in miniaudio, including the ma_engine object in the example above, are transparent structures.` -> Seems kind of important, but what does that mean exactly?
Opaque structures => inner, hidden structs?

!! `The ma_engine API uses the same config/init pattern used all throughout miniaudio. To configure an engine, you can fill out a ma_engine_config object and pass it into the first parameter of ma_engine_init(): `
This seems like exactly what I want, custom config!
```c
ma_result result;
ma_engine engine;
ma_engine_config engineConfig;

engineConfig = ma_engine_config_init();
engineConfig.pResourceManager = &myCustomResourceManager;   // <-- Initialized as some earlier stage.

result = ma_engine_init(&engineConfig, &engine);
if (result != MA_SUCCESS) {
    return result;
}
```

No custom manager as ` This is particularly useful if you want to have multiple engine's share the same resource manager.`

Actual init:

Stack seems stupid for what I want, so `ma_engine* pEngine = malloc(sizeof(*pEngine));` it is.

So final code would already be basically:

```c
ma_result result;
ma_engine* pEngine = malloc(sizeof(*pEngine));
ma_engine_config engineConfig;

engineConfig = ma_engine_config_init();

result = ma_engine_init(&engineConfig, &engine);
if (result != MA_SUCCESS) {
    return result;
}
```

### Drop

`The engine must be uninitialized with ma_engine_uninit() when it's no longer needed. `

## Devices

Seems 'simple' enough:

The most basic way to initialize the engine is with a default config, like so:

    ```c
    ma_result result;
    ma_engine engine;

    result = ma_engine_init(NULL, &engine);
    if (result != MA_SUCCESS) {
        return result;  // Failed to initialize the engine.
    }
    ```

This will result in the engine initializing a playback device using the operating system's default
device. This will be sufficient for many use cases, but if you need more flexibility you'll want to
configure the engine with an engine config:

    ```c
    ma_result result;
    ma_engine engine;
    ma_engine_config engineConfig;

    engineConfig = ma_engine_config_init();
    engineConfig.pDevice = &myDevice;

    result = ma_engine_init(&engineConfig, &engine);
    if (result != MA_SUCCESS) {
        return result;  // Failed to initialize the engine.
    }
    ```

How exactly I could get all devices, and give the caller of the lib something to choose from (with some kind of context like a device name) I dont yet know.

If push comes to shove I can just stick to system default; not like real games dont also do that.

## Sounds

`Sounds can be faded in and out with ma_sound_set_fade_in_pcm_frames(). `

### Sound Groups

!! `A sound group is used as a mechanism to organise sounds into groups which have their own effect processing and volume control. An example is a game which might have separate groups for sfx, voice and music. Each of these groups have their own independent volume control. Use ma_sound_group_init() or ma_sound_group_init_ex() to initialize a sound group.`

!! `The master volume of the engine can be controlled with ma_engine_set_volume() which takes a linear scale, with 0 resulting in silence and anything above 1 resulting in amplification.`

### Inline

Just `ma_engine_play_sound(&engine, "my_sound.wav", NULL);`. (last is 'sound group')

### Init & Drop a Sound

```c
ma_result result;
ma_sound sound;

result = ma_sound_init_from_file(&engine, "my_sound.wav", 0, NULL, NULL, &sound);
if (result != MA_SUCCESS) {
    return result;
}

ma_sound_start(&sound);

ma_sound_uninit(&sound); // To drop i think
```

Now: `This returns a ma_sound object which represents a single instance of the specified sound file. If you want to play the same file multiple times simultaneously, you need to create one sound for each instance.`

1. What exactly returns 'ma_sound object'? line 2 of the example ('sound') or 'result'? Im guessing 'sound'?
2. Do I need to call 'ma_sound_init…' for each sound object I want to play multiple?

!! `You can use ma_sound_init_copy() to initialize a copy of another sound. Note, however, that this only works for sounds that were initialized with ma_sound_init_from_file() and without the MA_SOUND_FLAG_STREAM flag. ` -> So what do I do with music files that need to be streamed then?

!! `Sounds are not started by default. Start a sound with ma_sound_start() and stop it with ma_sound_stop(). When a sound is stopped, it is not rewound to the start. Use ma_sound_seek_to_pcm_frame(&sound, 0) to seek back to the start of a sound.`

#### Params for 'ma_sound_init_from_file'

1. engine
2. path to file
3. `a set of flags that control how the sound be loaded and a few options on which features should be enabled for that sound.` -> MA_SOUND_FLAG_DECODE to push decoding into asset loading, not playing the asset; Not async to keep it simpler?
    - `ma_sound_init_from_file(&engine, "my_sound.wav", MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_ASYNC, pGroup, NULL, &sound);` -> For async and decoding; Should be fine really (`6.1. Asynchronous Loading and Synchronization` -> Ehhhhh maybe not actually)
    - `MA_SOUND_FLAG_STREAM` for large / long files!
4. Pointer to SoundGroup
5. ???
6. the ma_sound object

Volume control for individual sounds seems available & Spatialization (enabled by default; can stay that way; but panning etc can be done at a much later stage if really needed); But can be ignored for what I want I think

Might be nice `Sounds can be faded in and out with ma_sound_set_fade_in_pcm_frames(). `.

#### 6. Resource Management

Has more details.

!! `When loading a sound file, the resource manager will give you back a ma_data_source compatible object called ma_resource_manager_data_source. This object can be passed into any ma_data_source API which is how you can read and seek audio data.`

```c
ma_resource_manager_config config;
ma_resource_manager resourceManager;

config = ma_resource_manager_config_init();

// offloading the cost of data conversion to load time rather than dynamically converting at mixing time
config.decodedFormat     = device.playback.format;
config.decodedChannels   = device.playback.channels;
config.decodedSampleRate = device.sampleRate;

result = ma_resource_manager_init(&config, &resourceManager);
if (result != MA_SUCCESS) {
    ma_device_uninit(&device);
    printf("Failed to initialize the resource manager.");
    return -1;
}
```
