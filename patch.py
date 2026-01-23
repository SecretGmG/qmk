import subprocess

"""
Patch a QMK keymap.c file with a generated keymap from a JSON file, compile, and flash it.
The JSON file can be edited online using https://config.qmk.fm/#/mechboards/lily58/pro/LAYOUT
"""


KEYMAP = "keymap.json"
OUT = "__temp_keymap.c"
MARKER = "const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = "
C_FILE = "/home/cedricsigrist/qmk_firmware/qmk_firmware/keyboards/mechboards/lily58/pro/keymaps/secretgmg/keymap.c"

KEYBOARD = "mechboards/lily58/pro"
USER = "secretgmg"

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


def get_dict(out):
    """
    Extract the top-level braced block from the generated keymap.c
    """
    with open(out, "r") as f:
        text = f.read()

    start, end = find_braced_block(text)
    return text[start:end]


def patch_c(c_file, content):
    """
    Replace the keymaps {...}; block in an existing QMK keymap.c
    """
    with open(c_file, "r") as f:
        text = f.read()

    marker = MARKER
    decl = text.find(marker)
    if decl == -1:
        raise ValueError("Could not find keymaps declaration.")

    start, end = find_braced_block(text, decl)

    new_text = text[:start] + content + text[end:]

    with open(c_file, "w") as f:
        f.write(new_text)


if __name__ == "__main__":
    subprocess.run(
        ["qmk", "json2c", "-o", OUT, KEYMAP],
        check=True
    )
    content = get_dict(OUT)
    subprocess.run(
        ["rm", OUT],
        check=True
    )
    patch_c(C_FILE, content)
    subprocess.run(
        ["qmk", "compile"],
        check=True 
    )
    subprocess.run(
        ["qmk", "flash", "-kb", KEYBOARD, "-km", USER, "-e", "CONVERT_TO=helios"],
        check=True
    )
    print("Flashed! plug the other half and press enter to continue...")
    subprocess.run(
        ["qmk", "flash", "-kb", KEYBOARD, "-km", USER, "-e", "CONVERT_TO=helios"],
        check=True
    )
    print("Done!")