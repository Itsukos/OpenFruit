# Helping with OpenFruit

Thank you. You do not have to be a programmer: playing your games and reporting what goes wrong is just as useful.

## Report a problem

Open an [issue](../../issues/new/choose) with the name of the game, the machine it runs on, and what happens. If you know how the real machine or MFME behaves, say that too. **Never attach ROMs or layouts.** A screenshot of the fault is fine.

## Change the code

1. Run `python build.py`. It needs only Python 3 and downloads the compiler itself. [docs/DEVELOPING.md](docs/DEVELOPING.md) explains how the code is organised.
2. Run `python tests/checks.py`, which needs no games, and the other tests of the part you changed with your own games. GitHub only runs the first.
3. Say in the pull request what you tested, and with which games.

What a change must follow:

- New code in `src/chips`, `src/cpu`, `src/draw` and `src/window` works in 32 and 64-bit, and does not know the player.
- No decompiled code of any program.
- Do not edit `third_party`, or files in `src/cpu` ending in `_ops`. Change the scripts in `tools` that make them.
- Code from other projects needs a licence that allows it, such as BSD or MIT. Say where it is from, and keep its notice.
- The manual of the real chip decides how it works.

By sending a change you agree to publish it under the [BSD 3-Clause licence](LICENSE).

## Good places to start

- Games for the machines that nobody has tried yet: Inder, Coinmaster, Mach2000, IGT S-Plus, IGT S2000 and relay machines.
- The known problems in [CHANGELOG.md](CHANGELOG.md).
