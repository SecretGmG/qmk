# Lily58 Pro keymap

QMK keymap for the Mechboards Lily58 Pro (Helios controller). The host must use
**US International with dead keys**: accents are typed as `'` then `e` for é,
and a bare `'` `"` `` ` `` `~` `^` needs a following Space. AltGr+5 gives €.

Every key does one thing per layer; there are no tap-hold keys.
L1 + G enters a [gaming mode](#gaming-mode-l1--g).

## Base

```
Esc  1 2 3 4 5          6 7 8 9 0  AltGr
Tab  Q W E R T          Y U I O P  '
Shft A S D F G          H J K L ;  Shft
Ctrl Z X C V B F13  F14 N M , . /  Ctrl
     GUI Alt L1 Spc     Ent L2 Bsp Del
```

F13 and F14 are bound on the host (terminal, settings).

## L1 — mnemonic (hold left thumb)

The letter names the symbol.

```
F12  F1  F2  F3  F4  F5         F6  F7  F8  F9  F10  F11
 ▽   ·   ~   =   ·   `          ·   _   |   ·   ^    ▽
 ▽   @   $   ·   ?   Game       #   Esc Ins Cap PrSc ▽
 ▽   ·   *   %   ·   !          &   -   +   Alt ·    ▽
```

| Key | Gives | Read it as |
|---|---|---|
| number N | F-N | F12 and F11 on the two corners |
| W | `~` | **W**ave |
| E | `=` | **E**quals |
| T | `` ` `` | back**T**ick |
| U | `_` | **U**nderscore |
| I | `\|` | looks like an **I** |
| P | `^` | **P**ower |
| A | `@` | **A**t |
| S | `$` | looks like an **S** |
| F | `?` | **F**ragezeichen |
| G | gaming mode | **G**aming |
| H | `#` | **H**ash |
| X | `*` | times, **×** |
| C | `%` | per**C**ent |
| B | `!` | **B**ang |
| N | `&` | a**N**d |
| M | `-` | **M**inus |
| , | `+` | sits next to minus |
| J | Esc | strongest home-row finger, used constantly |
| K | Insert | below **I** |
| L | Caps Lock | **L**ock |
| ; | Print Screen | below **P** |
| . | Alt | for Alt+F-keys, since Alt and L1 share the left thumb |

`-` and `_` exist only on this layer.

## L2 — structural (hold right thumb)

The column is the meaning.

```
Left hand: pairs                 Right hand: directions
                                  ←     ↓     ↑     →               Prev  Next
 /   <   [   (   {    open       Home  PgDn  PgUp  End     far      Bri+  Vol+
 \   >   ]   )   }    close      ←     ↓     ↑     →       step     Bri-  Vol-
                                 Wh←   Wh↓   Wh↑   Wh→     scroll   Play  Mute
```

- **Left:** each column is one pair, opener on the home row and closer below.
- **Right:** each column is one direction (H J K L); the row sets the scale.
- The number row and modifiers pass through.

## L3 — mouse (hold both thumbs)

```
 ·    ·     ·     ·     ·     ·           ·    ·    ·    ·    ·   Boot
 ·    ·     ·     ·     ·     ·           ·    ·    ·    ·    ·   ·
Shft  Back  Right Mid   Left  Fwd         M←   M↓   M↑   M→   ·   Shft
Ctrl  ·     ·     ·     ·     ·           Wh←  Wh↓  Wh↑  Wh→  ·   Ctrl
```

Buttons are on the left hand so the right hand can move while dragging. `Boot`
puts that half into the bootloader.

## Gaming mode (L1 + G)

A persistent layer that frees the left hand's non-letter keys for games. Only
three keys change; everything else is the base layer.

| Key | Becomes | Why |
|---|---|---|
| L1 (left thumb) | M | a bindable letter instead of a layer key |
| GUI | I | a bindable letter, and no accidental Windows key |
| F13 | Del | |

Pressing **any key on the right half** leaves the mode, and that key still does
its normal job: Enter opens chat and typing works at once. Re-enter with L1 + G,
left hand only. L1 itself is unreachable while the mode is on.

The exit rule is the one piece of hand-written code, at the bottom of
`firmware/keymap.c`.

## Files

- `keymap.json` — the layers; the source of truth. Editable at
  <https://config.qmk.fm/#/mechboards/lily58/pro/LAYOUT>.
- `firmware/` — the QMK keymap folder: `keymap.c` (its keymaps block is
  generated, the rest is hand-written), `rules.mk`, and the `keymap.json` that selects the Helios converter.
- `patch.py` — regenerates `firmware/keymap.c` from `keymap.json`, copies
  `firmware/` into the QMK checkout, then compiles and flashes.

## Build and flash

Needs the `qmk` CLI and a QMK checkout at `~/qmk_firmware` (override with
`QMK_HOME`).

```sh
python3 patch.py             # flash one half, press Enter, flash the other
python3 patch.py --no-flash  # compile only
```
