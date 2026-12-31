# GuitarComposer

Open-source songwriting tool and plugin. It runs as a standalone app and as CLAP and VST3 plugins, on
64-bit Windows. The Windows build is untested: the automated tests pass, but nobody has tried it in a
DAW yet.

## Installing

Extract the zip and copy the plugins into these folders. Create a folder if it doesn't exist. Windows
asks for administrator permission.

- `GuitarComposer.clap` into `C:\Program Files\Common Files\CLAP`
- `GuitarComposer.vst3` into `C:\Program Files\Common Files\VST3`

The standalone app, `GuitarComposer.exe`, runs from any folder. It isn't signed, so Windows can show
"Windows protected your PC" when you open it. Choose **More info** and then **Run anyway**.

## Licence

GuitarComposer is licensed under the GNU General Public License v3.0 or later; see `LICENSE`. The
builds use JUCE and are covered by the AGPLv3; see `licences/AGPL-3.0.md`. The licence texts of all
third-party code, fonts and icons are in `licences`.

This software is based in part on the work of the Independent JPEG Group. It is also based in part
on the work of the FreeType Team (https://freetype.org).

The source code is at https://github.com/Desidiosus/GuitarComposer.
