/* The chip selects of a 5206. See sim5206.h. */
#include "sim5206.h"

enum { ADDRESS = 0x9B, MASK = 0x97, CONTROL = 0x91, NEXT = 0xC, RESET_STATUS = 0xBF, PROTECTION = 0xBE, INTERRUPTS_PENDING = 0xC5 };      /* the first chip select, the others are NEXT lower */

static uint16_t word(const uint8_t *b, uint32_t offset) { return (uint16_t)(b[offset] << 8 | b[offset - 1]); }
static uint32_t both(const uint8_t *b, uint32_t offset) { return (uint32_t)word(b, offset) << 16 | word(b, offset - 2); }
uint8_t sim5206_read8(const Sim5206 *s, uint32_t offset) { return s->bytes[offset]; }
uint16_t sim5206_read16(const Sim5206 *s, uint32_t offset) {
    uint16_t v = word(s->bytes, offset); if (offset == INTERRUPTS_PENDING) chip_message("SIM read IPR %02x value %04x", 0x4F - offset, v);
    return v;
}
uint32_t sim5206_read32(const Sim5206 *s, uint32_t offset) { return both(s->bytes, offset); }

/* Acts on a write that has already been stored. */
static void written(Sim5206 *s, ProgramCounter pc, uint32_t offset) {
    if (offset == RESET_STATUS) { chip_message("SIM write RSR %02x @ %08x", s->bytes[RESET_STATUS], pc(s->machine)); return; }
    if (offset == PROTECTION) {
        uint8_t v = s->bytes[PROTECTION]; if (v & 0x80) chip_message("Watchdog enabled %02x @ %08x", v, pc(s->machine));
        s->watchdog_cycles = 1u << ((v >> 3 & 3) * 2 + 9); return;
    }
    if (offset > ADDRESS) return;
    uint32_t i = (ADDRESS - offset) / NEXT, first = i * NEXT; if (i >= SIM5206_SELECTS) return;
    switch (offset + first) {
    case ADDRESS: s->select[i].base = (uint32_t)word(s->bytes, ADDRESS - first) << 16; break;
    case MASK: { uint32_t mask = both(s->bytes, MASK - first); s->select[i].mask = ~mask & 0xFFFF0000; s->select[i].spaces = mask >> 1 & 15; if (!i) s->started = 1; break; }
    case CONTROL: { uint32_t control = word(s->bytes, CONTROL - first); s->select[i].wait = control >> 10 & 15; s->select[i].writable = control & 3; break; }
    default: break;
    }
}
void sim5206_write8(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint8_t value) { s->bytes[offset] = value; written(s, pc, offset); }
void sim5206_write16(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint16_t value) { s->bytes[offset] = (uint8_t)(value >> 8); s->bytes[offset - 1] = (uint8_t)value; written(s, pc, offset); }
void sim5206_write32(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint32_t value) {
    for (uint32_t i = 0; i < 4; i++) s->bytes[offset - i] = (uint8_t)(value >> (24 - 8 * i));
    written(s, pc, offset); written(s, pc, offset - 2);
}

void sim5206_reset(Sim5206 *s) {
    static const struct { uint8_t offset, value; } start[] = { { 0xFC, 0xC0 }, { 0xEB, 4 }, { 0xEA, 8 }, { 0xE9, 0xC }, { 0xE8, 0x10 }, { 0xE7, 0x14 }, { 0xE6, 0x18 }, { 0xE5, 0x1C }, { 0xE4, 0x1C }, { 0xE3, 0x80 }, { 0xE2, 0x80 }, { 0xE1, 0x80 },
        { 0xE0, 0 }, { 0xDF, 0 }, { 0xC9, 0x3F }, { 0xC8, 0xFE }, { 0xC5, 0 }, { 0xC4, 0 }, { 0xBF, 0x80 }, { 0xBE, 0 }, { 0xBD, 0xF }, { 0x9B, 0 }, { 0x9A, 0 }, { 0x97, 0 }, { 0x96, 0 }, { 0x95, 0 }, { 0x94, 0 }, { 0x35, 0 }, { 0x34, 0 } };
    for (unsigned i = 0; i < sizeof start / sizeof *start; i++) s->bytes[start[i].offset] = start[i].value;
    s->started = 0; s->select[0].wait = 15; s->unknown_1a4 = 1;
    for (int i = 1; i < SIM5206_SELECTS; i++) s->select[i].wait = s->select[i].writable = 0;
}
