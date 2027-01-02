# Changes

## Version 1.13

- The Powertran Cortex is in the list.

## Version 1.12

- **The launcher can replace itself.** Refresh does it, from GitHub or from `loader-board.bin` on the card. To go from 1.11 to this one, put it in a slot and run it, or use USB. `usage.md` has more.
- Refresh changes each version in the list as soon as it has been fetched, not all of them at the end.
- The Commodore PET is in the list.

## Version 1.11

- The launcher's own version is under its name in the menu.
- An empty slot isn't marked as the one that starts by itself. It was if the board's flash had been erased, as the SD card remembers the slot.

## Version 1.10

- **New menus**, which look like the MEGA65's. 1 to 7 runs a slot, and Ctrl with 1 to 7 changes what is in it. The arrows, Return and Tab work as they did.

## Version 1.9

- **Each system's directory on the card is in `/software`**, as the new version of each looks there : `/software/nes`, not `/nes`. The launcher makes them. Move your games and disks into them. The ROMs stay in `/systems/roms`.

## Version 1.8

- The Emerson Arcadia 2001 is in the list.

## Version 1.7

- The Bally Astrocade and the Magnavox Odyssey 2 are in the list.

## Version 1.6

- The VideoBrain, the RCA Studio II and III, and the Fairchild Channel F are in the list.

## Version 1.5

- The Foenix F256 and the Tandy MC-10 are in the list.

## Version 1.4

- The Interact Family Computer is in the list.

## Version 1.3

- The Commodore 900 and the Sinclair ZX81 are in the list.

## Version 1.2

- Every system's directories are made on the card when the board starts, and not only when it is put in a slot. So ROMs and games can be put there first.
- The Commodore 64, the Macintosh LC and the Spectrum are in the list.

## Version 1.1

- The MicroBee and the Vectrex are in the list.
- The systems' files are in `/systems/binaries` on the card, not `/systems`.
- When a system is put in a slot, its directories are made on the card if they aren't there : one for its games, and one in `/systems/roms`.
- The launcher can be installed from a web page : `install.md`.

## Version 1.0

The first version. Seven slots, a menu of them and one of what can go in them, and fetching from GitHub.
