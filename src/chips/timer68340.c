/* The timers of a 68340. See timer68340.h. */
#include "timer68340.h"

enum { CONTROL_RUN = 0x8000, CONTROL_INTERRUPTS = 0x7000, CONTROL_CLOCK = 0xB00, CLOCK_PROCESSOR = 0x200, CLOCK_OUTSIDE = 0x300, CONTROL_PRESCALE = 0x400 };
enum { STATUS_ANY = 0x8000, STATUS_TIMEOUT = 0x4000, STATUS_COMPARE = 0x1000, STATUS_ON = 0x400, STATUS_OUTPUT = 0x200, STATUS_COMPARED = 0x100 };
enum { OUTPUT_TOGGLES = 1, OUTPUT_OFF = 2, OUTPUT_ON = 3 };
enum { MODE_SQUARE = 1, MODE_VARIABLE = 2 };
static const uint8_t prescale[8] = { 8, 1, 2, 3, 4, 5, 6, 7 };

void timer68340_reset(Timer68340 *t, int keep_module) {
    for (int i = 0; i < 2; i++) {
        Timer68340Registers *r = &t->timer[i]; r->interrupt = 15; r->control = 0; r->status = 0xFF; r->counter = 0; r->preload1 = r->preload2 = 0xFFFF; r->compare = 0; if (!keep_module) r->module = 0x80;
        t->state[i].unknown_11 = t->state[i].second_half = t->state[i].duty = 0; t->state[i].cycles = t->state[i].mode = 0; t->state[i].prescaler = 0xFF; t->state[i].shift = t->state[i].remainder = 1;
    }
}

static void update_status(Timer68340Registers *r) { if (r->status & r->control & CONTROL_INTERRUPTS) r->status |= STATUS_ANY; else r->status &= ~STATUS_ANY; }
static uint8_t duty(const Timer68340Registers *r) { uint32_t both = (uint32_t)r->preload1 + r->preload2; return both ? (uint8_t)(r->preload1 * 0xFFu / both) : 0; }      /* MFME stops with an error if both are 0 */

static void control_written(Timer68340 *t, int i) {
    Timer68340Registers *r = &t->timer[i]; uint16_t c = r->control; t->state[i].mode = c >> 2 & 7;
    if (!(c & (CONTROL_PRESCALE | 0x100))) t->state[i].shift = 1; else if ((c & (CONTROL_PRESCALE | 0x100)) == CONTROL_PRESCALE) t->state[i].shift = prescale[c >> 5 & 7];
    t->state[i].remainder = (1u << (t->state[i].shift & 31)) - 1; update_status(r);
    if ((c & (CONTROL_RUN | 0xA00)) == (CONTROL_RUN | CLOCK_PROCESSOR)) r->status |= STATUS_ON; else r->status &= ~STATUS_ON;
    if (c & CONTROL_RUN) return;
    switch (c & 3) {
    case OUTPUT_TOGGLES: t->state[i].output = t->state[i].second_half = 0; break;
    case OUTPUT_OFF: t->state[i].output = 0; break;
    case OUTPUT_ON: t->state[i].output = 1; break;
    }
}

/* Acts on a write that has already been stored. */
static void written(Timer68340 *t, uint32_t offset) {
    int i = 0x7F - offset >= 0x40 ? 0 : 1; uint32_t address = ((i ? 0x7F : 0x3F) - offset) & 0xFE;
    if (address == 6) control_written(t, i); else if (address == 0xC || address == 0xE) t->state[i].duty = duty(&t->timer[i]);
}

uint8_t timer68340_read8(const Timer68340 *t, uint32_t offset) { return t->bytes[offset]; }
uint16_t timer68340_read16(const Timer68340 *t, uint32_t offset) { return (uint16_t)(t->bytes[offset] << 8 | t->bytes[offset - 1]); }
uint32_t timer68340_read32(const Timer68340 *t, uint32_t offset) { return (uint32_t)timer68340_read16(t, offset) << 16 | timer68340_read16(t, offset - 2); }

static void put16(Timer68340 *t, uint32_t offset, uint16_t value) { t->bytes[offset] = (uint8_t)(value >> 8); t->bytes[offset - 1] = (uint8_t)value; }
void timer68340_write8(Timer68340 *t, uint32_t offset, uint8_t value) { t->bytes[offset] = value; written(t, offset); }
void timer68340_write16(Timer68340 *t, uint32_t offset, uint16_t value) {
    int i = offset >= 0x40; Timer68340Registers *r = &t->timer[i];
    if ((offset & 0x3F) == 0x39) {                                       /* starting and stopping */
        if (r->control & CONTROL_RUN) { if (!(value & CONTROL_RUN)) { r->status |= 0xFF; r->counter = 0; r->status &= ~STATUS_COMPARED; } }
        else if (value & CONTROL_RUN) { r->counter = r->preload1; t->state[i].cycles = 0; }
    } else if ((offset & 0x3F) == 0x37) {                                /* writing a 1 clears that interrupt */
        value = r->status & ~(value & CONTROL_INTERRUPTS); value = r->control & value & CONTROL_INTERRUPTS ? value | STATUS_ANY : value & ~STATUS_ANY;
    }
    put16(t, offset, value); written(t, offset);
}
void timer68340_write32(Timer68340 *t, uint32_t offset, uint32_t value) { put16(t, offset, (uint16_t)(value >> 16)); put16(t, offset - 2, (uint16_t)value); written(t, offset); written(t, offset + 2); }

static void set_output(Timer68340 *t, int i, int on) { t->state[i].output = (uint8_t)on; if (on) t->timer[i].status |= STATUS_OUTPUT; else t->timer[i].status &= ~STATUS_OUTPUT; }

/* Counts from preload1 to 0. */
static void square(Timer68340 *t, int i, uint32_t cycles) {
    Timer68340Registers *r = &t->timer[i]; t->state[i].cycles += cycles; uint32_t steps = t->state[i].cycles >> (t->state[i].shift & 31); if (!steps) return;
    int32_t counter = (int32_t)(r->counter - steps); t->state[i].cycles &= t->state[i].remainder;
    if (counter <= r->compare) r->status |= STATUS_COMPARE | STATUS_COMPARED;
    if (counter < 1) {
        r->status |= STATUS_TIMEOUT; r->status &= ~STATUS_COMPARED;
        switch (r->control & 3) {
        case OUTPUT_TOGGLES: set_output(t, i, !t->state[i].output); break;
        case OUTPUT_OFF: set_output(t, i, 0); break;
        case OUTPUT_ON: set_output(t, i, 1); break;
        }
        int32_t reload = r->preload1 ? r->preload1 : 0x10000; counter += (reload - counter) / reload * reload;      /* MFME never ends if preload1 is 0 */
    }
    r->counter = (uint16_t)counter; update_status(r);
}
/* Counts from preload1 and preload2 in turn, so the output can be on for part of the time. */
static void variable(Timer68340 *t, int i, uint32_t cycles) {
    Timer68340Registers *r = &t->timer[i]; uint32_t shift = t->state[i].shift & 31; t->state[i].cycles += cycles;
    while (t->state[i].cycles >> shift) {
        r->counter--; t->state[i].cycles -= 1u << shift; if (r->counter != r->compare && r->counter) continue;
        if (r->counter == r->compare) r->status |= STATUS_COMPARE | STATUS_COMPARED;
        if (!r->counter) { r->status |= STATUS_TIMEOUT; r->status &= ~STATUS_COMPARED; r->counter = t->state[i].second_half ? r->preload2 : r->preload1; t->state[i].second_half = !t->state[i].second_half; r->status ^= STATUS_OUTPUT; }
        update_status(r);
    }
}
static void run(Timer68340 *t, int i, uint32_t clock, uint32_t cycles, uint32_t variable_cycles) {
    Timer68340Registers *r = &t->timer[i]; if (!(r->status & STATUS_ON) || (r->control & CONTROL_CLOCK) != clock) return;
    if (t->state[i].mode != MODE_SQUARE && t->state[i].mode != MODE_VARIABLE) return;
    if (!r->counter) r->counter = r->preload1;
    if (t->state[i].mode == MODE_SQUARE) square(t, i, cycles); else variable(t, i, variable_cycles);
}
void timer68340_run(Timer68340 *t, uint32_t cycles) { run(t, 0, CLOCK_PROCESSOR, cycles, cycles); run(t, 1, CLOCK_PROCESSOR, cycles, cycles); }
void timer68340_clock(Timer68340 *t, uint32_t cycles) {
    Timer68340Registers *r = &t->timer[0]; if ((r->control & CONTROL_CLOCK) == CLOCK_OUTSIDE) r->status = (uint16_t)((r->status & 0xFF00) | --t->state[0].prescaler);
    run(t, 0, CLOCK_OUTSIDE, cycles, 1);
}
