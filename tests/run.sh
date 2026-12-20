#!/bin/sh
# Compiles firmware/life.c for this PC against stand-ins for QMK and checks its
# behaviour. Needs a C compiler and the QMK checkout (for the screen font).
set -e
cd "$(dirname "$0")"
QMK_HOME="${QMK_HOME:-$HOME/qmk_firmware}"

binary="$(mktemp)"
trap 'rm -f "$binary"' EXIT

# -funsigned-char matches the keyboard's ARM processor.
cc -std=gnu11 -Wall -Wno-unused-function -funsigned-char \
    -Istubs -I"$QMK_HOME/drivers/oled" -o "$binary" test_life.c
"$binary"
