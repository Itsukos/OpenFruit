#include "dotboard.h"
const M6809Host DotBoard::host = { [](void *b, uint32_t a) { return ((DotBoard *)b)->read((uint16_t)a); }, [](void *b, uint32_t a, uint8_t v) { ((DotBoard *)b)->write((uint16_t)a, v); } };
void DotBoard::reset() {
    if (!present()) return;
    cpu = {}; cpu.cc = 0x50; state = 0; control = 0; first = last = at = 0; left = 0; until_tick = 1000; tick = taken = busy = false; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
}
uint8_t DotBoard::read(uint16_t a) {
    if (a >= 0x4000) return a < rom.size() ? rom[a] : 0xFF;
    if (a < 0x2000) return ram[a];
    if (a != 0x3000 || first == last) return 0;
    uint8_t v = waiting[first]; first = (first + 1) % waiting.size(); return v;
}
void DotBoard::write(uint16_t a, uint8_t v) {
    if (a < 0x2000) { ram[a] = v; return; }
    switch (a) {
    case 0x2000: busy = v & 8; control = v; return;
    case 0x2800:                                                                        // the lights are sent in rows, from the left. Shown when the last has arrived
        next[at] = v; if (++at < next.size()) return;
        at = 0; if (next != dots) { dots = next; changed = true; } return;
    case 0x3800: tick = taken = false; return;
    }
}
void DotBoard::run(int cycles) {
    if (!present()) return;
    for (left += cycles; left > 0;) {
        uint32_t t = 0;
        if (tick && !taken) { t = m6809_interrupt(&cpu, &state, M6809_NMI, &host, this); taken = t; }
        if (!t && first != last) t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this);
        if (!t) t = state & (M6809_WAITING | M6809_SYNCING) ? 4 : m6809_step(&cpu, &state, &host, this);
        left -= (int)t; if ((until_tick -= (int)t) <= 0) { until_tick += 1000; tick = true; }
    }
}
