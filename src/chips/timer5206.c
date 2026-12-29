/* The timers of a ColdFire 5206. See timer5206.h. */
#include "timer5206.h"

enum { MODE_RUN = 1, MODE_CLOCK = 6, MODE_CLOCK_1 = 2, MODE_CLOCK_16 = 4, MODE_RESTART = 8 };
enum { EVENT_REFERENCE = 2 };

static void clear(Timer5206 *t, int i) {
    Timer5206Registers *r = &t->timer[i];
    r->mode = 0; r->reference = 0xFFFF; r->capture = r->counter = 0; r->events = 0; t->state[i].running = 0; t->state[i].cycles = 0;
}

void timer5206_reset(Timer5206 *t) {
    for (int i = 0; i < 2; i++) { clear(t, i); t->state[i].divider = 1; }
    t->sixteenths = 0;
}

/* Acts on a write that has already been stored. */
static void written(Timer5206 *t, uint32_t offset, uint32_t value) {
    int i = 0x3F - offset < 0x20; Timer5206Registers *r = &t->timer[i];
    uint32_t address = (i ? 0x3F : 0x1F) - offset;                       /* within the timer's block */
    switch (address) {
    case 0: case 1:
        if (!(r->mode & MODE_RUN) && t->state[i].running) clear(t, i);
        else if (r->mode & MODE_RUN) t->state[i].running = 1;
        t->state[i].divider = (uint32_t)(r->mode >> 8) + 1; break;
    case 4: case 8: break;
    case 0x0C: r->counter = 0; t->state[i].cycles = 0; break;
    case 0x11: r->events &= ~(value & 3); break;                         /* a 1 clears that event */
    default: chip_message("Timer address ? %04X %04X", 0x3F - offset, address);
    }
}

uint8_t timer5206_read8(const Timer5206 *t, uint32_t offset) { return t->bytes[offset]; }
uint16_t timer5206_read16(const Timer5206 *t, uint32_t offset) { return (uint16_t)(t->bytes[offset] << 8 | t->bytes[offset - 1]); }
uint32_t timer5206_read32(const Timer5206 *t, uint32_t offset) { return (uint32_t)timer5206_read16(t, offset) << 16 | timer5206_read16(t, offset - 2); }

void timer5206_write8(Timer5206 *t, uint32_t offset, uint8_t value) { t->bytes[offset] = value; written(t, offset, value); }
void timer5206_write16(Timer5206 *t, uint32_t offset, uint16_t value) {
    t->bytes[offset] = (uint8_t)(value >> 8); t->bytes[offset - 1] = (uint8_t)value; written(t, offset, value);
}
void timer5206_write32(Timer5206 *t, uint32_t offset, uint32_t value) {
    for (uint32_t i = 0; i < 4; i++) t->bytes[offset - i] = (uint8_t)(value >> (24 - 8 * i));
    written(t, offset, value); written(t, offset - 2, value);
}

void timer5206_run(Timer5206 *t, uint32_t cycles) {
    t->sixteenths += cycles;
    for (int i = 0; i < 2; i++) {
        Timer5206Registers *r = &t->timer[i];
        if (!(r->mode & MODE_RUN)) continue;
        switch (r->mode & MODE_CLOCK) {
        case MODE_CLOCK_1: t->state[i].cycles += cycles; break;
        case MODE_CLOCK_16: t->state[i].cycles += t->sixteenths >> 4; break;
        default: chip_message("TMR %d clock src set to %04X", i, r->mode);
        }
        if (t->state[i].cycles < t->state[i].divider) continue;
        r->counter += (uint16_t)(t->state[i].cycles / t->state[i].divider); t->state[i].cycles %= t->state[i].divider;
        if (r->counter <= r->reference) continue;
        if (r->mode & MODE_RESTART) r->counter -= r->reference + 1;
        r->events |= EVENT_REFERENCE;
    }
    t->sixteenths &= 15;
}
