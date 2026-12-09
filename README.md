# Lono

TODO:

- Consider ArgosCI integration
- Consider needed dependencies in `Cargo.toml`

An audio backend library based on miniaudio

It follows my "All code written by me or part of rust's standard library and libc" philosophy.
You can learn more about that [here](https://blog.xqhare.net/posts/why_solve_problems/).

## Features

- _**No dependencies**_: All code is written by me or part of std.

## Environment

Lono expects the environment to provide:

- `ls` UNIX command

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
Lono = { git = "https://github.com/xqhare/lono" }
```

### Example

```rust

```

## License

Lono is distributed under the [MIT](https://github.com/xqhare/lono/blob/master/LICENSE) license.

## Contributing

See [CONTRIBUTING](https://github.com/xqhare/lono/blob/master/CONTRIBUTING.md) for contribution guidelines.
