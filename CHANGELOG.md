# Changes

## 0.1.0, first public version

It's still in beta, so some stuff might not work yet. It plays the games people made for MFME, and you don't need MFME to run it.

- Plays every kind of machine I had games for, 32 in all. They're listed in the [README](README.md).
- Inder, Coinmaster, Mach2000, IGT S-Plus, IGT S2000 and relay machines are in there too, but I had no games for them. They've only run small test programs.
- Layout editor: move, change, add and remove everything in a layout, with undo. Keeps the layout as it came.
- Launcher: finds your games, shows pictures of them, with search, favourites and a list of recently played games. Never changes your games folder.
- The menu in a game sets up the machine: stake, jackpot, percentage and switches. It can also clear the memory of a machine that was saved locked, and go back to how the game came.
- Note readers and coin devices whose code is not in the game's files work: the player finds the code by itself.
- 64-bit programs. The processors come from MAME, which corrects a number of faults that MFME had, see [docs/DEVELOPING.md](docs/DEVELOPING.md).
- Games with a pound sign in their name work when Windows uses UTF-8 everywhere (Windows 11).
- Tells you when you open a game I haven't tried yet, and what to do if it doesn't work.

What doesn't work yet:

- In slanted segment displays, a dot at the edge can be one shade lighter or darker than in MFME.
- The note reader of type NV11 does not work.
- The video of the Maygay M1 cannot be turned upright.
