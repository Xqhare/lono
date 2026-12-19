# LonoC

The C side of Lono.

Lono is built on top of the C library `miniaudio`.
This is the side that handles memory management, setting up (and tearing down miniaudio) and makes calls easily available for rust FFI construction.

You probably don't want to use this directly.
Consider using `miniaudio` instead.

LonoC makes several key assumptions that limit it to being a backend for Lono only, and makes use of only a very limited subset of `miniaudio`'s features.

This code is licensed under the same license as Lono: [License file](../LICENSE).

This is my first C project, and I tried to make it as good as I could to serve as my 'golden reference' in the future.

You can find an example on how to use the most important functions [here](../examples/lonoc_example.c)
