#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

if [[ $# -lt 3 ]]; then
    echo "Usage: $0 <build folder> <platform> <architecture> [<artefact>...]" >&2
    exit 1
fi

packaging="$(dirname "$0")"
build="$1"
platform="$2"
architecture="$3"
artefacts=(CLAP/GuitarComposer.clap VST3/GuitarComposer.vst3 "${@:4}")

version="$("$packaging/project-version.sh")"
package="dist/GuitarComposer-$version-$platform-$architecture"
mkdir -p "$package"

for artefact in "${artefacts[@]}"; do
    cp -R "$build/src/plugin/GuitarComposer_artefacts/Release/$artefact" "$package/"
done

cp "$packaging/../LICENSE" "$packaging/$platform"/* "$package/"
"$packaging/collect-licences.sh" "$build" "$package/licences"

echo "$package"
