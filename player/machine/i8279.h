// Intel 8279: keeps sixteen numbers for a display, and reads eight rows of switches.
#pragma once
#include <array>
#include <cstdint>
class I8279 {
public:
    void reset() { *this = {}; }
    template <class Row> uint8_t read(int r, Row &&switches) {                          // switches(row)
        if (r & 1) return 0;
        if (!from_switches) { const uint8_t v = memory[at]; if (next_display) at = (at + 1) & 15; return v; }
        const uint8_t v = switches(row); if (next_row) row = (row + 1) & 7; return v;
    }
    // The place in the display memory that changed, 16 for all of it, or -1.
    int write(int r, uint8_t v) {
        if (!(r & 1)) { const int place = at; memory[at] = v; if (next_display) at = (at + 1) & 15; return place; }
        switch (v >> 5) {
        case 2: row = v & 7; next_row = v & 16; from_switches = true; break;
        case 3: at = v & 15; next_display = v & 16; from_switches = false; break;
        case 4: at = v & 15; next_display = v & 16; break;
        case 6: if (v == 0xC1) { memory = {}; return 16; } break;
        }
        return -1;
    }
    uint8_t shown(int place) const { return (uint8_t)(memory[(size_t)place] << 4 | memory[(size_t)place] >> 4); }      // the first four lines are the upper half
private:
    std::array<uint8_t, 16> memory{}; uint8_t at = 0, row = 0; bool next_display = false, next_row = false, from_switches = false;
};
