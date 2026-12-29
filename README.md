# OpenFruit

[Website](https://itsukos.github.io/OpenFruit/) | [Download](../../releases)

OpenFruit plays classic British fruit machines on Windows. It is based on MFME, the Multi Fruit Machine Emulator that C.J. Wren wrote and shared freely from 1997 to 2020, and continues that work.

MFME's source code is lost, so OpenFruit is a new program. It plays the games that were made for MFME, with source code that anybody can read, build and improve. It does not need MFME, and contains none of its files.

**OpenFruit is free. If you paid for it, you have been tricked.** The real one is always free at [itsukos.github.io/OpenFruit](https://itsukos.github.io/OpenFruit/).

**This is a beta version. Some games and features might not work yet.** It plays these machines:

| Maker | Machines |
|---|---|
| Barcrest | MPU2, MPU3, MPU4, MPU4 Video, MPU4 Plasma, MPU5 |
| Bell-Fruit | System 83, System 85, Scorpion 1, 2, 4 and 5, Adder 5 |
| JPM | SRU, System 80, System 5, Impact, MPS2 |
| Maygay | MMM, M1, M1 Video, Epoch |
| Electrocoin | Bar X, Phoenix |
| Ace | Video, System 1, spACE |
| Others | Astra System 1, Heber Pluto 5, Project Coin Proconn, PCL Maxi, and the board that MFME calls Blackbox |

These are there too, but nobody has tried them with a real game yet, because we have none: Inder, Coinmaster, Mach2000 (three kinds), IGT S-Plus, IGT S2000, and machines that work with relays. Small test programs run on them. If you have a game for one, please [tell us](../../issues) what happens.

![The OpenFruit window, with invented example games](docs/launcher.png)

## What you need

- Windows 10 or 11, 64-bit. Names with a pound sign need Windows 11 if Windows is set to use UTF-8 everywhere.
- Your own games. OpenFruit has none, and cannot tell you where to get them.

## Install

1. Download the zip file from the [Releases page](../../releases).
2. Unpack it into any folder.
3. Start `OpenFruitLauncher.exe` and choose the folder with your games. It must have a folder for each game, with its `.gam` file inside.

The program is not signed, so Windows may ask whether you trust it.

Your games folder is only read. Credits, memory and settings of the machines are saved in `%LOCALAPPDATA%\OpenFruit`.

## Games that have not been tried

OpenFruit converts games by itself when you open them: it reads the `.gam` file, the layout and the ROMs that were made for MFME, and plays from a copy of its own. There is nothing to run first, and your files do not change. Put the game in a folder of its own in your games folder, and press F5 in the launcher.

If nobody has tried a game yet, OpenFruit says so the first time you open it. It may still work. If something is wrong, look under "Set up the machine" in the menu of the right mouse button, or correct the layout with "Edit the layout", and please [report it](../../issues).

## Keys in the launcher

| Key | What it does |
|---|---|
| Arrows, Enter | Choose and play a game |
| Any letter, or Ctrl+F | Search. Words can be in any order, and names of machines work too |
| F | Add to or remove from the favourites |
| Ctrl+E | Edit the layout |
| Ctrl+Page Up and Page Down | Go through the list on the left |
| F5 | Look for new games |

In a game, the keys are those of its layout. Click with the right mouse button for the menu, with the volume, the size, full screen (F11) and the switches behind the door. "Set up the machine" has its keys for stake, jackpot and percentage and its small switches, and can clear its memory: useful when a game was saved while it was locked or out of order. "Go back to how the game came" undoes that.

## Edit a layout

Click on a game in the launcher with the right mouse button and choose "Edit the layout". Click something to change it, drag it to move it, and use "Add" for something new. Pictures can be PNG, JPEG, BMP and others. Everything can be undone until you close the editor. The first time you save, it keeps the layout as it came, and "File" can bring that back. Only the copy that OpenFruit plays changes, never your games folder.

## How far it is

About fifteen hundred games were started with OpenFruit to check that they run. That does not mean every feature of every game was played. If one does something wrong, please [report it](../../issues) with its name and machine, but do not attach ROMs or layouts.

## Build it yourself

With [Python 3](https://www.python.org) installed:

    python build.py

The first time this downloads the compiler, Zig (100 MB), and checks it. The result goes to `output`, and also to a folder if you name one. See [docs/DEVELOPING.md](docs/DEVELOPING.md) for how the code is organised, and how it is tested.

## Help

Testers and programmers are welcome, see [CONTRIBUTING.md](CONTRIBUTING.md). [CHANGELOG.md](CHANGELOG.md) lists what changed.

## Rules

- **No copyrighted items.** No ROMs, sounds, artwork, layouts or files of MFME in this project, in issues or in pull requests.
- **No proof.** The reels may differ from those of the real machine, so OpenFruit cannot show whether a game is fair.

## Licence and thanks

The source code of OpenFruit is available under the [BSD 3-Clause licence](LICENSE).

OpenFruit is based on MFME. Its source code was not available, so this is a new program, written by studying how MFME works. The drawing and part of the chips are made to give the same results.

- C.J. Wren made MFME. What OpenFruit knows about these machines, and the kind of layouts it uses, come from that work.
- The processors come from MAME, and are the work of Karl Stenerud, Aaron Giles, Nathan Woods, Olivier Galibert, Juergen Buchmueller, Andrei I. Holub, Miodrag Milanovic, Steve Ellenoff, Manuel Abadia, Couriersud, Michael Zapf, Farfetch'd and R. Belmont. See [third_party/mame](third_party/mame/README.md).
- The Yamaha sound is [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles. The small dot letters are from the [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library).
- MFME draws with [Graphics32](https://github.com/graphics32/graphics32). `src/draw/bitmap.c` is new code that gives the same results.

OpenFruit is not connected to the makers of the machines or to the MAME project. Names of machines are only used to say what works.
