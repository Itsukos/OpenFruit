/* The serial port of a 68307. See uart68307.h. */
#include "uart68307.h"

enum { RX_READY = 1, RX_FULL = 2, TX_READY = 4, TX_EMPTY = 8 };
enum { INTERRUPT_TX = 1, INTERRUPT_RX = 2 };
enum { BUSY_SENDING = 1, BUSY_TX_WAITING = 2 };
enum { BITS_PER_CHARACTER = 16 };

void uart68307_reset(Uart68307 *u) {
    u->mode1 = u->mode2 = u->status = u->clock_select = u->command = u->unknown_05 = u->tx_data = u->input_change = u->aux_control = 0;
    u->interrupts = u->interrupt_mask = u->divider_high = u->divider_low = u->vector = u->inputs = u->outputs = 0;
    u->tx_wait = u->history_at = 0; u->busy = 0;
}

static uint8_t *mode(Uart68307 *u) { uint8_t *m = u->mode_second ? &u->mode2 : &u->mode1; u->mode_second = 1; return m; }

static void disable_tx(Uart68307 *u) {
    u->tx_enabled = 0; u->busy &= ~(uint32_t)BUSY_TX_WAITING; u->status &= ~(TX_READY | TX_EMPTY); u->interrupts &= ~INTERRUPT_TX;
}

static void command(Uart68307 *u, uint8_t value) {
    u->command = value;
    if ((value & 3) == 1) u->rx_enabled = 1;
    if ((value & 3) == 2) u->rx_enabled = 0;
    if ((value & 0x0C) == 4 && !u->tx_enabled) { u->status |= TX_READY | TX_EMPTY; u->interrupts |= INTERRUPT_TX; u->tx_enabled = 1; }
    if ((value & 0x0C) == 8) disable_tx(u);
    switch (value >> 4 & 7) {
    case 1: u->mode_second = 0; break;
    case 2: u->rx_enabled = 0; u->status &= ~(RX_READY | RX_FULL); break;
    case 3: disable_tx(u); break;
    case 4: u->status &= 0x0F; break;
    }
}

void uart68307_write(Uart68307 *u, uint32_t address, uint8_t value) {
    switch (address) {
    case 0x01: *mode(u) = value; break;
    case 0x03: u->clock_select = value; break;
    case 0x05: command(u, value); break;
    case 0x07:
        if (!u->tx_enabled) break;
        u->tx_data = value; u->status &= ~(TX_READY | TX_EMPTY); u->interrupts &= ~INTERRUPT_TX; u->busy |= BUSY_TX_WAITING; break;
    case 0x09: u->aux_control = value; break;
    case 0x0B: u->interrupt_mask = value; break;
    case 0x0D: u->divider_high = value; break;
    case 0x0F: u->divider_low = value; break;
    case 0x19: u->vector = value; break;
    case 0x1D: u->outputs |= value; break;
    case 0x1F: u->outputs &= ~value; break;
    }
}

uint8_t uart68307_read(Uart68307 *u, uint32_t address) {
    uint8_t value;
    switch (address) {
    case 0x01: return *mode(u);
    case 0x03: return u->status;
    case 0x07:
        value = u->fifo[0];
        if (u->fifo_count) { u->fifo[0] = u->fifo[1]; u->fifo[1] = u->fifo[2]; u->fifo_count--; }
        if (!u->fifo_count) { u->status &= ~RX_READY; u->interrupts &= ~INTERRUPT_RX; }
        return value;
    case 0x09: return u->input_change;
    case 0x0B: return u->interrupts;
    case 0x0D: return u->divider_high;
    case 0x0F: return u->divider_low;
    case 0x19: return u->vector;
    case 0x1B: return u->inputs;
    }
    return 0;
}

void uart68307_clock(Uart68307 *u) {
    if (u->tx_wait) {
        if (--u->tx_wait) return;
        if (u->status & TX_READY) u->status |= TX_EMPTY;
        if (u->sent.fn) u->sent.fn(u->sent.to, u->tx_data);
        u->busy &= ~(uint32_t)BUSY_SENDING;
    } else if (!(u->status & TX_READY) && u->tx_enabled) {
        u->history[u->history_at++] = u->tx_data;
        if (u->history_at >= UART68307_HISTORY) u->history_at = 0;
        u->busy = (u->busy & ~(uint32_t)BUSY_TX_WAITING) | BUSY_SENDING; u->tx_wait = BITS_PER_CHARACTER;
        u->status |= TX_READY; u->interrupts |= INTERRUPT_TX;
    }
}

/* Does not look at rx_enabled, like MFME. */
void uart68307_receive(Uart68307 *u, uint8_t value) {
    u->interrupts |= INTERRUPT_RX;
    if (u->fifo_count >= 3) { u->status |= RX_FULL; return; }
    u->fifo[u->fifo_count++] = value; u->status = (u->status | RX_READY) & ~RX_FULL;
}
