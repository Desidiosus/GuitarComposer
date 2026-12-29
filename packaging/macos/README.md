# GuitarComposer

Open-source songwriting tool and plugin. It runs as a standalone app and as CLAP and VST3 plugins, on
Macs with Apple Silicon and macOS 26 or newer.

## Installing

The builds are signed ad hoc and not notarized by Apple, so macOS blocks them when they are downloaded
with a browser. `install.sh` removes the download mark (`com.apple.quarantine`) from the copies it
installs, which lets them open without Apple's check.

To install, open Terminal, type `sh` and a space, drag `install.sh` into the window and press Return.
It copies the plugins into the `CLAP` and `VST3` folders in `~/Library/Audio/Plug-Ins`, and the
standalone app into `~/Applications`. It replaces a version installed earlier.

If you copy a plugin yourself, remove the mark with `xattr`, for example:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/GuitarComposer.vst3
```

## Licence

GuitarComposer is licensed under the GNU General Public License v3.0 or later; see `LICENSE`. The
builds use JUCE and are covered by the AGPLv3; see `licences/AGPL-3.0.md`. The licence texts of all
third-party code, fonts and icons are in `licences`.

This software is based in part on the work of the Independent JPEG Group. It is also based in part
on the work of the FreeType Team (https://freetype.org).

The source code is at https://github.com/Desidiosus/GuitarComposer.
