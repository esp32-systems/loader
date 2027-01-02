# Installing the launcher

You need the file `loader-board.bin`. You copy it to the board over USB with a program called esptool, or from a web page (below). **It replaces the emulator that is on the board now**, which can go in a slot afterwards. The SD card isn't changed.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `loader-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 loader-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 loader-board.bin
   ```

When it has finished, the board restarts and shows the menu. From version 1.12 the launcher can put a newer one on by itself : see `usage.md`. This way still works too, and what is in the slots stays.

## Installing it from a web page

You can use a web page instead of the esptool program. It needs Chrome or Edge on a PC or Mac : Firefox and Safari may not be able to reach the board.

1. Download `loader-board.bin`, and plug a USB cable into your PC and the board's USB-C socket.
2. Go to https://espressif.github.io/esptool-js/
3. Under "Program", press Connect. The browser lists what is connected : choose the board, and press Connect there.
4. Set the Flash Address to `0x0`. **It must be this**, or the board won't start.
5. Choose `loader-board.bin` as the file, and press Program. Don't press Erase Flash : that empties the slots.
6. When it has finished, press the board's reset button. The menu appears.

## Getting systems

With a network cable in the board, the menu fetches them from GitHub : see [usage.md](usage.md).

Without one, make a folder `systems` on the SD card, and `binaries` in that, and copy the emulators' board files there, such as `nes-board.bin`. Each emulator's releases on GitHub have one. To update one later, copy the newer file there, and use Refresh in the menu : it needs no network for that.

Many of them need ROMs or games on the SD card too. Each one's own `install.md` and `roms.md` say which, and where they go. The launcher makes the directories for them all when it starts.

## Going back to one emulator

Put its board file on the board with esptool, as its `install.md` says. That replaces the launcher.

## If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```
