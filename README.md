# GuitarComposer

GuitarComposer is an open-source songwriting tool for guitarists. You write a song's chords section by
section, and it shows you which scales fit them, which chords could come next and how to play them on
the guitar.

It runs on 64-bit Linux as a standalone app and as a CLAP, VST3 or LV2 plugin. macOS and Windows
support is planned. You can download it from the
[releases page](https://github.com/Desidiosus/GuitarComposer/releases).

![The Chords view with a verse in C major, its repeat and the fretboard](.github/screenshot.png)

## What it does

- **Chords:** Type chord names or drag them in from the current scale. You can move, resize and copy
  them, and repeat part of a section with a different ending on the last pass.
- **Recording:** Play a MIDI keyboard or guitar, and see your chords as you play. Drag the ones you like
  into a section, or use them to find the scale.
- **Scales:** GuitarComposer finds the scales that fit your chords. Pick one to see its chords, and how
  each chord in your song fits it.
- **Ideas:** If you're stuck, ask for chords that could come next.
- **Fretboard:** Select a chord to see where to play it, and Ctrl+click a string to change its notes.
  You can set the tuning and the capo.
- **Chord shapes:** Edit a chord to try its other shapes one by one or see them all at once, or to swap
  it for another chord type.
- **Chord library:** Browse chord shapes and star the ones you can play. Your chords use those shapes
  first.
- **DAW:** Play your chords in time with the DAW, or drag a section into it as a MIDI clip. You can also
  drop in a MIDI file to get its chords.

It's still early, so expect things to change. Projects saved in one version may not open fully in the
next. The [changelog](CHANGELOG.md) lists what's new.

## Building

GuitarComposer is developed on Linux. You need:

- CMake 3.28 or newer
- A C++23 compiler, such as GCC 14 or newer
- Ninja (optional, but the commands below use it)
- Git, which CMake uses to fetch JUCE and the other dependencies

On Debian or Ubuntu, the plugin also needs these development packages:

```sh
sudo apt-get install ninja-build g++-14 libasound2-dev libjack-jackd2-dev \
  libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxi-dev libxinerama-dev libxrandr-dev libxrender-dev libglu1-mesa-dev mesa-common-dev
```

Configure, build and run the tests:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Pass `-DCMAKE_C_COMPILER=gcc-14 -DCMAKE_CXX_COMPILER=g++-14` when the default compiler is older.

The plugin builds land in `build/src/plugin/GuitarComposer_artefacts/`, and the VST3, LV2 and CLAP
plugins are also copied into `~/.vst3`, `~/.lv2` and `~/.clap` unless `GUITARCOMPOSER_COPY_PLUGINS` is
`OFF`.

Four options turn parts of the build off or on:

| Option | Default | Effect |
|---|---|---|
| `GUITARCOMPOSER_BUILD_PLUGIN` | `ON` | Builds the standalone app and the plugins. With `OFF`, only the engine is built and JUCE is not fetched. |
| `GUITARCOMPOSER_BUILD_TESTS` | `ON` | Builds the test suites. |
| `GUITARCOMPOSER_BUILD_LAB` | `OFF` | Adds the developer lab to the plugin as a Lab tab. |
| `GUITARCOMPOSER_COPY_PLUGINS` | `ON` | Copies the plugins into `~/.vst3`, `~/.lv2` and `~/.clap` after each build. |

An engine-only build is much faster when you are working on the theory code:

```sh
cmake -S . -B build-engine -G Ninja -DGUITARCOMPOSER_BUILD_PLUGIN=OFF
cmake --build build-engine
ctest --test-dir build-engine --output-on-failure
```

## Licence

GuitarComposer is licensed under the GNU General Public License v3.0 or later; see `LICENSE`.

The JUCE modules are licensed under the AGPLv3 (or a commercial JUCE licence), so builds of the app
and plugins are covered by the AGPLv3. The engine in `src/engine` does not use JUCE.

## Third-party material

### chords-db

`data/guitar/shapes.json` and `tests/fixtures/chords-db-guitar.json` are converted from
[chords-db](https://github.com/tabsy-gr/chords-db) at commit
`7a480f4d8019a2f8a98ea4ed3a070f6403e83e4c`, which is available under the MIT License:

```
Copyright (c) 2016 David Rubert and the tombatossals/chords-db contributors
Copyright (c) 2026 Tabsy contributors

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
associated documentation files (the "Software"), to deal in the Software without restriction,
including without limitation the rights to use, copy, modify, merge, publish, distribute,
sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or
substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT
OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

Only the shapes in standard tuning are used. Each one keeps its frets, fingers and barres, and its
chord quality is matched to one in `data/theory/chords.json`.

### music21

`tests/fixtures/chord_symbols.json`, `tests/fixtures/roman_numerals.json` and
`tests/fixtures/secondary_numerals.json` record how
[music21](https://github.com/cuthbertLab/music21) 10.5.0 (BSD 3-Clause License) reads chord
symbols and analyses chords as roman numerals, including secondary dominants. The tests check the
engine against them.

### Material Symbols

The icons in `data/icons` are from [Google Material Symbols](https://fonts.google.com/icons) and
are licensed under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0); see
`data/icons/LICENSE`.

### M PLUS 1p

The font files in `data/fonts` are subsets of [M PLUS 1p](https://mplusfonts.github.io/), in which
"…" is drawn as three full stops on the baseline. The font is licensed under the
[SIL Open Font License 1.1](https://openfontlicense.org); see `data/fonts/OFL.txt`.

### Build dependencies

CMake fetches these when it configures the project; none of them are stored in this repository.

| Project | Licence | Used for |
|---|---|---|
| [JUCE](https://github.com/juce-framework/JUCE) 9.0.7 | AGPLv3 or commercial | App and plugins, patched with `patches/juce-9.0.7-linux-external-drag.patch`, `patches/juce-9.0.7-linux-xwayland-resize.patch`, `patches/juce-9.0.7-linux-size-hints.patch` and `patches/juce-9.0.7-lv2-time-port.patch` |
| [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) at commit `3837f4a6`, with [CLAP](https://github.com/free-audio/clap) and [clap-helpers](https://github.com/free-audio/clap-helpers) | MIT | CLAP plugin |
| [nlohmann/json](https://github.com/nlohmann/json) 3.12.0 | MIT | Reading the data files |
| [Catch2](https://github.com/catchorg/Catch2) 3.16.0 | BSL-1.0 | Tests |

JUCE includes third-party libraries of its own, such as HarfBuzz and the VST3 SDK. Its
[list of dependencies](https://github.com/juce-framework/JUCE/blob/9.0.7/JUCE.spdx.json) has their
versions and licences.
