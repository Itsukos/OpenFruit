/* The chips that go with the Z80. See z80_family.h. Written after MFME and checked against it. */
#include "z80_family.h"

/* CTC. MFME has no counter mode: every channel counts cycles. */
enum { RESET = 2, CONSTANT_NEXT = 4, PRESCALE_256 = 0x20, INTERRUPTS = 0x80 };

void z80ctc_reset(Z80Ctc *c) {
    for (Z80CtcChannel *t = c->channel; t < c->channel + 4; t++) { t->control = RESET; t->constant = 0; t->counter = 0; t->interrupt = 0; t->elapsed = 0; t->shift = 4; t->mask = 15; }
}

void z80ctc_write(Z80Ctc *c, uint32_t channel, uint8_t value) {
    Z80CtcChannel *t = &c->channel[channel & 3];
    if (t->control & CONSTANT_NEXT) {
        t->constant = value ? value : 0x100; t->control &= ~(uint32_t)CONSTANT_NEXT;
        if (t->control & RESET) { t->counter = (int32_t)t->constant; t->control &= ~(uint32_t)RESET; }
    } else if (value & 1) {
        t->control = value; t->shift = value & PRESCALE_256 ? 8 : 4; t->mask = (1u << t->shift) - 1;
        if (value & RESET) t->interrupt = t->elapsed = 0;
    } else if (!(channel & 3)) c->vector = value & 0xF8;
}

uint32_t z80ctc_read(const Z80Ctc *c, uint32_t channel) { return (uint32_t)c->channel[channel & 3].counter; }

void z80ctc_run(Z80Ctc *c, int32_t cycles) {
    for (Z80CtcChannel *t = c->channel; t < c->channel + 4; t++) {
        if (t->control & RESET) continue;
        t->elapsed += (uint32_t)cycles;
        uint32_t count = t->elapsed >> (t->shift & 31);
        if (!count) continue;
        t->elapsed &= t->mask; t->counter -= (int32_t)count;
        if (t->counter > 0) continue;
        if (t->control & INTERRUPTS && !(t->interrupt & 2)) t->interrupt |= 1;
        t->counter += (int32_t)t->constant;
    }
}

/* The first channel that wants an interrupt or is handling one goes before the others. */
static int first(const Z80Ctc *c) { int i = 0; while (i < 4 && !c->channel[i].interrupt) i++; return i; }
uint32_t z80ctc_interrupt_wanted(const Z80Ctc *c) { int i = first(c); return i < 4 && (c->channel[i].interrupt & 3) == 1 ? c->channel[i].interrupt : 0; }
uint32_t z80ctc_acknowledge(Z80Ctc *c) {
    int i = first(c);
    if (i == 4) return c->vector;
    if (c->channel[i].interrupt & 1) c->channel[i].interrupt = 2;
    return c->vector + 2 * (uint32_t)i;
}
void z80ctc_return(Z80Ctc *c) { for (int i = 0; i < 4; i++) if (c->channel[i].interrupt & 2) { c->channel[i].interrupt &= ~2u; return; } }

/* PIO */
enum { OUT, IN, BOTH, BITS, DIRECTIONS_NEXT = 0x13 };
enum { MASK_NEXT = 0x10, HIGH = 0x20, ALL = 0x40 };

static void update_interrupt(Z80Pio *p, uint32_t i) {
    uint32_t control = p->control[i], mask = p->mask[i]; int wanted = 0;
    if (control & 0x80) {
        if (p->mode[i] != BITS) wanted = !p->ready[i];
        else {
            uint32_t bits = p->in[i] & p->directions[i] & ~mask;
            if (!(control & HIGH)) bits ^= mask;
            wanted = control & ALL ? bits == mask : !bits;
            if (i && p->mode[0] == BOTH && !p->ready[i]) wanted = 1;
        }
    }
    p->interrupt[i] = (p->interrupt[i] & ~1u) | (uint32_t)wanted;
}

void z80pio_reset(Z80Pio *p) {
    for (int i = 0; i < 2; i++) { p->mask[i] = 0xFF; p->control[i] = 0; p->mode[i] = IN; p->directions[i] = 1; p->changed[i] = 0; p->out[i] = 0; p->interrupt[i] = 0; p->unknown_58[i] = 0; }
}

void z80pio_write(Z80Pio *p, uint32_t reg, uint8_t value) {
    uint32_t i = reg & 1, kind = value & 15;
    p->written[0] = p->written[1] = 0; p->changed[0] = p->changed[1] = 0;
    if (!(reg & 2)) {
        p->changed[i] = p->out[i] ^ value; p->written[i] = 1; p->out[i] = value;
        if (p->mode[i] == OUT || p->mode[i] == BOTH) update_interrupt(p, i);
        return;
    }
    if (p->mode[i] == DIRECTIONS_NEXT) { p->directions[i] = value; p->mode[i] = BITS; return; }
    if (p->control[i] & MASK_NEXT) { p->mask[i] = value; p->control[i] &= ~(uint32_t)MASK_NEXT; return; }
    if (kind == 3) { p->control[i] = (p->control[i] & ~0x80u) | (value & 0x80u); chip_message("PIO int enable %02x chan %d", value & 0x80u, i); }
    else if (kind == 7) { p->control[i] = value & 0xF0; p->mask[i] = 0; }
    else if (kind == 15) p->mode[i] = value >> 6 == BITS ? DIRECTIONS_NEXT : value >> 6;
    else if (!(value & 1)) p->vector[i] = value;
    update_interrupt(p, i);
}

uint32_t z80pio_read(Z80Pio *p, uint32_t reg) {
    uint32_t i = reg & 1;
    if (reg & 2) return 0;
    switch (p->mode[i]) {
    case OUT: return p->out[i];
    case IN: case BOTH: update_interrupt(p, i); return p->in[i];
    case BITS: return (p->in[i] & p->directions[i]) | (p->out[i] & ~p->directions[i]);
    }
    return 0;
}

/* SIO. It has no interrupts here. */
enum { RECEIVED = 1, TX_EMPTY = 4 };                           /* rr[0] */

void z80sio_reset_port(Z80Sio *s, uint32_t port) {
    Z80SioPort *p = &s->port[port & 1];
    for (int i = 0; i < 8; i++) p->wr[i] = 0;
    for (int i = 0; i < 3; i++) p->received[i] = 0;
    p->tx_count = p->rx_count = p->tx_left = p->rx_left = p->tx_time = p->rx_time = 0; p->rr[0] = TX_EMPTY; p->rr[1] = 0; p->lines = 0;
}
void z80sio_reset(Z80Sio *s) { z80sio_reset_port(s, 0); z80sio_reset_port(s, 1); }

static void set_times(const Z80Sio *s, Z80SioPort *p) {
    int32_t divider = p->wr[4] >> 6 ? 8 << (p->wr[4] >> 6) : 1, extra = (p->wr[4] & 1) + (p->wr[4] >> 2 & 3) + 6;
    int32_t rx_rate = p->rx_clock / divider, tx_rate = p->tx_clock / divider;
    p->rx_time = rx_rate ? s->clock * ((p->wr[3] >> 6) + extra) / rx_rate : 0; p->tx_time = tx_rate ? s->clock * ((p->wr[5] >> 5 & 3) + extra) / tx_rate : 0;
}

void z80sio_write(Z80Sio *s, uint32_t reg, uint8_t value) {
    Z80SioPort *p = &s->port[reg & 1];
    if (reg & 2) {
        uint8_t to = p->wr[0] & 7;
        if (to) { p->wr[to] = value; if (to >= 3 && to <= 5) set_times(s, p); p->wr[0] = 0; return; }
        p->wr[0] = value & 7;
        if ((value >> 3 & 7) == 2) p->rr[0] = (p->rr[0] & 0xD7) | p->lines;
        if ((value >> 3 & 7) == 3) z80sio_reset_port(s, reg);
        return;
    }
    if (p->tx_count > 1) { chip_message("SIO chan %d char lost %02x", reg & 1, (uint32_t)value); return; }
    p->tx_next = value;
    if (!p->tx_left) { p->tx_left = p->tx_time; p->tx_now = value; } else p->rr[0] &= (uint8_t)~TX_EMPTY;
    p->tx_count++;
}

uint8_t z80sio_read(Z80Sio *s, uint32_t reg) {
    Z80SioPort *p = &s->port[reg & 1]; uint8_t v;
    if (reg & 2) { v = p->rr[p->wr[0] & 7]; p->wr[0] = 0; return v; }
    v = p->received[0]; p->received[0] = p->received[1]; p->received[1] = p->received[2];
    if (p->rx_count && !--p->rx_count) p->rr[0] &= (uint8_t)~RECEIVED;
    return v;
}

void z80sio_receive(Z80Sio *s, uint8_t value) {
    Z80SioPort *p = &s->port[0];
    if (p->rx_count < 3) { p->received[p->rx_count++] = value; p->rr[0] |= RECEIVED; }
}

void z80sio_run(Z80Sio *s, int32_t cycles) {
    for (Z80SioPort *p = s->port; p < s->port + 2; p++) {
        if (p->tx_left && (p->tx_left -= cycles) < 1) {
            p->sent = 1; p->sent_character = p->tx_now;
            if (--p->tx_count) { p->tx_now = p->tx_next; p->tx_left += p->tx_time; } else { p->tx_left = 0; p->rr[0] |= TX_EMPTY; }
        }
        if (p->rx_left && (p->rx_left -= cycles) < 1) p->rx_left = 0;
    }
}

void z80sio_set_lines(Z80Sio *s, uint8_t lines) {
    for (int i = 0; i < 2; i++, lines >>= 2) s->port[i].lines = (uint8_t)((s->port[i].lines & 0xD7) | (lines & 1) << 3 | (lines & 2) << 4);
}
void z80sio_set_clock(Z80Sio *s, uint32_t port, int32_t clock, int32_t serial_clock) { s->port[port & 1].tx_clock = s->port[port & 1].rx_clock = serial_clock; s->clock = clock; }
