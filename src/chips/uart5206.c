/* The serial ports of a ColdFire 5206. See uart5206.h. */
#include "uart5206.h"

enum { MODE1_BITS = 3, MODE1_NO_PARITY = 0x10, MODE1_FLOW_CONTROL = 0x80, MODE2_LONG_STOP = 8 };
enum { RX_READY = 1, RX_FULL = 2, TX_READY = 4, TX_EMPTY = 8 };
enum { INTERRUPT_TX = 1, INTERRUPT_RX = 2, INTERRUPT_INPUT = 0x80 };
enum { BUSY_SENDING = 1, BUSY_RX = 4, BUSY_TX_WAITING = 0x10 };          /* the second port's are one bit higher */
#define CLOCK 40000000u

static Uart5206Registers *registers(Uart5206 *u, int port) { return port ? &u->port1 : &u->port0; }
static uint8_t *mode_second(Uart5206 *u, int port) { return port ? &u->mode_second1 : &u->mode_second0; }

static uint8_t *mode(Uart5206 *u, int port) {
    Uart5206Registers *r = registers(u, port); uint8_t *second = mode_second(u, port), *m = *second ? &r->mode2 : &r->mode1;
    *second = 1; return m;
}

void uart5206_update_timing(Uart5206 *u, int port) {
    const Uart5206Registers *r = registers(u, port); uint32_t divider = (uint32_t)r->divider_high << 8 | r->divider_low, baud = 0;
    if (divider) {
        uint32_t bits = 6u + (r->mode1 & MODE1_BITS) + !(r->mode1 & MODE1_NO_PARITY) + !!(r->mode2 & MODE2_LONG_STOP);
        baud = CLOCK / (divider * 32); u->character_cycles[port] = (int32_t)(bits * CLOCK / baud);
    }
    u->baud[port] = baud;
}

static void disable_tx(Uart5206 *u, int port) {
    Uart5206Registers *r = registers(u, port);
    u->tx_enabled[port] = 0; r->status &= ~(TX_READY | TX_EMPTY); r->interrupts &= ~INTERRUPT_TX; u->busy &= ~((uint32_t)BUSY_TX_WAITING << port);
}

static void command(Uart5206 *u, int port, uint8_t value) {
    Uart5206Registers *r = registers(u, port); r->command = value;
    if ((value & 3) == 1) u->rx_enabled[port] = 1;
    if ((value & 3) == 2) u->rx_enabled[port] = 0;
    if ((value & 0x0C) == 4) {
        if (!u->tx_enabled[port]) { r->status |= TX_READY | TX_EMPTY; r->interrupts |= INTERRUPT_TX; u->tx_enabled[port] = 1; }
        if (port) u->busy &= ~((uint32_t)BUSY_TX_WAITING << port);       /* MFME does this for the second port only */
    }
    if ((value & 0x0C) == 8) disable_tx(u, port);
    switch (value >> 4 & 7) {
    case 1: *mode_second(u, port) = 0; break;
    case 2: u->rx_enabled[port] = 0; r->status &= ~(RX_READY | RX_FULL); break;
    case 3: disable_tx(u, port); break;
    case 4: r->status &= 0x0F; break;
    }
}

void uart5206_write(Uart5206 *u, uint32_t address, uint8_t value) {
    int port = address >> 6 & 1; Uart5206Registers *r = registers(u, port);
    switch (address < 0x80 ? address & 0x3F : 1) {
    case 0x00: *mode(u, port) = value; uart5206_update_timing(u, port); break;
    case 0x04: r->clock_select = value; break;
    case 0x08: command(u, port, value); break;
    case 0x0C:
        if (!u->tx_enabled[port] || !(r->status & TX_READY)) break;
        u->tx_data[port] = value; r->status &= ~(TX_READY | TX_EMPTY); r->interrupts &= ~INTERRUPT_TX; u->busy |= (uint32_t)BUSY_TX_WAITING << port; break;
    case 0x10: r->aux_control = value; break;
    case 0x14: r->interrupt_mask = value; break;
    case 0x18: r->divider_high = value; uart5206_update_timing(u, port); break;
    case 0x1C: r->divider_low = value; uart5206_update_timing(u, port); break;
    case 0x30: r->vector = value; break;
    case 0x34: break;
    case 0x38: r->outputs |= value; break;
    case 0x3C: r->outputs &= ~value; break;
    default: chip_message("serial bad register write @ %02x", address);
    }
}

static uint8_t read_character(Uart5206 *u, int port) {
    Uart5206Registers *r = registers(u, port); uint8_t *data = u->fifo[port].data, value = data[0];
    if (u->fifo[port].count) { data[0] = data[1]; data[1] = data[2]; u->fifo[port].count--; }
    if (!u->fifo[port].count) { r->status &= ~RX_READY; r->interrupts &= ~INTERRUPT_RX; }
    u->ready[port] = 1;
    return value;
}

uint8_t uart5206_read(Uart5206 *u, uint32_t address) {
    int port = address >> 6 & 1; Uart5206Registers *r = registers(u, port);
    switch (address < 0x80 ? address & 0x3F : 1) {
    case 0x00: return *mode(u, port);
    case 0x04: return r->status;
    case 0x0C: return read_character(u, port);
    case 0x10: r->interrupts &= ~INTERRUPT_INPUT; return r->input_change;
    case 0x14: return r->interrupts;
    case 0x18: return r->divider_high;
    case 0x1C: return r->divider_low;
    case 0x30: return r->vector;
    case 0x34: return r->inputs;
    case 0x08: case 0x38: case 0x3C: return 0;
    }
    chip_message("serial bad register read @ %02x", address);
    return 0;
}

/* Leaves the FIFOs as they are, like MFME. */
void uart5206_reset(Uart5206 *u) {
    for (int port = 0; port < 2; port++) {
        *registers(u, port) = (Uart5206Registers){.divider_low = 2};
        u->rx_enabled[port] = u->tx_enabled[port] = 0; u->ready[port] = 1; u->tx_wait[port] = u->queued[port] = 0; u->baud[port] = 0;
    }
    u->unknown_10[0] = u->unknown_10[4] = 0; u->busy = 0;
}

void uart5206_receive(Uart5206 *u, int port, uint8_t value) {
    Uart5206Registers *r = registers(u, port);
    if (!u->rx_enabled[port]) return;
    r->interrupts |= INTERRUPT_RX;
    if (u->fifo[port].count >= 3) { r->status |= RX_FULL; return; }
    u->fifo[port].data[u->fifo[port].count++] = value;
    r->status = (r->status | RX_READY) & ~RX_FULL;
    if (u->fifo[port].count == 3 && r->mode1 & MODE1_FLOW_CONTROL) u->ready[port] = 0;
}

static void run_tx(Uart5206 *u, int port, int32_t cycles) {
    Uart5206Registers *r = registers(u, port);
    if (u->tx_wait[port] < 1) {                                          /* idle: start the next character, if there is one */
        if (!u->tx_enabled[port] || r->status & TX_READY) return;
        r->sending = (uint8_t)u->tx_data[port]; u->tx_wait[port] = u->character_cycles[port];
        u->busy = (u->busy | (uint32_t)BUSY_SENDING << port) & ~((uint32_t)BUSY_TX_WAITING << port);
        r->status |= TX_READY; r->interrupts |= INTERRUPT_TX;
    } else if ((u->tx_wait[port] -= cycles) < 1) {
        u->tx_wait[port] = 0; u->busy &= ~((uint32_t)BUSY_SENDING << port);
        if (r->status & TX_READY) r->status |= TX_EMPTY;
        if (u->sent[port].fn) u->sent[port].fn(u->sent[port].to, r->sending);
    }
}

static void run_rx(Uart5206 *u, int port, int32_t cycles) {
    uint8_t *queue = u->queue[port];
    if (!u->ready[port] || !(u->busy & (uint32_t)BUSY_RX << port) || (u->rx_wait[port] -= cycles) >= 1) return;
    if (u->queued[port]) {
        uart5206_receive(u, port, queue[0]); u->queued[port]--;
        for (int i = 0; i < u->queued[port]; i++) queue[i] = queue[i + 1];
    }
    if (u->queued[port]) u->rx_wait[port] += u->character_cycles[port];
    else { u->rx_wait[port] = 0; u->busy &= ~((uint32_t)BUSY_RX << port); }
}

void uart5206_run(Uart5206 *u, int32_t cycles) {
    run_tx(u, 0, cycles); run_tx(u, 1, cycles);
    run_rx(u, 0, cycles); run_rx(u, 1, cycles);
}
