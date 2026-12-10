#!/usr/bin/env python3
"""
Build and flash the Lily58 Pro keymap from keymap.json.

keymap.json holds the layers and can be edited online at
https://config.qmk.fm/#/mechboards/lily58/pro/LAYOUT

firmware/ holds the files of the QMK keymap folder (keymap.c with the encoder
map, rules.mk, and the keymap.json that selects the Helios converter). This
script regenerates the keymaps block of firmware/keymap.c from keymap.json,
copies firmware/ into the QMK checkout, then compiles and flashes both halves.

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


def find_braced_block(text, start_pos=0):
    """
    Find the first balanced {...} block starting at or after start_pos.

    Returns:
        (start_index, end_index) where end_index is exclusive.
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
                return start, i + 1

    raise ValueError("No matching closing brace found.")


def keymaps_block(text):
    """
    Return the {...} block of the keymaps declaration in a keymap.c text,
    as (start_index, end_index).
    """
    decl = text.find(MARKER)
    if decl == -1:
        raise ValueError("Could not find keymaps declaration.")
    return find_braced_block(text, decl)


def generate_block(keymap_json):
    """
    Convert keymap.json with `qmk json2c` and return its keymaps {...} block.
    """
    generated = subprocess.run(
        ["qmk", "json2c", str(keymap_json)],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    start, end = keymaps_block(generated)
    return generated[start:end]


def patch_c(c_file, content):
    """
    Replace the keymaps {...} block in an existing QMK keymap.c
    """
    text = c_file.read_text()
    start, end = keymaps_block(text)
    c_file.write_text(text[:start] + content + text[end:])


def install(src_dir, dst_dir):
    """
    Copy the keymap folder into the QMK checkout.
    """
    dst_dir.mkdir(parents=True, exist_ok=True)
    for f in src_dir.iterdir():
        shutil.copy2(f, dst_dir / f.name)


def flash():
    subprocess.run(["qmk", "flash", "-kb", KEYBOARD, "-km", USER], check=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__.strip().splitlines()[0])
    parser.add_argument(
        "--no-flash", action="store_true", help="only patch, install and compile"
    )
    args = parser.parse_args()

    patch_c(C_FILE, generate_block(KEYMAP))
    install(FIRMWARE, KEYMAP_DIR)

    if args.no_flash:
        subprocess.run(["qmk", "compile", "-kb", KEYBOARD, "-km", USER], check=True)
        print("Compiled, not flashed.")
    else:
        flash()
        input("Flashed! Plug in the other half and press enter to continue...")
        flash()
        print("Done!")
