# Raspberry Pi Pico Sega Master System for MURMULATOR devboard

[MURMULATOR](https://github.com/AlexEkb4ever/MURMULATOR_classical_scheme) devboard 
Murmulator devboard have MicroSD card slot, PS/2 keyboard input and VGA output

Based on SMS Plus (`src/smsplus`); the versions before v2.1.2 on
TotalSMS https://github.com/ITotalJustice/TotalSMS

# pico-launcher

The file browser and the SD, keyboard and gamepad services come from the
`launcher` submodule (pico-launcher Common), as in the Game Boy, WonderSwan,
Gamate, Supervision and NES emulators. Initialize it before building:

```
git submodule update --init launcher
```

Configure then checks out the current pico-launcher `main` in `launcher/`
(CMake option `LAUNCHER_FOLLOW_MAIN`, ON by default), so a launcher change
needs no new submodule revision here. Without network or with local changes
in `launcher/` the build uses what is checked out; `-DLAUNCHER_FOLLOW_MAIN=OFF`
builds the recorded revision (release builds).

A `.uf2` chosen in the browser is flashed by the launcher. When the launcher
started this firmware, it gets control at once. Otherwise (SMS flashed by
BOOTSEL) the copy of the launcher inside this firmware is used: every build
for RP2040 and RP2350 carries one for its board and video. It stays in the
lower flash; only when a `.uf2` is chosen is it copied to the top 256 KB,
where it flashes the `.uf2`. Starting SMS writes nothing there (as pico-nes).

What is already in the top flash is found first:

| Top flash | What happens |
| --- | --- |
| empty | the launcher is copied |
| the launcher | it is updated if it differs |
| Murmulator OS / MOS2 | it is kept; run the `.uf2` from the OS or by BOOTSEL |
| something else | SMS asks; without a "Yes" nothing is written |

"Return to launcher" is offered only when a launcher started this firmware.

A cartridge in flash never reaches the last 260 KB of the chip (the launcher
or Murmulator OS and the sector below it): the size of the chip is read from
its JEDEC ID, an unknown one counts as 2 MB.

# Builds

A release has a file for every line of this table and every video and sound
output in it: `<prefix>-sms-252-<video>-<sound>-<version>.uf2`.

| Prefix | Board | Chip | Video | Sound |
|---|---|---|---|---|
| `m1p1` | Murmulator 1.x | RP2040 | HDMI, VGA, TV, TV-SOFT, TFT-ST7789, TFT-ILI9341 | I2S, PWM |
| `m1p2` | Murmulator 1.x | RP2350 | the same | I2S, PWM |
| `m2p1` | Murmulator 2.0 | RP2040 | the same | I2S, PWM |
| `m2p2` | Murmulator 2.0 | RP2350 | the same | I2S, PWM |

- I2S: a TDA1387. PWM: no DAC.
- `252` is the clock at the start, in MHz.
- One build is chosen by options of CMake:
  - `-DPICO_BOARD=murmulator` or `murmulator2` (default);
  - `-DPICO_PLATFORM=rp2040` or `rp2350` (default);
  - `-DHDMI=ON` (default), `-DVGA=ON`, `-DTV=ON`, `-DSOFTTV=ON`, `-DTFT=ON`
    (ST7789) or `-DILI9341=ON`;
  - `-DI2S=ON` (default) or `-DI2S=OFF` for PWM.
- Releases use the recorded launcher revision (`-DLAUNCHER_FOLLOW_MAIN=OFF`).
- The version is set once, `PICO_SMS_VERSION` in `CMakeLists.txt`.

# TODO

- The file browser looks at the gamepad about every 100 ms, at the keyboard
  every 1 ms (the loop of 99 `sleep_ms(1)` in `launcher/src/main.cpp`): a
  shorter press of a gamepad button can be lost. To be done in pico-launcher.

# Controls

NES/Dendy/SNES gamepads (two ports: SMS controller ports 1 and 2), USB
gamepads (XInput, DualShock 4 / DualSense, HID pads) and the murmulator I2C
joysticks on the NES connector are read by Common.

| Gamepad / keyboard | Action |
|---|---|
| D-pad, arrows, W A S D, NumPad | D-pad |
| A / B, Z O / X P | Buttons 1 / 2 (Swap AB in the menu) |
| START, Enter | START (Game Gear); PAUSE on release (Master System) |
| START + SELECT, Enter + Backspace | Menu |
| SELECT + UP / DOWN | Move the picture up / down |
| START + DOWN / START + UP | Quick save / load (current slot) |
| Ctrl + F1..F8 / Alt + F1..F8 | Save / load slot 1..8 |
| F6 | A random palette on the fly (shown only) |
| F7 | A random CUSTOM palette, linked to the game |
| F8 | Link the palette on screen to the game |
| F9 | The console's colours |
| F10 | Game -> browser -> settings -> game |
| Ctrl + Home | Restart with the firmware's clocks (also: SELECT held at power-on) |
| Ctrl + Alt + Del | Reboot |

## File browser (pico-launcher Common)

| Key / button | Action |
|---|---|
| Enter / START | Open folder / run cartridge (`.sms`, `.gg`) |
| R / P | Record / play the input of the cartridge under the cursor |
| SELECT / Backspace / Esc | Back to the previous cartridge |
| Pad B / X | Demo of this folder |
| F10 / START + SELECT | Settings |
| F1 | Help (more keys) |

## Menu (the murmHandheld order)
Return to game, Save state, Load state, Reset to ROM select, Start recording
game, Play recording game, Demo time / name OSD / timer OSD, Start Demo, the
settings (Swap AB, GG 2x, GG backplane and GG skin on RP2350, VGA flash
line/frame, Overscan, TV system, Palette, Link palette to game, Clocks with the current
CPU and flash speed), Unlink all sticky game palettes, Hard Reset (Return to
launcher when the launcher started this firmware) last.
"Overscan: ON" hides the 8 pixels at the left and at the right of the Master
System picture, where some games leave wrong tiles while they scroll. OFF by
default. The Game Gear window is not changed.
"TV system" is the Master System's: AUTO runs the games made for PAL consoles
at 50 Hz and the others at 60 Hz. They are known by their CRC32 or by the file
name: `(Europe)`, `(Europe, Brazil)` or `(E)`, but not `(USA, Europe)`. A
changed or translated image without such a name needs "50 Hz". Items that need a
running cartridge are grey without it. From the browser, Start / Play
recording use the cartridge under the cursor.

## Palette
Original (the console's colours) or CUSTOM: the colours with their hue
turned and their saturation scaled, brightness kept. A palette linked to a
game (F7, F8, "Link palette to game") is in `/.config/sms/<game>.ini` and is
used for that game only; the settings keep their own. "Unlink all sticky
game palettes" moves the `.ini` files to `/.config/sms/unlinked/`. There is no
CUSTOM palette until F7, or F6 and then F8, make one: the menu items are grey
till then.

## Cartridges
`.sms` and `.gg` images. Cartridge facts the image does not carry are taken
by its CRC32 from the game list of Genesis Plus GX: the Codemasters mapper
(Micro Machines 1 and 2, Cosmic Spacehead, Dropzone, Fantastic Dizzy, Pete
Sampras Tennis, Ernie Els Golf with its cartridge RAM and others) and the
Game Gear images of Master System games, which the Game Gear runs in its SMS
mode (SMS palette and 256x192 picture, START is PAUSE), and the games that
need the 50 Hz of a PAL console. The Codemasters games of the Master System
switch the picture to 224 lines (256x224 instead of 256x192). The battery RAM of a
cartridge is kept in `/.config/sms/<cartridge>.sav`: written once the game
changed it, when the menu or the browser opens and every 5 seconds (not
during the Demo or a replay). The Game Gear window (1:1 or "GG 2x") is
shown on HDMI, VGA, TV, TV-SOFT and TFT.

## Game Gear backplane (RP2350)
On RP2350 builds with HDMI, VGA or TV-SOFT a picture of a handheld is drawn
around the 1:1 Game Gear window ("GG backplane: ON", "GG 2x: NO"; RP2040 has
no RAM for its cells). The files are the backplanes of pico-gameboy (`.gbbp`,
their 2x part; the window is 160x144 cells at 48 from the top, centred):
`tools/make_gbbp.py` makes one from any picture, see the pico-gameboy tools
README. The built-in one (`sd-card/SMS/gg-black.gbbp`, packed into the
firmware at build time with Python 3) is a photo of a black Game Gear Micro,
fitted to the window by `tools/make_gg_backplane.py`: its proportions are
kept, what the 4:3 screen of the photo is wider than the window is cut out of
the middle of the body. A `.gbbp` selected in the browser is copied to
`/.config/sms/backplane.gbbp` and becomes "GG skin: CUSTOM"; delete that file
to have the built-in one only. SELECT + UP / DOWN does not move the window
while the backplane is on.

## Files
Everything of the emulator is in `/.config/sms/` on the SD card: save
states (`<cartridge>.save`, `<cartridge>_<slot>.save`), the battery RAM of
the cartridges (`<cartridge>.sav`), the settings
(`<platform>/<video>/emulator.cfg`, with `clocks.cfg`), the installed
backplane (`backplane.gbbp`), the game palettes and
the recordings (`replay/<cartridge>.smr`). States and settings of older
versions (`\SMS\*.save`, `\SMS\emulator.cfg`) are still read. A save state
does not depend on the build (`src/smsplus/state.h`), from v2.2.3 on; older
firmware cannot read it.

## Recording and Demo
A recording is the input of both pads and START from the cartridge's reset;
it is played with the TV system it was recorded with.
A save state keeps the movie position: loading it during recording
continues the movie from there. Demo plays the cartridges of a folder one
after another for the "Demo time", with the name and the time left below the
picture (the time of a recording is there too).

## Clocks
Menu -> Clocks: CPU clock, voltage (RP2350) and flash speed, applied at once
and saved when they work (replaces the former Overclocking item). The default
is 252 MHz.

## Activity LED
The built-in LED is on only while the SD card is accessed or the flash is
erased/programmed; reads through XIP leave it off.
