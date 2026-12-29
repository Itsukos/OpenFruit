# From MAME

The folders here have unchanged copies of files from MAME, https://github.com/mamedev/mame, commit e88844361c7de950ec9cddb62e1919d4b4f1d822 (2026-12-27).

| Folder | What | Licence and authors |
|---|---|---|
| m68000 | Musashi, the 68000 family processor | BSD-3-Clause. Karl Stenerud, Olivier Galibert |
| m6800 | Motorola 6800, 6802, 6803 and Hitachi 6303 | BSD-3-Clause. Aaron Giles |
| m6809 | Motorola 6809 | BSD-3-Clause. Nathan Woods, Olivier Galibert |
| z80 | Zilog Z80 | BSD-3-Clause. Juergen Buchmueller, Andrei I. Holub |
| z180 | Zilog Z180 | BSD-3-Clause. Juergen Buchmueller |
| ins8060 | National INS8060 (SC/MP) | BSD-3-Clause. Miodrag Milanovic |
| mcs51 | Intel 8051 family | BSD-3-Clause. Steve Ellenoff, Manuel Abadia, Couriersud |
| tms9900 | Texas Instruments TMS9980 and TMS9995 | BSD-3-Clause. Michael Zapf |
| i960 | Intel 80960KA and KB | BSD-3-Clause. Farfetch'd, R. Belmont |
| h8 | Hitachi H8/300H, in the H8/3002 | BSD-3-Clause. Olivier Galibert |

The licence text is in BSD-3-Clause.txt. Do not edit these files. The tools/import_*.py scripts make the versions in src/cpu from them. Where a manual shows that MAME is wrong, the script corrects it and says so.

Some parts of the player are new code, but the facts about how the hardware works come from these files of the same version of MAME, which are not copied here:

| In OpenFruit | From | Licence and authors |
|---|---|---|
| player/machine/mpu4.cpp, parts.cpp | mpu4.cpp, mpu4_oki_sampled_sound.cpp, mpu4mod4oki.cpp, mpu4_characteriser_pal.cpp | BSD-3-Clause. James Wallace, David Haywood |
| player/machine/mpu4video.cpp | mpu4vid.cpp | BSD-3-Clause. James Wallace, David Haywood |
| player/machine/parts.cpp | steppers.cpp, roc10937.cpp, meters.cpp | BSD-3-Clause. James Wallace |
| player/sound/chips.cpp | okim6376.cpp, okiadpcm.cpp | BSD-3-Clause. Mirko Buffoni, James Wallace, Andrew Gardner, Aaron Giles |
| player/sound/chips.cpp | upd7759.cpp | BSD-3-Clause. Juergen Buchmueller, Mike Balfour, Howie Cohen, Olivier Galibert, Aaron Giles |
| player/sound/chips.cpp | ay8910.cpp | BSD-3-Clause. Couriersud |

Two files have no notice of their own: z80/z80.inc, which is part of the Z80 files, and m68000/m68k_in.lst, which is part of Musashi.
