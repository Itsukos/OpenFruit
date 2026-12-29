/* The serial ports of a 68340. See uart68340.h. */
#include "uart68340.h"

enum { STATUS_RECEIVED = 1, STATUS_FULL = 2, STATUS_CAN_SEND = 4, STATUS_SENT = 8, STATUS_LOST = 0x10 };
enum { OUTPUT_RTS_A = 1, OUTPUT_RTS_B = 2, OUTPUT_RECEIVED_A = 0x10, OUTPUT_RECEIVED_B = 0x20, OUTPUT_CAN_SEND_A = 0x40, OUTPUT_CAN_SEND_B = 0x80 };      /* 0 means yes */
enum { INTERRUPT_CAN_SEND = 1, INTERRUPT_RECEIVED = 2, INTERRUPT_BREAK = 4 };      /* 4 bits higher for B */
enum { MODE2_LOOP = 0x80, MODE2_RTS_ENDS = 0x20, MODE2_NEEDS_CTS = 0x10, MODE1_WHEN_FULL = 0x40 };
enum { SENDING = 1, TO_SEND = 4, QUEUED = 0x10, ADDED = 0x40 };                   /* busy. 1 bit higher for B */

static const uint32_t bauds[2][16] = {
    { 50, 110, 134, 200, 300, 600, 1200, 1050, 2400, 4800, 7200, 9600, 38400, 76800, 62500, 1000000 },
    { 75, 110, 134, 150, 300, 600, 1200, 2000, 2400, 4800, 1800, 9600, 19200, 38400, 62500, 1000000 }
};

static void set_outputs(Uart68340 *u, uint8_t value) {
    uint8_t changed = u->outputs ^ value; if (u->set_outputs.fn && changed) u->set_outputs.fn(u->set_outputs.to, (uint8_t)~value, changed);
    u->outputs = value;
}
static void output(Uart68340 *u, int bit, int on) { set_outputs(u, (uint8_t)(on ? u->outputs | bit : u->outputs & ~bit)); }

void uart68340_update_timing(Uart68340 *u, const Uart68340Host *host) {
    const uint32_t *baud = bauds[u->aux_control >> 7]; uint32_t clock = host->clock(u->machine);
    for (int i = 0; i < 2; i++) {
        uint32_t bits = 7u + (u->mode2[i] >> 3 & 1) + (u->mode1[i] & 3) + (~u->mode1[i] >> 4 & 1);
        u->baud[2 * i] = baud[u->clock_select[i] & 15]; u->baud[2 * i + 1] = baud[u->clock_select[i] >> 4];
        for (int j = 2 * i; j < 2 * i + 2; j++) u->character[j] = (int32_t)(clock * bits) / (int32_t)u->baud[j];
    }
}

void uart68340_reset(Uart68340 *u, int keep_module) {
    if (!keep_module) u->module_low = u->module_high = 0;
    u->interrupt_level = u->vector = u->aux_control = u->input_change = u->interrupt_mask = u->interrupts = u->output_mode = u->outputs = u->unknown_de[0] = 0;
    for (int i = 0; i < 2; i++) {
        u->mode2[i] = u->mode1[i] = u->clock_select[i] = u->status[i] = u->command[i] = u->tx_shift[i] = u->unknown_1c[i] = u->rts[i] = u->rx_on[i] = u->tx_on[i] = u->fifo_full[i] = 0;
        u->cts[i] = 1; u->tx_left[i] = 0; u->tx_data[i] = -1;
    }
    u->queue_b_end = u->queue_count = u->fifo_a_count = u->fifo_b_count = u->queue_started = u->queue_address = 0; u->busy = 0;
}

static void write_command(Uart68340 *u, int i, uint8_t value) {
    int out = OUTPUT_CAN_SEND_A << i, can_send = INTERRUPT_CAN_SEND << 4 * i; u->command[i] = value;
    if (value & 1) u->rx_on[i] = 1;
    if (value & 2) u->rx_on[i] = 0;
    if (value & 4 && !u->tx_on[i]) { u->tx_on[i] = 1; u->interrupts |= can_send; u->status[i] |= STATUS_CAN_SEND | STATUS_SENT; if (u->output_mode & out) output(u, out, 0); }
    if (value & 8 && u->tx_on[i]) {
        u->tx_on[i] = 0; if (i) u->busy &= ~(TO_SEND << 1); u->interrupts &= ~can_send; u->status[i] &= ~(STATUS_CAN_SEND | STATUS_SENT);
        if (u->output_mode & (i ? out : 0xBF)) output(u, out, 1);         /* A looks at the wrong bits in MFME, and also leaves a waiting character */
        if (!i && u->tx_data[0] == -1) u->rts[0] = 0;
    }
    switch (value >> 4) {
    case 2: u->status[i] &= ~(STATUS_RECEIVED | STATUS_FULL); if (i) u->fifo_b_count = 0; else u->fifo_a_count = 0; u->fifo_full[i] = u->rx_on[i] = 0; break;
    case 3: u->tx_on[i] = 0; u->busy &= ~((uint32_t)TO_SEND << i); u->status[i] &= ~(STATUS_CAN_SEND | STATUS_SENT); u->interrupts &= ~can_send; if (u->output_mode & out) output(u, out, 1); break;
    case 4: u->status[i] &= 0x0F; break;
    case 5: u->interrupts &= ~(INTERRUPT_BREAK | INTERRUPT_BREAK << 4); break;
    case 8: u->rts[i] = 1; if (!i) u->busy &= ~QUEUED; break;
    case 9: u->rts[i] = 0; if (!i && u->queue_count) u->busy |= QUEUED; break;
    default: break;
    }
}

static void write_character(Uart68340 *u, int i, uint8_t value) {
    int out = OUTPUT_CAN_SEND_A << i;
    if (!u->tx_on[i] || !(u->status[i] & STATUS_CAN_SEND)) { if (i) chip_message("sent char when not active"); else chip_message("Txa %d sra %d op %02x", u->tx_on[0], u->status[0], u->outputs); return; }
    u->tx_data[i] = value; u->busy |= (uint32_t)TO_SEND << i; u->status[i] &= ~(STATUS_CAN_SEND | STATUS_SENT);
    if (!i || u->output_mode & out) output(u, out, 1);
    u->interrupts &= ~(INTERRUPT_CAN_SEND << 4 * i);
}

/* What the output pins show for the new setting. */
static void write_output_mode(Uart68340 *u, uint8_t value) {
    uint8_t v = u->outputs; u->output_mode = value;
    if (value & OUTPUT_CAN_SEND_A) v = (uint8_t)(u->status[0] & STATUS_CAN_SEND ? v & ~OUTPUT_CAN_SEND_A : v | OUTPUT_CAN_SEND_A);
    if (value & OUTPUT_RECEIVED_A) v = (uint8_t)(u->status[0] & STATUS_FULL ? v & ~OUTPUT_RECEIVED_A : v | OUTPUT_RECEIVED_A);
    if (value & OUTPUT_RTS_B) v = (uint8_t)(u->rts[1] ? v & ~OUTPUT_RTS_B : v | OUTPUT_RTS_B);
    u->new_outputs = v; set_outputs(u, v);
}

static void set_timed(Uart68340 *u, const Uart68340Host *host, uint8_t *at, uint8_t value) { if (*at != value) { *at = value; uart68340_update_timing(u, host); } }
void uart68340_write(Uart68340 *u, const Uart68340Host *host, uint32_t address, uint8_t value) {
    switch (address) {
    case 0x00: u->module_high = value; break;
    case 0x01: u->module_low = value; break;
    case 0x04: u->interrupt_level = value; break;
    case 0x05: u->vector = value; break;
    case 0x10: set_timed(u, host, &u->mode1[0], value); break;
    case 0x11: set_timed(u, host, &u->clock_select[0], value); break;
    case 0x12: write_command(u, 0, value); break;
    case 0x13: write_character(u, 0, value); break;
    case 0x14: { uint8_t changed = u->aux_control ^ value; u->aux_control = value; if (changed & 0x80) uart68340_update_timing(u, host); break; }
    case 0x15: if ((u->interrupt_mask ^ value) & 0x80) chip_message("68340 IER COS %02x", value & 0x80); u->interrupt_mask = value & 0xF7; break;
    case 0x18: set_timed(u, host, &u->mode1[1], value); break;
    case 0x19: set_timed(u, host, &u->clock_select[1], value); break;
    case 0x1A: write_command(u, 1, value); break;
    case 0x1B: write_character(u, 1, value); break;
    case 0x1D: write_output_mode(u, value); break;
    case 0x1E: output(u, value, 1); break;
    case 0x1F: output(u, value, 0); break;
    case 0x20: set_timed(u, host, &u->mode2[0], value); break;
    case 0x21: set_timed(u, host, &u->mode2[1], value); break;
    default: chip_message("68340Ser Write to %02x\n", address);
    }
}

static uint8_t read_character(Uart68340 *u, int i) {
    uint8_t *fifo = i ? u->fifo_b : u->fifo_a, *count = i ? &u->fifo_b_count : &u->fifo_a_count, v = fifo[0]; int received = INTERRUPT_RECEIVED << 4 * i;
    if (*count) { --*count; for (int j = 0; j < 3; j++) fifo[j] = fifo[j + 1]; u->fifo_full[i] = 0; }
    if (!*count) {
        u->status[i] &= ~STATUS_RECEIVED; u->interrupts &= ~received; if (u->output_mode & OUTPUT_RECEIVED_A << i) output(u, OUTPUT_RECEIVED_A << i, 1);
        if (i && u->mode2[1] & MODE2_LOOP && u->output_mode & OUTPUT_CAN_SEND_B) output(u, OUTPUT_CAN_SEND_B, 0);
    } else if (u->mode1[i] & MODE1_WHEN_FULL) u->interrupts &= ~received;
    u->status[i] &= ~STATUS_FULL; return v;
}
uint8_t uart68340_read(Uart68340 *u, const Uart68340Host *host, uint32_t address) {
    switch (address) {
    case 0x00: return u->module_high;
    case 0x01: return u->module_low;
    case 0x04: return u->interrupt_level;
    case 0x05: return u->vector;
    case 0x10: return u->mode1[0];
    case 0x11: return u->status[0];
    case 0x13: return read_character(u, 0);
    case 0x14: { uint8_t v = (uint8_t)host->inputs(u->machine); u->input_change = v & 3; return v; }
    case 0x15: return u->interrupts;
    case 0x18: return u->mode1[1];
    case 0x19: return u->status[1];
    case 0x1B: return read_character(u, 1);
    case 0x1D: return (uint8_t)host->inputs(u->machine);
    case 0x20: return u->mode2[0];
    case 0x21: return u->mode2[1];
    default: return 0;
    }
}

/* Adds a character to those the program can read. */
static void received(Uart68340 *u, int i, uint8_t value) {
    uint8_t *fifo = i ? u->fifo_b : u->fifo_a, *count = i ? &u->fifo_b_count : &u->fifo_a_count; if (*count < 4) fifo[*count] = value;
    ++*count; u->status[i] |= STATUS_RECEIVED; if (!(u->mode1[i] & MODE1_WHEN_FULL)) u->interrupts |= INTERRUPT_RECEIVED << 4 * i;
}
static int full(Uart68340 *u, int i) {
    uint8_t *count = i ? &u->fifo_b_count : &u->fifo_a_count; if (*count < 3) return 0;
    u->status[i] |= STATUS_FULL; u->interrupts |= INTERRUPT_RECEIVED << 4 * i; if (*count == 3) return 0;
    *count = 3; return 1;
}
void uart68340_receive_a(Uart68340 *u, uint8_t value) {
    if (u->fifo_full[0]) chip_message("RxA Fifo Full %02x Count %d", u->fifo_a[3], u->fifo_a_count);
    received(u, 0, value); if (u->output_mode & OUTPUT_RECEIVED_A) set_outputs(u, u->outputs & OUTPUT_RECEIVED_A);      /* should clear this output. MFME clears all the others, kept until we can check what that does to the games */
    if (full(u, 0)) { u->status[0] |= STATUS_LOST; u->fifo_full[0] = 1; }
}
void uart68340_receive_b(Uart68340 *u, uint8_t value) {
    if (!u->rx_on[1] || u->mode2[1] & MODE2_LOOP) return;
    received(u, 1, value); if (full(u, 1)) { u->status[1] |= STATUS_LOST; u->fifo_full[1] = 1; }
}

void uart68340_queue_a(Uart68340 *u, const uint8_t *data, int32_t length, uint8_t address_first) {
    if (!u->rx_on[0] || u->mode2[0] & MODE2_LOOP) return;
    if (u->queue_count) chip_message("ReceiveBufferA rtsa %d delay %d not empty! %d %d %02x active %d Send Delay %d", u->rts[0], u->queue_wait[0], u->queue_count, u->queue_at, ((uint8_t *)u + 0x54)[u->queue_at], u->busy, u->queue_wait[0]);
    u->queue_started = 0; u->queue_address = address_first; u->queue_count = (uint8_t)length;
    for (int32_t i = 0; i < length && i < 2 * UART68340_QUEUE; i++) ((uint8_t *)u->queue)[i] = data[i];      /* a long message also uses the other port's queue */
    u->queue_at = 0; u->busy |= QUEUED; u->queue_wait[0] = 0;
}
/* A queue that starts again at its first place when it is full. */
static void add(uint8_t *queue, uint8_t *end, const uint8_t *data, int32_t length) {
    int32_t room = UART68340_QUEUE - *end;
    if (room < length) { for (int32_t i = 0; i < length && i < room + UART68340_QUEUE; i++) queue[i < room ? *end + i : i - room] = data[i]; *end = (uint8_t)(length - room); }
    else if (length < 2) queue[(*end)++] = data[0];
    else { for (int32_t i = 0; i < length; i++) queue[*end + i] = data[i]; *end += (uint8_t)length; }
    if (*end >= UART68340_QUEUE) *end = 0;
}
void uart68340_add_a(Uart68340 *u, const uint8_t *data, int32_t length) { if (!u->rx_on[0] || u->mode2[0] & MODE2_LOOP) return; add(u->queue[0], &u->queue_count, data, length); u->busy |= ADDED; }
void uart68340_add_b(Uart68340 *u, const uint8_t *data, int32_t length) { if (!u->rx_on[1] || u->mode2[1] & MODE2_LOOP) return; add(u->queue[1], &u->queue_b_end, data, length); u->busy |= QUEUED << 1; }

/* A character of port i has left. */
static void sent(Uart68340 *u, int i) {
    u->tx_left[i] = 0; u->busy &= ~((uint32_t)SENDING << i); if (u->tx_on[i] && u->status[i] & STATUS_CAN_SEND) u->status[i] |= STATUS_SENT;
    if (u->mode2[i] & MODE2_LOOP) {
        received(u, i, u->tx_shift[i]);
        if (i && u->output_mode & OUTPUT_CAN_SEND_B) output(u, OUTPUT_CAN_SEND_B, 1);
        if (i && u->output_mode & OUTPUT_RECEIVED_B) output(u, OUTPUT_RECEIVED_B, 0);
        if (full(u, i) && i) u->status[1] |= STATUS_LOST;
    } else if (u->sent[i].fn) u->sent[i].fn(u->sent[i].to, u->tx_shift[i]);
    if (u->tx_data[i] != -1) return;
    if (i) u->busy &= ~(TO_SEND << 1);
    if (!u->tx_on[i] && u->mode2[i] & MODE2_RTS_ENDS) { u->rts[i] = 0; if (i && u->output_mode & OUTPUT_CAN_SEND_B) output(u, OUTPUT_CAN_SEND_B, 1); }
}
static void run_sender(Uart68340 *u, int i, int32_t cycles) {
    if (u->busy & (uint32_t)SENDING << i) { u->tx_left[i] -= cycles; if (u->tx_left[i] <= 0) sent(u, i); return; }
    if (!(u->busy & (uint32_t)TO_SEND << i) || (i && !u->cts[1] && u->mode2[1] & MODE2_NEEDS_CTS)) return;
    u->tx_shift[i] = (uint8_t)u->tx_data[i]; u->tx_data[i] = -1; u->busy = (u->busy & ~((uint32_t)TO_SEND << i)) | (uint32_t)SENDING << i; u->tx_left[i] = u->character[2 * i];
    if (!i && !u->tx_on[0]) return;
    u->status[i] |= STATUS_CAN_SEND; output(u, OUTPUT_CAN_SEND_A << i, 0); u->interrupts |= INTERRUPT_CAN_SEND << 4 * i;
}
void uart68340_run(Uart68340 *u, int32_t cycles) {
    run_sender(u, 0, cycles); run_sender(u, 1, cycles); const uint8_t *a = (uint8_t *)u->queue, *b = a + UART68340_QUEUE;
    if (u->busy & QUEUED) {
        if (u->queue_wait[0] >= 1) u->queue_wait[0] -= cycles;
        else if (!u->rts[0]) {
            u->queue_wait[0] += u->character[1];
            if (a[u->queue_at] == 0x7F && u->queue_address && u->queue_started) { uart68340_receive_a(u, 0x7F); u->queue_started = 0; }
            else { uart68340_receive_a(u, a[u->queue_at++]); if (!--u->queue_count) u->busy &= ~QUEUED; u->queue_started = 1; }
        }
    }
    if (u->busy & QUEUED << 1) {
        if (u->queue_wait[1] >= 1) u->queue_wait[1] -= cycles;
        else { u->queue_wait[1] += u->character[3]; uart68340_receive_b(u, b[u->queue_b_at++]); if (u->queue_b_at >= UART68340_QUEUE) u->queue_b_at = 0; if (u->queue_b_at == u->queue_b_end) u->busy &= ~(QUEUED << 1); }
    }
    if (u->busy & ADDED) {
        if (u->queue_wait[0] >= 1) u->queue_wait[0] -= cycles;
        else { u->queue_wait[0] += u->character[1]; uart68340_receive_a(u, a[u->queue_at++]); if (u->queue_at >= UART68340_QUEUE) u->queue_at = 0; if (u->queue_at == u->queue_count) u->busy &= ~ADDED; }
    }
}
