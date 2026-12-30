# v2.2.9

- Building: `-DI2S=OFF` together with `-DI2S_CS4334=OFF` in a new build folder makes a PWM build. It made an I2S one: the folder was taken for one from before v2.2.7, and I2S was put back to its default. The firmware is that of v2.2.8

# v2.2.8

- The order to copy the launcher and the message of its failure take no room on the core 0 stack under the file browser any more: they were inlined into `main()` and `filebrowser()` and stayed in their frames (pico-wonderswan overflowed its stack this way). The firmware is otherwise that of v2.2.7

# v2.2.7

- Murmulator 2.0, PWM sound: it is at GP10 and GP11. It was at GP8 and GP9, not at the audio output, and GP8 is the chip select of the PSRAM
- Murmulator 2.0, TV and TV-SOFT: the picture is at the pins of the video connector (from GP12), as with HDMI and VGA. It was at the pins of Murmulator 1.x (from GP6), which are the SD card and the sound here. The launcher inside the firmware has the same fix
- pico-launcher 93d0eb8
- Building: HDMI and I2S are the defaults, and `-DVGA=ON`, `-DI2S=OFF` and the others act (before, `set(... ON)` in `CMakeLists.txt` was stronger). Two video outputs at once are an error

# v2.2.6

- Master System: the 224-line mode of the VDP (Master System 2), for the Codemasters games: Micro Machines, and by its rules Fantastic Dizzy, Cosmic Spacehead and others. The picture was one colour
- Master System: the picture is no longer blank when a game clears bit 0 of VDP register 2

# v2.2.5

- No more short stripes flashing at the left and right edges of the picture (Battlemaniacs): a line is shown when it is complete. The video output could show a line before its edge columns were blanked (by the game or by Overscan) or before its sprites were drawn

# v2.2.4

- Master System: "TV system: AUTO" is 50 Hz also for the files with only Europe in the region of their name: `(Europe)`, `(Europe, Brazil)`, `(E)`; `(USA, Europe)` stays at 60 Hz

# v2.2.3

- Master System: 50 Hz. "TV system" in the menu: AUTO (50 Hz for the games made for PAL consoles, by the game list of Genesis Plus GX: Battlemaniacs, Sonic 2, The Addams Family and others), 60 Hz or 50 Hz. All games ran at 60 Hz, a PAL one is 1.2 times too fast there
- Save states do not depend on the build any more: the files had pointers of the firmware that wrote them, another build could hang or crash after loading. The states of older versions are still read
- "Load state" and "Save state" tell when they fail; a damaged file is refused before the running game is touched
- Master System: a game's write to the ROM no longer puts a wrong pixel into the top of the picture
- Master System: double-size sprites have their lower half
- Master System: the border around the picture has the backdrop colour of the VDP, as on the console (it had colour 0 of the palette: Castle of Illusion looked shifted to the right, with a black strip at the left of a coloured border)
- Menu: Overscan ON / OFF hides the 8 pixels at the left and at the right of the Master System picture (wrong tiles there while scrolling)
- Menu: the Clocks line shows the current CPU and flash speed
- Demo: the games no longer hang at the third or fourth cartridge started without a reset (the tile cache kept the tiles of the previous games as used, until none was free; in the browser too); the sound buffers are allocated once, not for every cartridge
- Demo / REC text: white on black below the game's picture (it was over the bottom of the picture, in two colours of the game)
- Menu: Palette, "Link palette to game" and "Unlink all sticky game palettes" are grey while there is no CUSTOM palette (F7, or F6 and F8, make one) or no linked one
- Game Gear backplane: the built-in "Black" skin is a photo of the console (it was a plain drawing)
- TV: the picture is centred (it was at the left, with remains of the text screen at its right)

# v2.2.2

- The launcher is no longer written to the top flash when the emulator starts: it stays inside the firmware and is copied there only to flash another `.uf2` chosen in the browser (as pico-nes; pico-launcher ce9395a)
- The top flash is checked first: Murmulator OS / MOS2 is kept, unknown data is overwritten only after a "Yes"
- "Return to launcher" only when a launcher started the firmware (a `/.firmware` left on the card is ignored after flashing by BOOTSEL)
- ROMs in flash: the size of the chip is read from its JEDEC ID and the last 260 KB are never written (before: counted from 16 MB once the launcher was embedded)

# v2.2.1

The same as v2.1.7 and v2.1.8, which came after v2.2.0.

- Game Gear backplane on RP2350 with HDMI, VGA and TV-SOFT: a picture of the handheld around the 1:1 window. A `.gbbp` file selected in the browser replaces the built-in one; menu: GG backplane, GG skin
- The battery RAM of the cartridges is kept in `/.config/sms/<cartridge>.sav`
- The Codemasters mapper, with the cartridge RAM of Ernie Els Golf, and the Game Gear images of Master System games, which run in the SMS mode: both by the CRC32 of the image, from the game list of Genesis Plus GX
- Master System: START is PAUSE
- Exact palettes of the Game Gear and the Master System
- The Game Gear window, 1:1 and 2x, on TFT and TV too
- TFT: the picture of the Master System no longer hangs
- TV: no wrong rows and dots below the picture
- TV-SOFT on RP2040: the lines are made in time, none is shown twice
- RP2040: the firmware carries the launcher as on RP2350
- Building: the current pico-launcher is taken at configure (`LAUNCHER_FOLLOW_MAIN`); one place for the version

# v2.2.0

- The file browser and the SD card, keyboard and gamepad drivers of pico-launcher: NES / SNES gamepads on both ports of the console, USB keyboards and gamepads, I2C joysticks
- RP2350: the firmware carries the launcher; a `.uf2` chosen in the browser is flashed by it
- The menu in the order of murmHandheld
- Recording and playing of the input, also across save states; Demo: the games of a folder one after another, with their name and the time left
- Clocks in the menu instead of Overclocking: CPU, voltage and flash speed, applied at once
- Palettes: a random CUSTOM one, linked to a game with F7 or F8
- Quick save and load: START + DOWN / UP; 8 slots with Ctrl / Alt + F1..F8; F10: game, browser, settings
- The LED shows the SD card and the writes to the flash
- The files of the emulator are in `/.config/sms/`; the states and settings of older versions are still read

# v2.1.6

- HDMI: the Game Gear window does not show a part of the next line at its right
- The name and the type of the cartridge in flash are kept with it, so that it starts after a power-off too
- A cartridge that cannot be read or does not fit is refused, and the old one is not started half overwritten

# v2.1.5

- Menu, VGA: "Flash line" and "Flash frame" (by grzybsonssg)
- HDMI: no wrong start of the picture after the clocks are changed
- The start is at 252 MHz
- Pico SDK 2.2.0

# v2.1.3

- Murmulator 2.0 is supported
- The volume is lower, without overload

# v2.1.2

- A new engine: SMS Plus instead of TotalSMS
- Save and load of the state
- RP2350
- Game Gear picture at 2x
- TV and TV-SOFT outputs
- SELECT + UP / DOWN moves the picture
- Swap AB is saved
- Pico SDK 2.1.1

# v2.0.0
- VGA / HDMI / TFT / TV Out composite outputs added
- Filebrowser reworked
- Ability to overclock from ingame menu
- Swap AB keys in menu
- Huge speedup
- I2S sound available

# v1.1.0

PS2 keyboard support

# v1.0.1

Sound enabled. Really usable only near to maximum overclock.
Release with different overclocking profiles. 

# v1.0.0

Massive speedup without frameskip

# v0.2.2

Global button swap

# v0.2.1

Sega GameGear buttons swap

# v0.2.0

Sega GameGear support

# v0.1.2

Double keypress in menu fix

# v0.1.1

Fast load previous rom after reboot, prevents PICO flash wearoff also

# v0.1.0

Stable enough

# v0.0.1

Acceptable FPS with frameskip=1