#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

cd "$(dirname "$0")"

# The builds are not notarized, so macOS blocks them while they are marked as downloaded.
install_into() {
    mkdir -p "$2"
    rm -rf "${2:?}/$1"
    cp -R "$1" "$2/"
    xattr -dr com.apple.quarantine "$2/$1"
    echo "Installed $2/$1"
}

plugins="$HOME/Library/Audio/Plug-Ins"
install_into GuitarComposer.clap "$plugins/CLAP"
install_into GuitarComposer.vst3 "$plugins/VST3"
install_into GuitarComposer.app "$HOME/Applications"
