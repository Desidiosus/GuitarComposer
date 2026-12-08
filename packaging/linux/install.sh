#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu

cd "$(dirname "$0")"

install_into() {
    mkdir -p "$2"
    rm -rf "${2:?}/$1"
    cp -r "$1" "$2/"
    echo "Installed $2/$1"
}

install_into GuitarComposer.clap "$HOME/.clap"
install_into GuitarComposer.vst3 "$HOME/.vst3"
install_into GuitarComposer.lv2 "$HOME/.lv2"
install_into GuitarComposer "$HOME/.local/bin"
