/* What is inside an HD6303 besides the processor. See hd6303.h. Names of registers are those of Hitachi's manual. */
#include "hd6303.h"

enum { OVERFLOW = 0x20, MATCH1 = 0x40, MATCH2 = 0x20, TIMER2_ON = 0x10, TIMER2_MATCH = 0x80 };      /* timers */
enum { TX_EMPTY = 0x20, RX_FULL = 0x80 };                     /* TRCSR1 */
enum { RAM_START = 0x40, RAM_END = 0x140, RAM_ON = 0x40, REGISTERS = 0x28, CHARACTER_TIME = 2000 };

void hd6303_reset(Hd6303 *h) {
    h->waiting = h->unknown_001[0] = h->unknown_001[1] = 0; h->direction1 = 0xFE; h->direction2 = 0;
    h->ram_control |= RAM_ON; h->direction_x = 0xFE; h->port_x = 0;
    h->timer1_control = h->counter[0] = h->counter[1] = h->capture[0] = h->capture[1] = h->timer1_control2 = 0;
    h->compare1[0] = h->compare1[1] = h->compare2[0] = h->compare2[1] = 0xFF;
    h->rate = 0; h->serial_control = TX_EMPTY; h->rx_data = h->tx_data = 0; h->control5 = 0xF8; h->direction6 = 0; h->port6 = 0xFF;
    h->timer2_control = h->timer2 = 0; h->timer2_limit = 0xFF; h->serial_control2 = 0x28; h->direction7 = 0; h->control6 = 7;
    h->tx_wait = h->rx_wait = 0; h->timer2_wait = h->timer2_divider = 1; h->sent_ready = 0;
}

static int finished(int32_t *wait, uint32_t cycles) {
    if (!*wait || (*wait -= (int32_t)cycles) > 0) return 0;
    *wait = 0; return 1;
}

void hd6303_run(Hd6303 *h, uint32_t cycles) {
    if (finished(&h->tx_wait, cycles)) { h->sent_ready = 1; h->serial_control |= TX_EMPTY; }
    if (finished(&h->rx_wait, cycles)) h->serial_control |= RX_FULL;
    while (cycles--) {
        if (!++h->counter[1] && !++h->counter[0]) h->timer1_control |= OVERFLOW;
        if (h->counter[1] == h->compare1[1] && h->counter[0] == h->compare1[0]) { h->timer1_control |= MATCH1; h->timer1_control2 |= MATCH1; }
        if (h->counter[1] == h->compare2[1] && h->counter[0] == h->compare2[0]) h->timer1_control2 |= MATCH2;
        if (!(h->timer2_control & TIMER2_ON) || --h->timer2_wait) continue;
        h->timer2_wait = h->timer2_divider;
        if (++h->timer2 == h->timer2_limit) { h->timer2 = 0; h->timer2_control |= TIMER2_MATCH; }
    }
}

void hd6303_receive(Hd6303 *h, uint8_t value) { h->rx_data = value; h->rx_wait = CHARACTER_TIME; }

static int in_ram(const Hd6303 *h, uint32_t a) { return a >= RAM_START && a < RAM_END && h->control5 & RAM_ON; }

uint8_t hd6303_read(Hd6303 *h, uint32_t a, uint8_t *inside, const Hd6303Host *host, void *to) {
    *inside = 1;
    if (in_ram(h, a)) return h->ram[a - RAM_START];
    if (a < REGISTERS) switch (a) {
    case 0x01: case 0x13: case 0x16: case 0x1F: case 0x20: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: return 0xFF;      /* can only be written, or not used. MFME gives whatever was left in a register of the computer */
    case 0x03: return host->read_port(to, 2);
    case 0x08: return h->timer1_control;
    case 0x09: return h->counter[0];
    case 0x0A: h->timer1_control &= ~OVERFLOW; return h->counter[1];
    case 0x0B: case 0x0C: return h->compare1[a - 0x0B];
    case 0x0D: case 0x0E: return h->capture[a - 0x0D];
    case 0x0F: return h->timer1_control2;
    case 0x10: return h->rate;
    case 0x11: return h->serial_control;
    case 0x12: h->serial_control &= ~RX_FULL; return h->rx_data;
    case 0x14: return h->control5;
    case 0x15: return host->read_port(to, 5);
    case 0x17: h->control6 &= 0x7F; return host->read_port(to, 6);
    case 0x19: case 0x1A: return h->compare2[a - 0x19];
    case 0x1B: return h->timer2_control;
    case 0x1C: return h->timer2_limit;
    case 0x1D: return h->timer2;
    case 0x1E: return (h->serial_control2 & 0x1F) | (h->serial_control & 0xE0);
    case 0x21: return h->control6;
    }
    *inside = a < REGISTERS; return host->read(to, a);
}

static void write_port(uint8_t *port, uint32_t number, uint8_t value, const Hd6303Host *host, void *to) { host->write_port(to, number, value, *port ^ value); *port = value; }

void hd6303_write(Hd6303 *h, uint32_t a, uint8_t value, uint8_t *inside, const Hd6303Host *host, void *to) {
    *inside = 1;
    if (in_ram(h, a)) { h->ram[a - RAM_START] = value; return; }
    if (a < REGISTERS) switch (a) {
    case 0x01: h->direction2 = value; return;
    case 0x03: write_port(&h->port2, 2, value, host, to); return;
    case 0x08: h->timer1_control = (h->timer1_control & 0xE0) | (value & 0x1F); return;
    case 0x09: h->counter_high = value; h->counter[0] = 0xFF; h->counter[1] = 0xF8; return;      /* the counter changes when the low byte comes */
    case 0x0A: h->counter[0] = h->counter_high; h->counter[1] = value; return;
    case 0x0B: case 0x0C: h->compare1[a - 0x0B] = value; h->timer1_control &= ~MATCH1; h->timer1_control2 &= ~MATCH1; return;
    case 0x0D: case 0x0E: case 0x12: case 0x1F: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: return;
    case 0x0F: h->timer1_control2 = (h->timer1_control2 & 0xF0) | (value & 0x0F); return;
    case 0x10: h->rate = value; return;
    case 0x11: h->serial_control = (h->serial_control & 0xE0) | (value & 0x1F); return;
    case 0x13: h->tx_data = h->sent = value; h->serial_control &= ~TX_EMPTY; h->tx_wait = CHARACTER_TIME; return;
    case 0x14: h->control5 = value; return;
    case 0x15: write_port(&h->port5, 5, value, host, to); return;
    case 0x16: h->direction6 = value; return;
    case 0x17: h->control6 &= 0x7F; write_port(&h->port6, 6, value, host, to); return;
    case 0x19: case 0x1A: h->compare2[a - 0x19] = value; h->timer1_control2 &= ~MATCH2; return;
    case 0x1B: {
        static const uint8_t dividers[4] = { 1, 8, 128, 0 };  /* 3: a clock from outside. MFME keeps the old divider */
        h->timer2_control = value & 0x7F; if (dividers[value & 3]) h->timer2_divider = dividers[value & 3];
        return;
    }
    case 0x1C: h->timer2_limit = value; return;
    case 0x1D: h->timer2 = value; return;
    case 0x1E: h->serial_control2 = (h->serial_control2 & 0xE0) | (value & 0x1F); return;
    case 0x20: h->direction7 = value; return;
    case 0x21: h->control6 = value & 0x7F; return;
    }
    host->write(to, a, value); *inside = 0;
}
