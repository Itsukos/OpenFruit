// The program of a Bell-Fruit machine from System 83 to Scorpion 2: the first file is the end of the 64 KB. The lines to the ROMs of most boards are mixed up.
#pragma once
#include "machine.h"
struct RomLines { std::array<uint16_t, 16> place; std::array<uint8_t, 8> value; };      // where each address and data line goes
inline constexpr RomLines SCORPION_LINES{ { 0x800, 0x1000, 1, 4, 8, 0x20, 0x80, 0x200, 0x100, 0x40, 2, 0x10, 0x400, 0x2000, 0x4000, 0x8000 }, { 2, 8, 0x20, 0x40, 0x10, 4, 1, 0x80 } };
inline std::vector<uint8_t> scorpion_rom(const Game &g, bool mixed, const RomLines &lines = SCORPION_LINES) {
    std::vector<uint8_t> rom; for (const auto &r : g.roms) rom.insert(rom.begin(), r.begin(), r.end());
    if (rom.size() < 0x10000) rom.insert(rom.begin(), 0x10000 - rom.size(), 0xFF);
    if (!mixed) return rom;
    std::vector<uint8_t> clear(0x10000);
    for (size_t a = 0; a < clear.size(); a++) { size_t to = 0; uint8_t v = 0; for (size_t i = 0; i < 16; i++) if (a >> i & 1) to |= lines.place[i]; for (size_t i = 0; i < 8; i++) if (rom[a] >> i & 1) v |= lines.value[i]; clear[to] = v; }
    return clear;
}
