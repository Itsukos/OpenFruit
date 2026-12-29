/* Motorola 68681 dual serial port. See duart68681.h. */
#include "duart68681.h"

typedef Duart68681 Duart;
enum { A, B };                                        /* the two channels */
enum { MR1_BITS = 3, MR1_NO_PARITY = 0x10, MR2_LONG_STOP = 8 };
enum { SR_RX_READY = 1, SR_RX_FULL = 2, SR_TX_READY = 4, SR_TX_EMPTY = 8 };
enum { ISR_TX = 1, ISR_RX = 2, ISR_BREAK = 4, ISR_COUNTER = 8, ISR_INPUT_CHANGE = 0x80 };   /* channel B's are 4 bits higher */
enum { ACR_BAUD_SET = 0x80, ACR_CLOCK = 0x70, ACR_COUNTER_X1_16 = 0x30, ACR_INPUT_CHANGE = 0x0F };
/* Things in progress. The machine's main loop looks at these to know what to count down. */
enum { BUSY_SENDING = 1, BUSY_RX = 4, BUSY_TX = 0x10, BUSY_COUNTER = 0x40 };                                    /* channel B's RX and TX are one bit higher */
#define CRYSTAL 3686400

static const int32_t baud_rates[2][16] = {
    {50, 110, 134, 200, 300, 600, 1200, 1050, 2400, 4800, 7200, 9600, 38400, 0, 16, 1},
    {75, 110, 134, 150, 300, 600, 1200, 2000, 2400, 4800, 1800, 9600, 19200, 0, 16, 1},
};

static void set_baud(Duart *d, int ch) { d->baud[ch] = baud_rates[(d->acr & ACR_BAUD_SET) != 0][d->csr[ch] & 15]; }

/* How long one character takes: data bits, parity, and start and stop bits. */
void duart_update_timing(Duart *d) {
    for (int ch = A; ch <= B; ch++) {
        if (!d->baud[ch]) continue;
        int bits = 7 + (d->mr1[ch] & MR1_BITS) + !(d->mr1[ch] & MR1_NO_PARITY) + !!(d->mr2[ch] & MR2_LONG_STOP);
        d->character_cycles[ch] = CRYSTAL / d->baud[ch] * bits * d->cycles_per_clock;
    }
}

static void disable_tx(Duart *d, int ch) {
    d->tx_enabled[ch] = 0; d->busy &= ~(BUSY_TX << ch); d->isr &= ~(ISR_TX << 4 * ch); d->sr[ch] &= ~(SR_TX_READY | SR_TX_EMPTY);
}

static void command(Duart *d, int ch, uint8_t value) {
    d->cr[ch] = value;
    if (value & 1) d->rx_enabled[ch] = 1;
    if (value & 2) d->rx_enabled[ch] = 0;
    if (value & 4 && !d->tx_enabled[ch]) { d->tx_enabled[ch] = 1; d->isr |= ISR_TX << 4 * ch; d->sr[ch] |= SR_TX_READY | SR_TX_EMPTY; }
    if (value & 8) disable_tx(d, ch);
    switch (value >> 4 & 7) {
    case 1: d->mode_second[ch] = 0; break;
    case 2: d->rx_enabled[ch] = 0; break;
    case 3: disable_tx(d, ch); break;
    case 4: d->sr[ch] &= 0x0F; break;                                  /* clear errors */
    case 5: d->isr &= ~(ISR_BREAK << 4 * ch); break;
    case 6: chip_message(ch ? "68681 TxB Start Break" : "68681 TxA Start Break"); break;
    case 7: chip_message(ch ? "68681 TxB Stop Break" : "68681 TxA Stop Break"); break;
    }
}

static void set_outputs(Duart *d, uint8_t opr) { d->outputs_changed = d->opr ^ opr; d->opr = opr; d->outputs = ~opr; }

void duart_write(Duart *d, uint8_t reg, uint8_t value) {
    int ch = reg >> 3 & 1;
    d->outputs_changed = 0;
    switch (reg) {
    case 0: case 8:
        *(d->mode_second[ch] ? &d->mr2[ch] : &d->mr1[ch]) = value; d->mode_second[ch] = 1;
        duart_update_timing(d); break;
    case 1: case 9: d->csr[ch] = value; set_baud(d, ch); duart_update_timing(d); break;
    case 2: case 10: command(d, ch, value); break;
    case 3: case 11:
        if (!d->tx_enabled[ch] || !(d->sr[ch] & SR_TX_READY)) break;
        d->tx_data[ch] = value; d->tx_sending[ch] = value; d->busy |= BUSY_TX << ch;
        d->sr[ch] &= ~(SR_TX_READY | SR_TX_EMPTY); d->isr &= ~(ISR_TX << 4 * ch); break;
    case 4:
        if ((d->acr ^ value) & ACR_INPUT_CHANGE) chip_message("duart %d COS %02x", d->number, d->acr & ACR_INPUT_CHANGE);
        d->acr = value;
        if ((value & 0x60) == 0x60 || ((value & ACR_CLOCK) == ACR_COUNTER_X1_16 && d->counter_running)) d->busy |= BUSY_COUNTER;
        else d->busy &= ~BUSY_COUNTER;
        set_baud(d, A); set_baud(d, B); duart_update_timing(d); break;
    case 5: d->imr = value; break;
    case 6: d->counter_high = value; break;
    case 7: d->counter_low = value; break;
    case 12: d->ivr = value; break;
    case 13: d->opcr = value; break;
    case 14: set_outputs(d, d->opr | value); break;
    case 15: set_outputs(d, d->opr & ~value); break;
    }
}

uint8_t duart_read(Duart *d, uint8_t reg) {
    int ch = reg >> 3 & 1; uint8_t value = 0;
    switch (reg) {
    case 0: case 8: value = d->mode_second[ch] ? d->mr2[ch] : d->mr1[ch]; d->mode_second[ch] = 1; break;
    case 1: case 9: value = d->sr[ch]; break;
    case 3: case 11:
        value = d->fifo[ch][0];
        if (d->fifo_count[ch]) { d->fifo[ch][0] = d->fifo[ch][1]; d->fifo[ch][1] = d->fifo[ch][2]; d->fifo_count[ch]--; }
        d->sr[ch] &= ~SR_RX_FULL;
        if (!d->fifo_count[ch]) { d->isr &= ~(ISR_RX << 4 * ch); d->sr[ch] &= ~SR_RX_READY; }
        break;
    case 4: value = (d->input_changes & 0xF0) | (d->inputs & 0x0F); d->input_changes &= 0x0F; d->isr &= ~ISR_INPUT_CHANGE; break;
    case 5: value = d->isr; break;
    case 6: value = d->counter / (uint32_t)d->cycles_per_clock >> 8; break;
    case 7: value = d->counter / (uint32_t)d->cycles_per_clock; break;
    case 12: value = d->ivr; break;
    case 13:
        value = (d->inputs & 0x3F) | 0x80;
        if (d->number == 2) chip_message("duart %d Read IP %02x", d->number, d->inputs);
        break;
    case 14:                                                           /* start the counter */
        if (d->number == 2) chip_message("duart %d counter running", d->number);
        d->counter_running = 1;
        if ((d->acr & ACR_CLOCK) == ACR_COUNTER_X1_16) d->busy |= BUSY_COUNTER;
        d->counter = (uint32_t)(d->counter_high << 8 | d->counter_low) * d->cycles_per_clock; break;
    case 15:                                                           /* stop it */
        if (d->number == 2) chip_message("duart %d counter stopped", d->number);
        d->counter_running = 0;
        if ((d->acr & ACR_CLOCK) == ACR_COUNTER_X1_16) d->busy &= ~BUSY_COUNTER;
        d->isr &= ~ISR_COUNTER; break;
    }
    return value;
}

void duart_reset(Duart *d, int number) {
    *d = (Duart){0};
    d->number = number; d->counter_low = 2; d->baud[0] = d->baud[1] = 0x32; d->ivr = 0xF; d->outputs = 0xFF; d->inputs = 0x20; d->previous_inputs = 0xF;
}

void duart_set_inputs(Duart *d, uint8_t inputs) {
    uint8_t changed = d->previous_inputs ^ inputs;
    if (d->acr & changed & ACR_INPUT_CHANGE) d->isr |= ISR_INPUT_CHANGE;
    d->input_changes = changed << 4; d->inputs = d->previous_inputs = inputs;
}
void duart_inputs_on(Duart *d, uint8_t bits) { duart_set_inputs(d, d->inputs | bits); }
void duart_inputs_keep(Duart *d, uint8_t bits) { duart_set_inputs(d, d->inputs & bits); }

/* A character arrives from the line. */
static void receive(Duart *d, int ch, uint8_t value) {
    if (!d->rx_enabled[ch]) return;
    d->isr |= ISR_RX << 4 * ch; d->sr[ch] |= SR_RX_READY;
    if (d->fifo_count[ch] < 3) d->fifo[ch][d->fifo_count[ch]++] = value;
    else d->sr[ch] |= SR_RX_FULL;
}
void duart_receive_a(Duart *d, uint8_t value) { receive(d, A, value); }
void duart_receive_b(Duart *d, uint8_t value) { receive(d, B, value); }

/* Devices queue characters here and they arrive one character time apart. */
static void queue_character(Duart *d, int ch, uint8_t value) {
    d->queue[ch][d->queue_at[ch].end++] = value;
    if (d->queue_at[ch].end >= DUART_QUEUE) d->queue_at[ch].end = 0;
}
static void wait_characters(Duart *d, int ch, int characters) { d->rx_wait[ch] = d->character_cycles[ch] * characters; d->busy |= BUSY_RX << ch; }
void duart_wait_a(Duart *d, int characters) { wait_characters(d, A, characters); }
void duart_wait_b(Duart *d, int characters) { wait_characters(d, B, characters); }
void duart_queue_character_a(Duart *d, uint8_t value) { queue_character(d, A, value); wait_characters(d, A, 1); }
void duart_queue_character_b(Duart *d, uint8_t value) { queue_character(d, B, value); wait_characters(d, B, 1); }

/* A whole message, starting at once. MFME wrote past the queue if a message was over 100 characters longer than the space left. This one wraps. */
static void queue_message(Duart *d, int ch, const uint8_t *data, uint8_t length) {
    if (!d->rx_enabled[ch]) return;
    if (!length) length = 1;                          /* as MFME: an empty message still sends its first character */
    while (length--) queue_character(d, ch, *data++);
    __atomic_fetch_or(&d->busy, BUSY_RX << ch, __ATOMIC_SEQ_CST);
    d->rx_wait[ch] = 0;
}
void duart_queue_a(Duart *d, const uint8_t *data, uint8_t length) { queue_message(d, A, data, length); }
void duart_queue_b(Duart *d, const uint8_t *data, uint8_t length, uint8_t option) {
    if (d->rx_enabled[B]) { d->queue_b_option = option; d->queue_b_state = 0; }
    queue_message(d, B, data, length);
}

/* Times are kept in 64ths of a processor cycle: see cycles_per_clock. */
static void run_counter(Duart *d, int32_t cycles) {
    if (d->acr & 0x10) { d->counter_rest += cycles; cycles = d->counter_rest >> 4; d->counter_rest &= 15; if (!cycles) return; }
    int32_t left = (int32_t)d->counter - cycles * 64;
    if (left < 1) {
        if (!(d->acr & 0x40) || (d->counter_half ^= 1) == 0) d->isr |= ISR_COUNTER;
        left += (d->counter_high << 8 | d->counter_low) * d->cycles_per_clock;
    }
    d->counter = (uint32_t)left;
}
static void run_sender(Duart *d, int ch, int32_t cycles) {
    if (d->busy & (uint32_t)BUSY_SENDING << ch) {
        if ((d->tx_left[ch] -= cycles * 64) > 0) return;
        d->tx_left[ch] = 0; d->busy &= ~((uint32_t)BUSY_SENDING << ch); if (d->tx_sending[ch] == 0xFFFFFFFF) d->sr[ch] |= SR_TX_EMPTY;
        if (d->mr2[ch] & 0x80) receive(d, ch, d->tx_shift[ch]);            /* connected to itself */
        else if (d->sent[ch].fn) d->sent[ch].fn(d->sent[ch].to, d->tx_shift[ch]);
        if (d->mr2[ch] & 0x20) disable_tx(d, ch);
    } else if (d->busy & (uint32_t)BUSY_TX << ch) {
        d->tx_shift[ch] = d->tx_data[ch]; d->tx_sending[ch] = 0xFFFFFFFF; d->tx_left[ch] = d->character_cycles[ch];
        d->busy = (d->busy & ~((uint32_t)BUSY_TX << ch)) | (uint32_t)BUSY_SENDING << ch; d->sr[ch] |= SR_TX_READY; d->isr |= ISR_TX << 4 * ch;
    }
}
static void run_queue(Duart *d, int ch, int32_t cycles) {
    if (!(d->busy & (uint32_t)BUSY_RX << ch) || (d->rx_wait[ch] -= cycles * 64) > 0) return;
    if (d->queue_at[ch].start != d->queue_at[ch].end) {
        uint8_t value = d->queue[ch][d->queue_at[ch].start];
        if (ch == B && value == 0x7F && d->queue_b_option && d->queue_b_state) d->queue_b_state = 0;
        else { if (++d->queue_at[ch].start >= DUART_QUEUE) d->queue_at[ch].start = 0; d->queue_b_state = ch == B ? 1 : d->queue_b_state; }
        receive(d, ch, value);
    }
    if (d->queue_at[ch].start == d->queue_at[ch].end) { d->busy &= ~((uint32_t)BUSY_RX << ch); d->rx_wait[ch] = 0; } else d->rx_wait[ch] = d->character_cycles[ch];
}
void duart_run(Duart *d, int32_t cycles) {
    if (d->busy & BUSY_COUNTER) run_counter(d, cycles);
    if (!(d->busy & ~BUSY_COUNTER)) return;
    for (int ch = A; ch <= B; ch++) { run_sender(d, ch, cycles); run_queue(d, ch, cycles); }
}
