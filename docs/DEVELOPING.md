# Developing OpenFruit

OpenFruit continues MFME, whose source code is lost. It is a new program: two 64-bit Windows programs, a launcher and a player, which also has the layout editor.

Development started inside MFME: new code replaced it part by part while it ran, and was compared with it until both did the same. That code and those tests are not in this project any more. Nothing here uses MFME, and the player has to be right by itself.

## Goals

1. Everything is readable source code with an open licence.
2. OpenFruit contains no copyrighted items: no game ROMs, sounds, artwork or layouts, and no files of MFME. People use the games they have. Small tables that a chip or display needs to work the same are allowed. Those of the letter displays in `src/draw/letters.c` are the character sets of the real display chips. The one in `src/draw/segments.c`, which segments light up for a letter of sixteen segments, follows MFME.
3. The files people have keep working: `.gam`, `.fml`, `.dat` and the saved memory.

Code in `src/chips`, `src/cpu` and `src/draw` is portable C or C++: no pointers kept in integers, no Windows calls. Round shapes, thick lines and text come from Windows: those few functions are in `src/window`.

The people who wrote the code studied MFME with Ghidra and read its decompiled code, so this is not a "clean room" rewrite. The decompiled code itself is not part of this project. Comments say where something follows MFME, or differs from it on purpose.

## Build

    python build.py

makes `output/OpenFruitLauncher.exe` and `output/OpenFruitPlayer.exe`. With the name of a folder it also copies them there.

`python release.py 0.1.0` makes the zip file for a release. For a new version, change the number in `launcher/launcher.rc`, `player/windows/player.rc` and `player/windows/about.h`, describe it in `CHANGELOG.md`, and push a tag such as `v0.1.0`: GitHub then builds it and prepares a draft release.

## What is different from MFME 20.1

- Closing a game could stop with an access violation, because the window was painted after its background was gone. Not so here.
- Games with a pound sign in their file names load when the Windows option "use UTF-8 for worldwide language support" is on. Needs Windows 11.
- The 68000 family (68000, 68307, 68340 and ColdFire 5206) is Musashi, from MAME. MFME used an old version of the same open source code. Differences from MFME, all checked against the manuals:
  - ColdFire: unsigned remainders of large numbers were wrong. Multiplying and shifting left never report overflow. The stack is aligned when an exception starts. TPF, and JMP and JSR with an offset, exist.
  - CPU32: MOVES left junk in registers and skipped the privilege check. Long table look-ups were 256 times too large. Some long divisions were wrong. Errors such as CHK and dividing by zero use the right stack frame.
  - 68000: multiplying takes longer for some numbers than for others, as on the real chip. It no longer runs bitfield instructions it does not have.
- All other processors are MAME's too: 6800 family, 6809, Z80, Z180, TMS9980, TMS9995, 8051, INS8060 and H8/3002. Where they differ from MFME, the manual decided. The tests list every difference with its reason. The ones most likely to matter:
  - INS8060: addresses relative to the program counter were one byte off.
  - 8051: the overflow flag of additions was wrong, and exchanging with memory above 7F reached the special registers.
  - Z80: the overflow flag of 16-bit subtractions, and several instructions with a prefix were missing.
  - TMS9995: getting an operand from memory takes time, shifting left 16 times can overflow, and the parity of some bytes was wrong.
  - Z180: the high byte of timer 1 went to its low byte, reading a running timer could mix two values, and DMA channel 1 never ended. SLP stopped the timers for a moment.
  - 8051 family: the interrupt priorities can be read back, and sending a character no longer overwrites the one received.
  - H8/3002: most bit instructions that work directly on memory were missing or wrong, STC and LDC used the wrong byte, and 32-bit accesses missed the memory inside the chip.
- 68681 serial chip: a message too long for its queue wraps round, where MFME wrote over other memory.
- A picture on a reel strip that lies on its side: the last symbol is no longer left out.
- The last letter of a strip of letters is drawn: "?" on BFM displays, "@" on the other kind. MFME left it out.
- Sixteen segments with one brightness for all: the dot gets darker too, and places where segments overlap are not drawn twice.
- A seven-segment digit with a dot exactly in the middle of its picture no longer stops with an error message.
- In a slanted segment display, a dot at the edge can be one shade (of 256) different. That happened in 1 of 750 random displays.
- A disc lamp picture that is partly outside of the disc no longer stops with an error message.

## Where things are

| Path | What it is |
|---|---|
| launcher/ | The window for choosing games. library.cpp finds and starts games, main.cpp is the window |
| player/windows/ | The only part of the player that knows Windows: the window, the layout editor, sound output and text |
| player/game.cpp | Reads a .gam file and what it names |
| player/layout/ | Layout files. unpack.cpp and pack.cpp are the container with its compression, layout.cpp reads and writes every item and setting. Settings keep the numbers of the file, so nothing is lost. edit.cpp has their names and kinds, and changes that can be undone |
| player/machine/ | The machines. machine.h says what a machine must do, parts.cpp has what many share, such as reels and rows of lamps, and each machine has a file |
| player/scene/ | Draws the items of a layout, with src/draw |
| player/sound/ | Sound chips |
| player/controls.cpp | Keys, buttons and coins |
| src/cpu/ | Processors. Files ending in _ops.h or _class.h, and musashi_*, are generated from MAME's files by tools/import_*.py. The rest is written by hand and stands in for MAME's framework |
| src/chips/ | Chips around the processors |
| src/draw/ | Bitmaps, ways of mixing colours, scaling, turning, reels, lamps, displays and video screens |
| src/window/ | The little that Windows draws for us: round shapes, thick lines and text |
| third_party/ | Files of other projects, unchanged, with their licences |
| toolchain/ | Zig 0.17.1, the compiler. Downloaded by build.py. Not in Git |

## Tests

| Test | What it does |
|---|---|
| tests/checks.py | What needs no games, and GitHub runs: the generated files are up to date, 32 and 64-bit code draw the same (scenes.c), and the machines without games run small programs (boards.cpp) |
| tests/play.cpp | Plays many games without a window, much faster than real, and shows what their displays say and whether the reels turned |
| tests/scene.cpp | Runs games and saves pictures of them |
| tests/layouts.cpp | Reads every layout in a list, writes it in memory, and checks that it reads back the same |
| tests/edits.cpp | Changes layouts at random, undoes it all and does it again |
| tests/tested.cpp | Makes player/tested.h from a list of games that were tried. The player warns about all others |
| tests/test_editor.py | Goes through the steps of somebody who edits a layout, without a window |
| tests/test_player.py | Opens games in the player, presses keys, and checks speed, memory and closing. On a hidden desktop, without sound |
| tests/test_launcher.py | The same for the launcher and the editor's window |

The Python ones need `pip install -r tests/requirements.txt`, and all but the first need games. The C++ ones start with how to use them. Build them like `boards` in checks.py does.

## Adding a machine to the player

1. Make a file in `player/machine/` with a class that derives from `Machine`, add it to `make_machine` in `machines.cpp`, and its name to `machine_name` in `launcher/library.cpp`.
2. Its processors and many of its chips are in `src/cpu` and `src/chips`. The wiring is often described in MAME. Only use files there with a BSD licence, and name their authors in `third_party/mame/README.md`.
3. Settings of the machine come from the layout, by number: `Game::setting`. The other machines show what most of the numbers mean.
4. Run every game of the machine with `tests/play.cpp`. If a game does nothing, look at where its program waits, and for what.

Things that took long to find for the MPU4, and probably matter for others:

- Hidden tick boxes in a layout are settings, such as the stake. Without them, a coin does not buy plays.
- Coins are short signals, 70 to 105 ms. Coins that follow too fast make a machine sound its alarm.
- The program changes the lines of a reel one after another. A real reel is too slow to notice, so these lines only count after 50 clocks without a change.

And for the MPU5:

- The saved memory next to a game was often written by MFME. Comparing it with ours shows what the program expects of the machine.
- Most programs check everything that could be connected when they start: hoppers, note and coin acceptors over ccTalk, the DataPort, the lamp and reel cards. What a layout says is present has to answer.
- Many layouts only take a coin while the lamp of the coin slot is on, so missing lamps look like a coin that is refused.

And for the Scorpion 4:

- Doors have contacts. A program that thinks its door is open skips many of its checks, and may open its service menu when nobody plays. So set the doors right before believing that a game runs.
- When the program writes a character before the last one is sent, the 68307's serial port must still send the last one.
- Programs clear their memory, stop, and wait for the watchdog of the board to start them again.

And for the Scorpion 5 and Adder 5:

- Its door contacts are closed while a door is shut. With an open door, nearly every game shows "READ METERS ?".
- Games after about 2009 talk to their coin devices in DES (`player/machine/des.h`). A device gives its key once, while it is in pairing mode. MFME keeps the keys in the .gam file, ours with the saved memory. Some machines read the key of the hopper from their memory for settings.
- The size of a video screen comes from the layout. For Adder 5 that is the screen item itself, for Scorpion 5 a setting.

Coin devices on a serial line (ccTalk) share secret codes with the program, and a game can come without them:

- The program keeps its copy in the battery memory, the devices' copy is in the .gam file. Without one, MFME uses six zeros. We also try 1 to 6 and fifteen six times, and keep the one that fits.
- When the program talks in a code we do not know, or stops asking after it found a new device, the devices offer to pair and the machine starts again once. That is why some games restart shortly after they are first opened.

For the Epoch (H8/3002) and the Impact (68000):

- The Epoch's processor is `src/chips/h8_3002.c`, everything else is in a gate array at FE0000-FEFFFF. Sensors of its reels are inverted.
- The Impact's reels are wired like Bell-Fruit's (`Reel::drive_bfm`). The sensor of the hoppers only answers while the program lights its lamp.
- The Impact has a note reader with a line of its own (`notes.h`).

For the MPS2 (TMS9995):

- The reels have a processor of their own. We do what it does (`ReelBoard`) instead of running its program: orders and answers are numbers of four bits, and the program hears its own characters because both ends share the line.
- The processor's bits (CRU) 0 and 40 are the two serial chips, 20 is what caused an interrupt, 60 the outputs. Bits 20 to 23 are cleared by writing to them.
- The program writes bit 60 regularly. If it stops for a million cycles, a counter raises the interrupt that is also used for the test button.

For the Maygay M1 (6809) and the MPU3 (6808):

- The M1 reads the sensors of its reels inverted, and only for reels that are fitted. A layout can turn a sensor round as well (setting 3C of the item).
- Programs for the M1 made by Global clear their memory and then wait in a loop for the watchdog to start the machine again.
- Some M1 games come with a small box on the serial line that answers with a changed number. Its key is in the program (`find_key`).
- On the MPU3, IC4 drives the segments of digits with port A and the lamps with port B. Later games have meters on port A, and check that they take current through an input (`METER_SENSE`).
- The protection of the MPU3 is compared with a table that X points into, so the answer is the byte after X.

For the Proconn (Z80):

- The low byte of a port number is inverted. Its upper five bits choose the chip, address lines 8 and 9 the register.

- Four reels share two ports: the lower port has two coils of each reel, the upper one the other two. A program writes them one after the other, so the reels only turn 1000 cycles later.

- The speech chip has a bank for each 128 KB. A second chip is bank 4, so with two sound files the second one is there. Programs test it at the start and stop with error 902 when it is not busy.

- Some layouts start in an alarm (error 404) because their memory was saved that way. MFME does the same. A few button presses clear it.

For the SRU and System 80 (TMS9980):

- Set the interrupt lines of the processor to 7 before the reset. At 0 it resets for ever.
- The System 80 reads the sensors of its reels inverted.
- The tones have their pitch in the settings of the game (`TONE_PITCH`).

For the System 5 (68000):

- The program counts its reels: it writes 76543210 to the chain of the reels and reads it back turned by one digit per reel. With a wrong count it waits for ever.
- Alarms 53 to 56 come from the second serial chip, which is not fitted. MFME logs them too. On its own, 53 on the display is only the last alarm, shown after a start.
- Club Wall Street, Palm Springs and Terminator take no coin with their saved memory. MFME does the same.

For the Astra System 1 (68340):

- With two ROM files, each one has 16 bits. The even bytes of both files are the program, the odd bytes are the second half of the ROM.
- A lamp is written twice for each strobe: once for a short part of the time and once for the rest. The program chooses the brightness, so both levels come from a table.
- Speech is ADPCM. The second DMA channel copies it, one byte for each two samples, and the first timer sets the volume.
- The contacts of the doors are closed while the doors are shut.

For Electrocoin's Bar X board (Z80), in `player/machine/electrocoin.cpp`:

- The program gets an interrupt every 0x2000 cycles, with vectors 0xE0 and 0xE4 in turn. All inputs are read inverted.
- Two ways of wiring the digits exist, and setting 0x66 of the layout tells them apart. Settings 0x84, 0x85, 0x8D and 0x8E tell which lines the hoppers use.
- The serial chip (an 8251) reaches the data port, and a security device after the program switches DTR off. If the layout does not have the number of the security device, the player tries them one after the other, as MFME does.
- MFME also knows a sound board with a second Z80. We saw no game with files for it, so the player does not have it.

For Ace's System 1 (Z80), in `player/machine/ace1.cpp`:

- Three 8255s have all the lines. A program must use an address from 0xE000 on within every 0xC00 cycles, or it gets an NMI.
- Setting 0x37 of the layout tells how the reels are connected: 0 with a line for each step and one for the direction, 1 with coils, and 2 like 0 but with two banks of four. Setting 0x83 makes the steps half as large.
- The same lines drive two kinds of letter displays, with opposite levels on the reset line: a 10937, and a BD1 if the layout has a display of Bell-Fruit's kind.
- The data port is one line, and the program sends the bits itself.

For Ace's spACE (HD6303Y), in `player/machine/space.cpp`:

- The first file of a game ends at the top of the memory, and each next one is below it.
- A controller of its own turns four reels. It gets messages of nibbles from the program, and starts to listen when bit 2 of port 5 goes low.
- Inputs, coils and meters go through shift registers at 34 (load) and 35 (shift).
- Later games add a board at 36: the program writes the number of a register, then the value. It has samples, a letter display and more reels. Setting 0x42 of the layout tells how those reels are connected.
- With setting 0x86 the board has a chip that sends 22 bytes again and again, from setting 5.
- The display of 60 by 21 dots shows the 256 bytes at 1F00, 0x24B8 cycles after the last write.

For Bell-Fruit's System 85 (6809) and System 83 (6808), in `player/machine/system85.cpp` and `system83.cpp`:

- The lines of the program chips are mixed up, for System 83 in another way than for all later boards. See `scorpionrom.h`.
- On System 83 a latch holds the number of a line and its new level. Writing to one of fourteen addresses then changes that line of the latch at the address. Switches are read one at a time too.
- The 6850 of System 83 gets its clock from the second timer of the 6840. Its beeper is the other two timers.
- System 85 has both kinds of letter displays on the same lines. The layout tells which one is there. Setting 0x9F puts 5A at 6000, which some games check.

For the Maygay MMM (Z80), in `player/machine/mmm.cpp`:

- The memory comes right after the room for four program chips, so where it is depends on their size.
- Each reel has two sensors that read a strip with 24 fields.
- Coins are ordinary inputs here, with their numbers in the layout.

For Electrocoin's Phoenix (Z180), in `player/machine/phoenix.cpp`:

- The tabs of the reels are in other places than on most machines. With the wrong ones, the games stop with "REEL 1".
- The program writes the lamps of a column before it chooses the column. Only the first write after a new column counts.
- The second board has no timers of its own for interrupts, and an MSM6295 with two banks of 256 KB.

For the Barcrest MPU2 (6800), in `player/machine/mpu2.cpp`:

- A motor turns the reels, 6 ms for each step, until a latch falls into the next stop. The program asks for the number of the symbol instead of watching a sensor.
- The coil in setting 0x59 also moves the lamps to their second set.
- It has no battery, so there is nothing to save.

For the Blackbox board (6800), in `player/machine/blackbox.cpp`:

- Its reels work like those of MPU2, but have two sensors each. The kind with stepper motors (setting 0x65) is not done, because no known game has it.
- The four highest lines of the 6821 are the number of a line and its new level, or a digit.

For the MPU4 Video (68000 and 6809), in `player/machine/mpu4video.cpp`:

- It is our MPU4 with a second board. Two 6850s join them, and the first timer of the second board is the clock of both. Each side waits until the other one asks for characters, and holds the line while it has one that is not read.
- On the MPU4, the 6850 then has the interrupt line that the ports and timers normally use, and these use the fast one. Memory from 4000 to BFFF is RAM instead of ROM.
- The picture is made a row at a time, because the programs change the colours while it goes out. The second start address of the SCN2674 is a list of where each row is.
- A security chip answers the program at FFD000. If its list of answers (`.chr`) is missing, it gives the answer that the program is about to compare with, as MFME does.
- Crystal Maze has a trackball with its two wheels at 45 degrees (`Machine::roll`). The mouse or the arrow keys turn it.

For the MPU4 with a plasma display (68000 and 6809), in `player/machine/mpu4plasma.cpp`:

- The MPU4 sends characters to the display over the clock and data lines of its usual display of letters. An 8530 on the display receives them.
- The 68000 makes the picture and sends it through the other line of the 8530, from the last byte to the first.
- Big Chief refuses coins for about 25 seconds after it starts ("100P LOCKED").

For Heber's Pluto 5 (68340), in `player/machine/pluto5.cpp`:

- It has much in common with Astra's board: the way two ROM files are put together, the memory on two wires and the display of dots (`smallparts.h`).
- Each of the two DMA channels brings a voice of ADPCM. A voice asks for its first byte after two samples, not at once.
- The outputs of the serial ports set the speed of the first voice, port A that of the second one. A timer sets how loud each one is, and its output is low while the voice is on.

A game of the usual Maygay M1 can have a card with a dot display on its second serial line (`DotCard` in `player/machine/m1.cpp`). It is a 80C52 with a program of its own, SLAVEROM in the game's file.

For the Maygay M1 with a screen (68000 and 8052), in `player/machine/m1video.cpp`:

- The 8052 moves the reels and starts the speech. Whoever owns an `Mcs51Chip` has to set its features, the size of its memory and its number of interrupts before the reset.
- The program changes the registers of the 82716 in the memory of the picture. The chip takes them over at the end of each picture.
- The numbers of its doors are negative. A negative input is one that is pressed while the button or switch is off (`Machine::press`).

For Ace's video board (Z80), in `player/machine/acevideo.cpp`:

- The picture is drawn one column at a time, 1500 cycles each. A character with attribute 12 asks for an interrupt when its column is drawn, and the program changes the places of the reels then.
- The reels are objects: two control characters give the place, and attributes 5 to 7 show them at a third, half or all of their speed.

For PCL's Maxi board (INS8060), in `player/machine/pclmaxi.cpp`:

- The reels have no tab. Two sensors read a strip with a code of five bits for each of the 20 symbols.
- The interrupt line is also up while a button of the first row is pressed.

For the Scorpion 1 and 2 (6809):

- The address and data lines to the program ROMs are mixed up. `scorpionrom.h` puts the bytes back. Scorpion 1 layouts say if their files need it, Scorpion 2 games always do.
- The clock line of the BD1 display is low after a reset. A driver that starts with it high reads one bit too many, and every letter is wrong.
- Port A of the sound chip of a Scorpion 1 keeps the lamps on: line 5 is low while the program runs, and the lamps go out 2 ms after it goes high.
- Both doors have contacts that are closed while they are shut, as on the Maygay M1. With an open door these games show their counters and take no coins.
- The dot matrix board tells the game that it is busy through an input: 14 on the Scorpion 1, 64 on the Scorpion 2, or what the layout says.
- Hidden check boxes of a layout can hold a door or the refill key. A game starts with these shut whatever the boxes say (`Controls`).
- Line Up counts down for more than half a minute before it plays. That is how it was made.

For the machines that nobody had games for:

- Inder (Z80), Coinmaster (Z80), Mach2000 (6303, three kinds), IGT S-Plus (80C32), IGT S2000 (i960) and relay machines are written from what MFME knew, MAME where it says something, and the manuals of the chips. `tests/boards.cpp` shows that a program can read a button, light a lamp and make a sound. Reels, hoppers, coins, meters and saved memory are not tested.
- A relay machine has no program. `electro.cpp` reads its circuit from a text file: coils, contacts, cams, motors and lamps between numbered points.
