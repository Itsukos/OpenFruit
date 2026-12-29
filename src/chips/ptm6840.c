/* Motorola 6840 programmable timer. See ptm6840.h. */
#include "ptm6840.h"

/* Control register. Bit 0 means something else for each timer: hold all three, choose which one register 0 reaches, divide by 8. */
enum { OWN_BIT = 1, INSIDE_CLOCK = 2, DUAL_8_BIT = 4, NO_START_ON_WRITE = 0x10, COMPARE = 8, SINGLE_SHOT = 0x20, INTERRUPT = 0x40, OUTPUT = 0x80 };
enum { ANY_INTERRUPT = 0x80 };

static int held(const Ptm6840 *p) { return p->timer[0].control & OWN_BIT; }

static void update_status(Ptm6840 *p) {
    if (p->status & p->interrupts_enabled) p->status |= ANY_INTERRUPT; else p->status &= ~ANY_INTERRUPT;
}

static void restart(PtmTimer *t) { t->counter = t->latch; t->output = t->pin = t->single_shot_done = 0; }

void ptm_set_gate(Ptm6840 *p, int timer, uint32_t level) {
    PtmTimer *t = &p->timer[timer];
    if (t->gate == level) return;
    if (!level && !held(p) && !(t->control & COMPARE)) restart(t);
    t->gate = level;
}

static void clock(Ptm6840 *p, PtmTimer *t);

void ptm_clock(Ptm6840 *p, int timer) {
    if (!held(p) && !(p->timer[timer].control & INSIDE_CLOCK)) clock(p, &p->timer[timer]);
}

/* Passes the output on to its pin and to whatever the pin is wired to. */
static void update_pin(Ptm6840 *p, PtmTimer *t) {
    if (!(t->control & OUTPUT)) { t->pin = 0; return; }
    if (t->pin == t->output) return;
    t->pin = t->output;
    if (t->gates) ptm_set_gate(p, (int)t->gates - 1, t->pin);
    if (t->pin) return;
    t->pin_fell = 1;
    if (t->clocks) ptm_clock(p, (int)t->clocks - 1);
}

static void ran_out(Ptm6840 *p, const PtmTimer *t, uint32_t control) { p->status |= t->bit | (control & INTERRUPT ? ANY_INTERRUPT : 0); }

static void clock(Ptm6840 *p, PtmTimer *t) {
    uint32_t control = t->control; int single = (control & (SINGLE_SHOT | COMPARE)) == SINGLE_SHOT;
    if (t->number == 0 && ++t->elapsed >= p->period) { t->rate = t->reloads >> 4; t->elapsed = t->reloads = 0; }
    if (t->gate && !(control & SINGLE_SHOT)) return;
    if (t->number == 2 && control & OWN_BIT) {
        if ((int32_t)++p->prescaler < 8) return;
        p->prescaler = 0;
    }
    if (!(control & DUAL_8_BIT)) {
        if (t->counter) { t->counter--; return; }
        t->counter = t->latch; t->reloads++;
        if (t->single_shot_done) return;
        ran_out(p, t, control); t->output ^= 1; update_pin(p, t);
        if (single && t->output) t->single_shot_done = 1;
        return;
    }
    /* Two 8-bit counters: the low one counts the output's low time and clocks the high one. */
    if (t->counter & 0xFF) { t->counter--; return; }
    if (!(t->counter & 0xFF00)) {
        t->counter = t->latch; t->reloads++; ran_out(p, t, control);
        if (single && t->output) t->single_shot_done = 1;
        if (t->counter & 0xFF) t->output = 0;
        else if (!(t->counter & 0xFF00)) t->output ^= 1;
        update_pin(p, t);
        return;
    }
    t->counter = ((t->counter & 0xFF00) - 0x100) | (t->latch & 0xFF);
    if (!(t->counter & 0xFF00) && !t->single_shot_done) { t->output = 1; update_pin(p, t); }
}

void ptm_run(Ptm6840 *p, int32_t cycles) {
    if (held(p)) return;
    while (cycles--) for (int i = 0; i < 3; i++) if ((p->timer[i].control & (INSIDE_CLOCK | COMPARE)) == INSIDE_CLOCK) clock(p, &p->timer[i]);
}

void ptm_step(Ptm6840 *p) {
    p->pins = 0;
    if (held(p)) return;
    for (int i = 0; i < 3; i++) {
        if ((p->timer[i].control & (INSIDE_CLOCK | COMPARE)) == INSIDE_CLOCK) clock(p, &p->timer[i]);
        p->pins ^= p->timer[i].pin;
    }
}

void ptm_reset(Ptm6840 *p, uint32_t period) {
    for (int i = 0; i < 3; i++) {
        PtmTimer *t = &p->timer[i];
        restart(t); t->counter = t->latch = 0xFFFF; t->gate = 0; t->pin_fell = 0; t->control = i == 0 ? OWN_BIT : 0; t->number = (uint32_t)i; t->bit = 1u << i;
    }
    p->status = p->status_seen = p->interrupts_enabled = p->pins = p->prescaler = 0; p->period = period;
}

uint8_t ptm_read(Ptm6840 *p, uint8_t reg) {
    reg &= 7;
    if (reg == 0) return 0xFF;
    if (reg == 1) { p->status_seen = p->status; return (uint8_t)p->status; }
    if (reg & 1) return (uint8_t)p->low_buffer;
    PtmTimer *t = &p->timer[reg / 2 - 1];
    if (t->bit & p->status_seen) { p->status_seen &= ~t->bit; p->status &= ~t->bit; update_status(p); }
    p->low_buffer = t->counter & 0xFF;
    return (uint8_t)(t->counter >> 8);
}

static void write_control(Ptm6840 *p, PtmTimer *t, uint8_t value) {
    t->control = value;
    if (value & INTERRUPT) p->interrupts_enabled |= t->bit; else p->interrupts_enabled &= ~t->bit;
    if (!(value & OUTPUT)) t->output = t->pin = 0;
    update_status(p);
    if (t->number == 0 && value & OWN_BIT) {
        p->status = 0;
        for (int i = 0; i < 3; i++) { p->timer[i].counter = p->timer[i].latch; p->timer[i].output = p->timer[i].pin = 0; }
    }
}

void ptm_write(Ptm6840 *p, uint8_t reg, uint8_t value) {
    reg &= 7;
    if (reg == 0) { write_control(p, &p->timer[p->timer[1].control & OWN_BIT ? 0 : 2], value); return; }
    if (reg == 1) { write_control(p, &p->timer[1], value); return; }
    if (!(reg & 1)) { p->high_buffer = value; return; }
    PtmTimer *t = &p->timer[reg / 2 - 1];
    t->latch = p->high_buffer << 8 | value;
    if (!(t->control & (NO_START_ON_WRITE | COMPARE))) restart(t);
    p->status &= ~t->bit; update_status(p);
}

void ptm_wire_clock(Ptm6840 *p, int from, int to) { p->timer[from].clocks = (uint32_t)to + 1; }
void ptm_wire_gate(Ptm6840 *p, int from, int to) { p->timer[from].gates = (uint32_t)to + 1; }

uint32_t ptm_sample_rate(const Ptm6840 *p) {
    uint32_t both = ptm_tone(p);
    return both ? both : p->period / (p->timer[0].latch * 2 + 2) >> 3;
}
uint32_t ptm_tone(const Ptm6840 *p) {
    uint32_t high = p->timer[2].latch >> 8, low = (p->timer[2].latch & 0xFF) + 1;
    uint32_t a = high * low + 1, b = p->timer[0].latch * 2 + 2, times = a / b;
    if (a % b * 2 > b) times++;                               /* to the nearest */
    return p->period / ((high + 1) * low) * times >> 3;
}
