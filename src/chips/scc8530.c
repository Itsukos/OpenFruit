/* Zilog 8530 serial chip. See scc8530.h. Written after MFME and checked against it. */
#include "scc8530.h"
enum { RX_READY = 1, ZERO_COUNT = 2, TX_EMPTY = 4 };           /* rr[0] */

void scc_reset_port(Scc8530 *s, uint32_t port) {
    SccPort *p = &s->port[port & 1];
    for (int i = 0; i < 16; i++) p->wr[i] = p->rr[i] = 0;
    p->reg = p->tx_bits = p->dtr = p->rts = p->rts_changed = p->old_wr5 = p->rx_count = 0; p->rr[0] = TX_EMPTY;
}

void scc_reset(Scc8530 *s, uint32_t speed) {
    for (uint32_t i = 0; i < 2; i++) { scc_reset_port(s, i); s->port[i].counter = 0; s->port[i].shift = (uint8_t)(speed * 2); }
    s->speed = speed;
}
void scc_connect(Scc8530 *s) { scc_reset(s, 1); for (int i = 0; i < 2; i++) { s->set_dtr[i] = (ByteCallback){ 0, 0 }; s->sent[i] = (ByteCallback){ 0, 0 }; } }

static uint8_t take_character(SccPort *p) {
    uint8_t v = p->received[0];
    if (p->rx_count) { p->received[0] = p->received[1]; p->received[1] = p->received[2]; if (!--p->rx_count) p->rr[0] &= (uint8_t)~RX_READY; }
    return v;
}
static void send(SccPort *p, uint8_t value) { p->tx_data = value; p->tx_bits = (uint8_t)((p->wr[5] >> 5 & 3) + (p->wr[4] & 1) + (p->wr[4] >> 2 & 1) + 6); p->rr[0] &= (uint8_t)~TX_EMPTY; }

uint8_t scc_read(Scc8530 *s, uint32_t address) {
    SccPort *p = &s->port[~address >> 1 & 1]; uint8_t v = 0;
    if (address & 1) return take_character(p);
    switch (p->reg) {
    case 0: case 1: case 3: case 10: v = p->rr[p->reg]; break;
    case 2: v = p == s->port ? p->wr[2] : 0; break;           /* port B would give the vector */
    case 8: v = take_character(p); break;
    case 12: case 13: case 15: v = p->wr[p->reg]; break;
    }
    p->reg = 0; return v;
}

void scc_write(Scc8530 *s, uint32_t address, uint8_t value) {
    static const uint8_t shifts[4] = { 1, 5, 6, 7 };          /* 1, 16, 32 or 64 clocks a bit */
    uint32_t port = ~address >> 1 & 1; SccPort *p = &s->port[port]; uint8_t reg = p->reg & 15;
    if (address & 1) { send(p, value); return; }
    p->wr[reg] = value; p->reg = 0;
    switch (reg) {
    case 0:
        p->reg = value & 7;
        if ((value >> 3 & 7) == 1) p->reg |= 8;
        if ((value >> 3 & 7) == 5) p->rr[0] &= (uint8_t)~TX_EMPTY;
        break;
    case 4: p->shift = (uint8_t)(shifts[value >> 6] * s->speed); break;
    case 5:
        p->reg = 5; p->dtr = value >> 7; p->rts = value >> 1 & 1;
        if ((p->old_wr5 ^ value) & 0x80 && s->set_dtr[port].fn) s->set_dtr[port].fn(s->set_dtr[port].to, p->dtr);
        if ((p->old_wr5 ^ value) & 2) p->rts_changed = 1;
        p->old_wr5 = p->wr[5]; p->reg = 0; break;
    case 8: send(p, value); break;
    case 9:
        if (value >> 6 == 1) scc_reset_port(s, 1); else if (value >> 6 == 2) scc_reset_port(s, 0); else if (value >> 6 == 3) scc_reset(s, s->speed);
        p->reg = 0; break;
    }
}

void scc_run(Scc8530 *s, uint8_t cycles) {
    for (int i = 0; i < 2; i++) {
        SccPort *p = &s->port[i]; uint8_t count;
        if ((p->wr[14] & 3) != 3) continue;
        p->elapsed += cycles; count = (uint8_t)(p->elapsed >> (p->shift & 31));
        if (!count) continue;
        p->elapsed &= (uint8_t)((1u << (p->shift & 31)) - 1); p->counter = (int16_t)(p->counter - count);
        if (p->counter > 0) continue;
        p->counter = (int16_t)(p->counter + (p->wr[12] | p->wr[13] << 8)); p->rr[0] |= ZERO_COUNT;
        if ((p->wr[11] & 0x18) == 0x10 && p->wr[5] & 8 && p->tx_bits && !--p->tx_bits) {
            p->rr[0] |= TX_EMPTY;
            if (s->sent[i].fn) s->sent[i].fn(s->sent[i].to, p->tx_data);
        }
    }
}

uint8_t scc_interrupt_wanted(const Scc8530 *s) {
    if (!(s->port[0].wr[9] & 8)) return 0;
    for (const SccPort *p = s->port; p < s->port + 2; p++) if ((p->wr[1] & 2 && p->rr[0] & TX_EMPTY) || ((p->wr[1] & 0x18) == 0x18 && p->rr[0] & RX_READY)) return 1;
    return 0;
}

void scc_receive(Scc8530 *s, uint32_t port, uint8_t value) {
    SccPort *p = &s->port[port & 1];
    if (p->rx_count < 3) { p->received[p->rx_count++] = value; p->rr[0] |= RX_READY; }
}

uint8_t scc_next_bit(Scc8530 *s, uint32_t port) {
    SccPort *p = &s->port[port & 1]; uint8_t bit;
    if ((p->wr[11] & 0x18) != 8 || !(p->wr[5] & 8) || !p->tx_bits) return 1;
    bit = p->tx_bits == 1 ? 1 : p->tx_bits > 9 ? 0 : p->tx_data >> (9 - p->tx_bits) & 1;      /* the last is the stop bit, the first of ten the start bit */
    if (!--p->tx_bits) p->rr[0] |= TX_EMPTY;
    return bit;
}
