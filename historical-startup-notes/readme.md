The idea is simple:

- Load and play audio files.
- Preferably in several channels (Music, SFX).
    - Even better: with volume settings per channel.
    - The dream: a master channel to limit overall output (So its really just like a game settings screen)
- User output device choice, defaulting to system default.

The use-case is games (like my SpaceShipConstructionCompany) and general applications.

I found `miniaudio` (in the subdirectory `miniaudio`) to be a good choice for this.
Its in C and seems simple to use with all the features I need.

As all my projects are written in rust, I will need to create a rust wrapper for miniaudio.
While I am at it, I could also abstract some setup away from the user.

To start off, I think that the high level API is a good fit for my needs.

# Design

Right now I am thinking a two step approach:

1. Initalise
2. Call for sounds

## Initalise

create a singular struct and load all sound data.
(There should of course still be a way of quick loading data on demand)

Expensive veryfication (if any) can be done here too.

## Call

The created struct would then expose some kind of `play(soundID, Channel)` using the per channel settings and a sound pool (HashMap? prob) (that also live on that struct)

# The Higher Purpouse

1. Learn more about C (still to write my first line!)
2. Learn about rusts build system (and how to interact with it)
3. Sort of a dry run for my gui project (microui.h along with a vendored SDL3 renderer)

# Things I will need to look into / learn

- Building. I am sure there is a way of talking to rustc that it needs to do something special when the library is included.
- FFI and C bindings for something else than kernel calls. Should be fun though.
- C -> Rust memory management. A lot of `miniaudio` doc talks about destructors & stack vs heap. Custom Drops? And keep it all on the heap for simplicity? (Idfk how sizes of unions / structs in C work. Vtable entries or am I too used to languages from the last 20 years?)
- How much of the framework will need to be in C and how much in rust?
    - I think most of the framework will be rust. Maybe shims for C bindings? Well see.
- Cross-platform. `miniaudio` is cross-platform. Do I need to tell rustc something special to keep it that way or will it use the correct target automatically?

# Naming

- Ihy: young god in Egyptian mythology. His symbols are the sistrum and a necklace. The name Ihy depicts the joy of playing the hand instrument by Hathor, or "calf." The Egyptians themselves associated the name with the noisemaker.
- Pan: Greek god of the wild, shepherds and flocks, rustic music and impromptus, and companion of the nymphs.
- Apollo: Greek god. His numerous functions include light, healing, prophecy, music, poetry, and archery.
- Dionysus: Greek god of wine-making, orchards, fruit, vegetation, fertility, festivity, insanity, ritual madness, religious ecstasy, and theatre.
- Hymen: Greek god of marriage ceremonies who inspires feasts and song.
- Hathor: Egyptian goddess. Her beneficent side represented beauty, music, dance, joy, love, sexuality, and maternal care.
- Fuxi: A culture hero in Chinese mythology, credited along with his sister and wife Nüwa with creating humanity and the invention of music, hunting, fishing, domestication, and cooking, as well as the Cangjie system of writing Chinese characters around 2900 BC or 2000 BC.
- Kui: Chinese legendary musician who invented music and dancing.
- Lono: In Hawaiian religion, the god Lono is associated with fertility, agriculture, rainfall, music and peace.
- Nltci: Native American god of the wind and wind instruments.

Shortlist:

- Lono
- Fuxi
- Nltci
- Apollo

Probably Nltci; Native American deities are severely underrepresented in the pantheon. (Don't think there is one yet)

I could make an Acronym:

- N : Noise / Note
- L : Loop / listening
- T : Technology / Track / Tape / Telling
- C : C / Continously
- I : Integrated / Interpreted

`Note Looping Technology` I actually like, but `CI`... not sure.
`Continously Interpreted` is a bit too long but the stronges contender right now. If I go with an acronym at all.

However, sorting by starting char, there are 5 & 6 projects starting with N or A respectively.

N: 5; L: 2; A: 6, F: 1

Lono or Fuxi then. Lono is almost Mono, that would fit thematically.
