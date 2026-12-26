# Unreleased

- The launcher is no longer written to the top flash when the emulator starts: it stays inside the firmware and is copied there only to flash another `.uf2` chosen in the browser (as pico-nes; pico-launcher ce9395a)
- The top flash is checked first: Murmulator OS / MOS2 is kept, unknown data is overwritten only after a "Yes"
- "Return to launcher" only when a launcher started the firmware (a `/.firmware` left on the card is ignored after flashing by BOOTSEL)
- ROMs in flash: the size of the chip is read from its JEDEC ID and the last 260 KB are never written (before: counted from 16 MB once the launcher was embedded)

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