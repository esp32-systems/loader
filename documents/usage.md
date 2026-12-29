# Using the launcher

When the board is switched on or reset, the system you ran last starts, after about three seconds. If there isn't one, the menu is shown.

## Getting the menu

| | |
| --- | --- |
| At power up | Hold Shift until the menu is there |
| While a system runs | Shift-Pause, or Ctrl-Alt-AltGr with Shift |

The system is stopped at once, as when the board is reset. Versions of the emulators from before 28th December 2026 don't have the second. With those, use Shift at power up.

## The systems

The first menu has the seven slots, and what is in them. The green one is the one that starts by itself.

| Key | |
| --- | --- |
| Up, Down | Choose one |
| A letter | Go to the next one that starts with it |
| Return | Run it. It is the one that starts from now on |
| Tab | Put something else in the slot |

## Putting one in a slot

The second menu has what can go in the slot. The red ones are on the SD card. The magenta ones aren't, but can be fetched from GitHub, which needs a network cable in the board.

| Key | |
| --- | --- |
| Up, Down, Page Up, Page Down | Choose one |
| A letter | Go to the next one that starts with it |
| Return | Put it in the slot, over what was there. A magenta one is fetched to the card first |
| Tab | Refresh : bring everything up to date, as below |
| Escape | Go back |

A magenta bar shows a file being fetched, and a yellow one shows it going into the slot.

**Refresh** does two things :

1. Any slot with an older version than the one on the SD card gets the card's. This needs no network.
2. It asks GitHub for the latest version of every system that is in a slot or on the card. Any that are older are fetched to the card, and put in the slots that had them. If the card already has the latest, it isn't fetched again.

It doesn't fetch systems you haven't got, or change one that is newer than GitHub's. With no network, it says so after the first part.

A gamepad works in both : the pad, A for Return, B for Escape, and Y for Tab.

## The SD card

The systems are in `/systems/binaries`, as `.bin` files. (`/systems/roms` has each one's ROMs.) What is fetched from GitHub is kept there, so it is only fetched once. You can also copy a release's `-board.bin` file there yourself, under any name that ends in `.bin` : the launcher looks inside it for which system and version it is. If there are several of one system, Refresh uses the newest. `/systems/binaries/selected.txt` has the number of the slot that starts. Every system uses the same card, and has its own folders on it.

Each time the board starts with the launcher, two directories are made on the card for every system in the list, if they aren't there : one for its games, such as `/acorn-atom`, and one for its ROMs, such as `/systems/roms/acorn-atom`. They have the system's name on GitHub.

The Lisp machine isn't in the list, as it is too big for a slot.

## Building it

It needs PlatformIO.

```
make -C source/loader compile     make source/loader/build/board/loader-board.bin
make -C source/loader upload      and put it on the board
```
