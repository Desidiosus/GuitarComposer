#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

sed -n 's/^project(GuitarComposer VERSION \([0-9.]*\).*/\1/p' "$(dirname "$0")/../CMakeLists.txt"
