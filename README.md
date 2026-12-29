# OpenFruit

[Website](https://itsukos.github.io/OpenFruit/) | [Download](../../releases)

Play the old British fruit machines on your PC, using the games you already have.

OpenFruit is based on MFME, the emulator C.J. Wren made and gave away for free from 1997 to 2020. The source code was lost, but I didn't want all of that work to end there. So this is a new program that carries it on. It opens the games people made for MFME, and you don't need MFME to run it.

**It's free. If you paid for it, you've been tricked.** The real one is always free at [itsukos.github.io/OpenFruit](https://itsukos.github.io/OpenFruit/).

**It's still in beta, so some stuff might not work yet.**

## What it can play

| Maker | Machines |
|---|---|
| Barcrest | MPU2, MPU3, MPU4, MPU4 Video, MPU4 Plasma, MPU5 |
| Bell-Fruit | System 83, System 85, Scorpion 1, 2, 4 and 5, Adder 5 |
| JPM | SRU, System 80, System 5, Impact, MPS2 |
| Maygay | MMM, M1, M1 Video, Epoch |
| Electrocoin | Bar X, Phoenix |
| Ace | Video, System 1, spACE |
| Others | Astra System 1, Heber Pluto 5, Project Coin Proconn, PCL Maxi, and the board that MFME calls Blackbox |

Inder, Coinmaster, Mach2000 (three kinds), IGT S-Plus, IGT S2000 and relay machines are in there too, but I don't have any games to test them with. They've only run small test programs. If you have a game for one, [let me know how it goes](../../issues).

![The OpenFruit window, with invented example games](docs/launcher.png)

## What you need

- Windows 10 or 11, 64-bit. Names with a pound sign need Windows 11 if Windows is set to use UTF-8 everywhere.
- Your own games. None are included, so please don't ask me where to get them.

## Install

1. Download the zip file from the [Releases page](../../releases).
2. Unpack it anywhere you like.
3. Start `OpenFruitLauncher.exe` and pick your games folder. Each game needs its own folder in there, with its `.gam` file inside.

Windows might warn you the first time, because the program isn't signed.

Your games folder is never changed. Credits, saves and settings go in `%LOCALAPPDATA%\OpenFruit`.

## Got a game I haven't tried?

Try it anyway! If it was made for MFME, OpenFruit converts it when you open it. There's nothing to set up, and your original files are never touched. Just put the game in its own folder inside your games folder and press F5 in the launcher.

The first time you open it, you'll get a message saying it hasn't been tested. It might work perfectly, or it might not. If something's wrong, right-click inside the game and look under "Set up the machine", or fix the layout with "Edit the layout". Then please [tell me about it](../../issues).

## Keys in the launcher

| Key | What it does |
|---|---|
| Arrows, Enter | Choose and play a game |
| Any letter, or Ctrl+F | Search. Words can be in any order, and names of machines work too |
| F | Add to or remove from the favourites |
| Ctrl+E | Edit the layout |
| Ctrl+Page Up and Page Down | Go through the list on the left |
| F5 | Look for new games |

Inside a game, the keys are the ones set in its layout. Right-click for the menu: volume, size, full screen (F11) and the switches behind the door. "Set up the machine" has the stake, jackpot and percentage keys. If a game was saved while it was locked or broken, you can clear its memory there, and "Go back to how the game came" undoes everything.

## Edit a layout

Right-click a game in the launcher and choose "Edit the layout". Click something to change it, drag it to move it, or use "Add" to put in something new. You can use your own pictures (PNG, JPEG, BMP and others) and undo anything until you close the editor. The original layout is kept, so you can always go back to it from the "File" menu.

## How well does it work?

I've started about fifteen hundred games to make sure they run, but I haven't played every feature of every one. If something's broken, please [let me know](../../issues). Tell me the game and the machine, but don't post any ROMs or layouts.

## Build it yourself

With [Python 3](https://www.python.org) installed:

    python build.py

The first time this downloads the compiler, Zig (100 MB), and checks it. The result goes to `output`, and also to a folder if you name one. See [docs/DEVELOPING.md](docs/DEVELOPING.md) for how the code is organised, and how it is tested.

## Help

Want to help? You don't need to be a programmer. Playing your games and telling me what's broken helps a lot. [CONTRIBUTING.md](CONTRIBUTING.md) has the details, and [CHANGELOG.md](CHANGELOG.md) lists what's new.

## Rules

- **No copyrighted items.** No ROMs, sounds, artwork, layouts or files of MFME in this project, in issues or in pull requests.
- **No proof.** The reels may differ from those of the real machine, so OpenFruit cannot show whether a game is fair.

## Licence and thanks

The source code of OpenFruit is available under the [BSD 3-Clause licence](LICENSE).

OpenFruit is based on MFME. I didn't have its source code, so this is a new program, written by studying how MFME works. The drawing and some of the chips are made to give the same results.

- C.J. Wren made MFME. What OpenFruit knows about these machines, and the kind of layouts it uses, come from that work.
- The processors come from MAME, and are the work of Karl Stenerud, Aaron Giles, Nathan Woods, Olivier Galibert, Juergen Buchmueller, Andrei I. Holub, Miodrag Milanovic, Steve Ellenoff, Manuel Abadia, Couriersud, Michael Zapf, Farfetch'd and R. Belmont. See [third_party/mame](third_party/mame/README.md).
- The Yamaha sound is [ymfm](https://github.com/aaronsgiles/ymfm) by Aaron Giles. The small dot letters are from the [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library).
- MFME draws with [Graphics32](https://github.com/graphics32/graphics32). `src/draw/bitmap.c` is new code that gives the same results.

I'm not connected to MAME or to any of the companies that made the machines. Their names are only here to say what works.
