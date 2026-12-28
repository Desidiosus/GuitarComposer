#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <build folder> <licences folder>" >&2
    exit 1
fi

data="$(dirname "$0")/../data"
juce="$1/_deps/juce-src"
clap_juce_extensions="$1/_deps/clap_juce_extensions-src"
nlohmann_json="$1/_deps/nlohmann_json-src"
licences="$2"

mkdir -p "$licences"/{JUCE,clap-juce-extensions,clap,clap-helpers,nlohmann-json}

cp "$data/fonts/OFL.txt" "$licences/M-PLUS-1p-OFL.txt"
cp "$data/icons/LICENSE" "$licences/Material-Symbols-LICENSE.txt"
cp "$data/guitar/chords-db-LICENSE.txt" "$licences/"
cp "$clap_juce_extensions/LICENSE.md" "$licences/clap-juce-extensions/"
cp "$clap_juce_extensions/clap-libs/clap/LICENSE" "$licences/clap/"
cp "$clap_juce_extensions/clap-libs/clap-helpers/LICENSE" "$licences/clap-helpers/"
cp "$nlohmann_json/LICENSE.MIT" "$licences/nlohmann-json/"

# JUCE's own licence file only links to the AGPLv3.
cp "$juce/modules/juce_gui_extra/native/typescript/webview-interop/LICENSE-AGPL.md" "$licences/AGPL-3.0.md"

# The licences of FreeType and the JPEG library are in files that the name search doesn't find.
(
    cd "$juce"
    find modules -type f \( -iname '*licen[cs]e*' -o -iname 'copying*' \) -print0 |
        tar -cf - --null -T - LICENSE.md \
            modules/juce_graphics/drawables/lunasvg/plutovg/source/FTL.TXT \
            modules/juce_graphics/image_formats/jpglib/README
) | tar -xf - -C "$licences/JUCE"
