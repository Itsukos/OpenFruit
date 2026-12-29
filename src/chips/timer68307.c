/* The timers and watchdog of a 68307. See timer68307.h. */
#include "timer68307.h"

enum { MODE_RUN = 1, MODE_CLOCK = 6, MODE_CLOCK_1 = 2, MODE_CLOCK_16 = 4, MODE_RESTART = 8 };
enum { EVENT_REFERENCE = 2, WATCHDOG_ON = 1 };

static void clear(Timer68307 *t, int i) {
    Timer68307Registers *r = &t->timer[i];
    r->mode = r->capture = r->counter = r->events = 0; r->reference = r->watchdog_reference = r->watchdog_counter = 0xFFFF;
    t->state[i].running = 0; t->state[i].cycles = 0;
}

void timer68307_reset(Timer68307 *t) {
    for (int i = 0; i < 2; i++) { clear(t, i); t->state[i].divider = 1; }
    t->watchdog_cycles = t->sixteenths = t->watchdog_ticks = 0; t->watchdog_expired = 0;
}

/* Acts on a write that has already been stored. */
static void written(Timer68307 *t, uint32_t offset, uint32_t value) {
    int i = 0x1F - offset < 0x10; Timer68307Registers *r = &t->timer[i];
    uint32_t address = ((i ? 0x1F : 0x0F) - offset) & 0xFE;              /* within the block */
    switch (address) {
    case 0x0: t->state[i].divider = (uint32_t)(r->mode >> 8) + 1; if (!(r->mode & MODE_RUN)) clear(t, i); break;
    case 0x2: case 0x4: break;
    case 0x6: r->counter = 0; t->state[i].cycles = 0; break;
    case 0x8: r->events &= ~(value & 3); break;                          /* a 1 clears that event */
    case 0xA: if (!(r->watchdog_reference & WATCHDOG_ON)) r->watchdog_counter = 0xFFFF; break;
    case 0xC: r->watchdog_counter = 0; t->watchdog_ticks = t->watchdog_cycles = 0; break;
    default: chip_message("Timer address ? %04X", address);
    }
}

uint8_t timer68307_read8(const Timer68307 *t, uint32_t offset) { return t->bytes[offset]; }
uint16_t timer68307_read16(const Timer68307 *t, uint32_t offset) { return (uint16_t)(t->bytes[offset] << 8 | t->bytes[offset - 1]); }
uint32_t timer68307_read32(const Timer68307 *t, uint32_t offset) { return (uint32_t)timer68307_read16(t, offset) << 16 | timer68307_read16(t, offset - 2); }

void timer68307_write8(Timer68307 *t, uint32_t offset, uint8_t value) {
    if (offset != 6) t->bytes[offset] = value;                           /* the first timer's events are only cleared, never set. MFME forgets the second's */
    written(t, offset, value);
}
void timer68307_write16(Timer68307 *t, uint32_t offset, uint16_t value) {
    t->bytes[offset] = (uint8_t)(value >> 8); t->bytes[offset - 1] = (uint8_t)value; written(t, offset, value);
}
void timer68307_write32(Timer68307 *t, uint32_t offset, uint32_t value) {
    for (uint32_t i = 0; i < 4; i++) t->bytes[offset - i] = (uint8_t)(value >> (24 - 8 * i));
    written(t, offset, value); written(t, offset - 2, value);
}

/* The watchdog's registers are in the second block. MFME counts up in the first one instead, so its watchdog never expires.
   Kept as it is until we can check what a correct one does to the games. */
static void run_watchdog(Timer68307 *t, uint32_t cycles) {
    if (!(t->timer[1].watchdog_reference & WATCHDOG_ON)) return;
    t->watchdog_cycles += cycles;
    if (t->watchdog_cycles < 16) return;
    t->watchdog_ticks += t->watchdog_cycles >> 4; t->watchdog_cycles &= 15;
    if (t->watchdog_ticks <= 0x100) return;
    t->watchdog_ticks &= 0xFF; t->timer[0].watchdog_counter++;
    if (t->timer[1].watchdog_counter == (t->timer[1].watchdog_reference & ~WATCHDOG_ON)) t->watchdog_expired = 1;
}

void timer68307_run(Timer68307 *t, uint32_t cycles) {
    t->sixteenths += cycles; uint32_t slow = t->sixteenths >> 4; t->sixteenths &= 15;
    run_watchdog(t, cycles);
    for (int i = 0; i < 2; i++) {
        Timer68307Registers *r = &t->timer[i]; uint32_t clock = r->mode & MODE_CLOCK;
        if (!(r->mode & MODE_RUN) || (clock != MODE_CLOCK_1 && clock != MODE_CLOCK_16)) continue;
        t->state[i].cycles += clock == MODE_CLOCK_1 ? cycles : slow;
        if (t->state[i].cycles < t->state[i].divider) continue;
        r->counter += (uint16_t)(t->state[i].cycles / t->state[i].divider); t->state[i].cycles %= t->state[i].divider;
        if (r->counter < r->reference) continue;
        if (r->mode & MODE_RESTART) r->counter -= r->reference;
        r->events |= EVENT_REFERENCE;
    }
}
