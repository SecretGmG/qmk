#!/usr/bin/env python3
"""
Build and flash the Lily58 Pro keymap from keymap.json.

keymap.json holds the layers and can be edited online at
https://config.qmk.fm/#/mechboards/lily58/pro/LAYOUT

firmware/ holds the files of the QMK keymap folder. This script generates
firmware/keymap.c from keymap.json, copies firmware/ into the QMK checkout,
then compiles and flashes both halves.

Usage: patch.py [--no-flash]
"""

import argparse
import os
import shutil
import subprocess
from pathlib import Path

KEYBOARD = "mechboards/lily58/pro"
USER = "secretgmg"

REPO = Path(__file__).resolve().parent
KEYMAP = REPO / "keymap.json"
FIRMWARE = REPO / "firmware"
C_FILE = FIRMWARE / "keymap.c"

QMK_HOME = Path(os.environ.get("QMK_HOME", Path.home() / "qmk_firmware"))
KEYMAP_DIR = QMK_HOME / "keyboards" / KEYBOARD / "keymaps" / USER

MARKER = "const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = "

C_TEMPLATE = """\
// Generated from keymap.json by patch.py. Do not edit; hand-written code
// lives in custom.c.
#include QMK_KEYBOARD_H

// clang-format off
{marker}{block};
// clang-format on
"""


def find_braced_block(text, start_pos=0):
    """
    Return the first balanced {...} block starting at or after start_pos.
    """
    start = text.find("{", start_pos)
    if start == -1:
        raise ValueError("No opening brace found.")

    depth = 0
    for i in range(start, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start : i + 1]

    raise ValueError("No matching closing brace found.")


def generate_c(keymap_json):
    """
    Convert keymap.json with `qmk json2c` and return the text of keymap.c.

    Only the keymaps {...} block of the json2c output is kept: the rest of it
    is meant for a keymap folder without a keymap.json of its own.
    """
    generated = subprocess.run(
        ["qmk", "json2c", str(keymap_json)],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    decl = generated.find(MARKER)
    if decl == -1:
        raise ValueError("Could not find keymaps declaration.")
    return C_TEMPLATE.format(marker=MARKER, block=find_braced_block(generated, decl))


def install(src_dir, dst_dir):
    """
    Make the keymap folder in the QMK checkout a copy of src_dir.
    """
    if dst_dir.exists():
        shutil.rmtree(dst_dir)
    shutil.copytree(src_dir, dst_dir)


def flash():
    subprocess.run(["qmk", "flash", "-kb", KEYBOARD, "-km", USER], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__.strip().splitlines()[0])
    parser.add_argument(
        "--no-flash", action="store_true", help="only generate, install and compile"
    )
    args = parser.parse_args()

    C_FILE.write_text(generate_c(KEYMAP))
    install(FIRMWARE, KEYMAP_DIR)

    if args.no_flash:
        subprocess.run(["qmk", "compile", "-kb", KEYBOARD, "-km", USER], check=True)
        print("Compiled, not flashed.")
    else:
        flash()
        input("Flashed! Plug in the other half and press enter to continue...")
        flash()
        print("Done!")
