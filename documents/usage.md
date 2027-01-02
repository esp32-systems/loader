# Using the launcher

When the board is switched on or reset, the system you ran last starts, after about three seconds. If there isn't one, the menu is shown.

## Getting the menu

| | |
| --- | --- |
| At power up | Hold Shift until the menu is there |
| While a system runs | Shift-Pause, or Ctrl-Alt-AltGr with Shift |

The system is stopped at once, as when the board is reset. Versions of the emulators from before 28th December 2026 don't have the second. With those, use Shift at power up.

## The systems

The first menu has the launcher's own version at the top, then the seven slots, and what is in them. The one marked `>1<` is the one that starts by itself.

| Key | |
| --- | --- |
| 1 to 7 | Run that one |
| Ctrl and 1 to 7 | Put something else in that one |
| Up, Down | Choose one |
| A letter | Go to the next one that starts with it |
| Return | Run the one that is chosen. What you run is what starts by itself from now on |
| Tab | Put something else in the one that is chosen |

## Putting one in a slot

The second menu has what can go in the slot. Those with a version are on the SD card. Those that say GitHub aren't, but can be fetched from there, which needs a network cable in the board.

| Key | |
| --- | --- |
| Up, Down, Page Up, Page Down | Choose one |
| A letter | Go to the next one that starts with it |
| Return | Put it in the slot, over what was there. One from GitHub is fetched to the card first |
| Tab | Refresh : bring everything up to date, as below |
| Escape | Go back |

The bar at the bottom says what it is doing, and how far it has got.

**Refresh** does three things :

1. Any slot with an older version than the one on the SD card gets the card's. This needs no network.
2. It asks GitHub for the latest version of every system that is in a slot or on the card. Any that are older are fetched to the card, and put in the slots that had them. If the card already has the latest, it isn't fetched again.
3. The launcher itself is brought up to date, as below.

It doesn't fetch systems you haven't got, or change one that is newer than GitHub's. With no network, it says so after the first part.

A gamepad works in both : the pad, A for Return, B for Escape, and Y for Tab.

## A new launcher

Refresh puts a newer launcher on last, and the board restarts three times by itself. It takes under a minute, after Refresh has asked about every system, which can take two. Then the menu says which version it is now. Nothing in the slots or on the card is lost.

It needs a slot for a moment. That is an empty one, or else slot 7, which is kept on the SD card and put back afterwards.

**It is safe if the power goes off.** The new launcher only replaces the old one after it has started and run for a few seconds, and if it stops before it has finished it carries on at the next start. If the new one doesn't start at all, the old one comes back at the next reset, and says so.

- With no network, copy a release's `loader-board.bin` to `/systems/binaries` on the card, and use Refresh.
- **Version 1.11 and before can't do this by themselves.** Copy `loader-board.bin` there, put it in a slot as if it were a system, and run it. It is in the list as `loader`. It replaces the old one, and leaves that slot empty. Or put it on over USB, as `install.md` says.
- If a new one ever needs the flash laid out in another way, it says that it has to go on by USB.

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
