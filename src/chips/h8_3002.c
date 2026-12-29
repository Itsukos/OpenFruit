/* What is inside an H8/3002 besides the processor. See h8_3002.h. Names of registers are those of Hitachi's manual. */
#include "h8_3002.h"

enum { CLOCK = 16000000, NO_INTERRUPT = 0xFF, LOW_PRIORITY = 0x40 };
enum { RAM_START = 0xFFFD10, RAM_END = 0xFFFF10, REGISTERS = 0xFFFF1C, TIMER_START = 0xFFFF60, TIMER_END = 0xFFFFA0, SERIAL_START = 0xFFFFB0 };
enum { VECTOR_NMI = 7, VECTOR_LINES = 12, VECTOR_WATCHDOG = 20, VECTOR_TIMERS = 24, VECTOR_SERIAL = 52 };

/* Interrupts */

/* Vectors, and the bit of IPRA (first eight) or IPRB that gives them a high priority. */
static const struct { uint8_t first, count; } groups[16] = { {12, 1}, {13, 1}, {14, 2}, {16, 2}, {20, 2}, {24, 3}, {28, 3}, {32, 3},   {36, 3}, {40, 3}, {44, 4}, {0, 0}, {52, 4}, {56, 4}, {60, 1}, {0, 0} };
static void update_priorities(H8Chip *h) {
    for (int i = 0; i < H8_VECTORS; i++) h->priorities[i] = NO_INTERRUPT;
    h->priorities[VECTOR_NMI] = VECTOR_NMI;
    for (int g = 0; g < 16; g++) {
        uint8_t high = (g < 8 ? h->high_a : h->high_b) >> (7 - g % 8) & 1;
        for (int i = 0; i < groups[g].count; i++) h->priorities[groups[g].first + i] = (uint8_t)(groups[g].first + i + (high ? 0 : LOW_PRIORITY));
    }
}
static void request(H8Chip *h, uint32_t vector) { if (h->priorities[vector] < h->interrupt) h->interrupt = h->priorities[vector]; }

void h8_chip_line(H8Chip *h, uint32_t line) {
    if (line >= 6) return;
    h->lines |= (uint8_t)(1 << line);
    if (h->lines_on >> line & 1) request(h, VECTOR_LINES + line);
}

/* Timers (ITU) */

enum { MATCH_A = 1, MATCH_B = 2, OVERFLOW = 4, CLEAR_ON_A = 0x20, CLEAR_ON_B = 0x40 };

static void timer_reset(H8Timer *t) {
    t->control = 0x80; t->io = 0x88; t->interrupts = t->status = 0xF8; t->status_read = 0;
    t->shift = t->mask = t->part = t->count = 0; t->compare[0] = t->compare[1] = 0xFFFF; t->buffer[0] = t->buffer[1] = 0xFFFF;
}

static void timer_run(H8Timer *t, int32_t time) {
    t->part += (uint32_t)time;
    uint32_t count = t->part >> (t->shift & 31);
    if (!count) return;
    count += t->count; t->part &= t->mask;
    if (count >= t->compare[0]) { t->status |= MATCH_A; if (t->control & CLEAR_ON_A) count -= t->compare[0]; }
    if (count >= t->compare[1]) { t->status |= MATCH_B; if (t->control & CLEAR_ON_B) count -= t->compare[1]; }
    if (count > 0xFFFF) { count &= 0xFFFF; t->status |= OVERFLOW; }
    t->count = count;
}

/* Like MFME, does not look at timers after the last one that runs, so a flag left there gives no interrupt. */
static void timers_run(H8Chip *h, int32_t time) {
    for (int i = 0; i < H8_TIMERS && (h->running & 0x1F) >> i; i++) {
        H8Timer *t = &h->timer[i];
        if (h->running >> i & 1) timer_run(t, time);
        for (int j = 0; j < 3; j++) if (t->status & t->interrupts & 1 << j) request(h, t->vector + (uint32_t)j);
    }
}

static uint8_t timer_read(H8Timer *t, uint32_t reg) {
    uint32_t value;
    switch (reg) {
    case 0: return t->control;
    case 1: return t->io | 0x88;
    case 2: return t->interrupts | 0xF8;
    case 3: t->status_read = t->status & 7; return t->status | 0xF8;
    case 4: case 5: value = t->count; break;
    case 6: case 7: case 8: case 9: value = t->compare[(reg - 6) / 2]; break;
    default: value = t->buffer[(reg - 10) / 2]; break;
    }
    return (uint8_t)(reg & 1 ? value : value >> 8);
}

static uint32_t with_byte(uint32_t old, uint32_t reg, uint8_t value) { return reg & 1 ? (old & 0xFF00) | value : (old & 0xFF) | (uint32_t)value << 8; }
static void timer_write(H8Timer *t, uint32_t reg, uint8_t value) {
    switch (reg) {
    case 0: t->control = value | 0x80; t->shift = value & 3; t->mask = (1u << t->shift) - 1; break;
    case 1: t->io = value; break;
    case 2: t->interrupts = value; break;
    case 3: t->status &= (uint8_t)(value | ~t->status_read); break;
    case 4: case 5: t->count = with_byte(t->count, reg, value); break;
    case 6: case 7: case 8: case 9: t->compare[(reg - 6) / 2] = with_byte(t->compare[(reg - 6) / 2], reg, value); break;
    default: t->buffer[(reg - 10) / 2] = (uint16_t)with_byte(t->buffer[(reg - 10) / 2], reg, value); break;
    }
}

/* Which timer has the register at this address, and which of its registers it is. NULL for those that all timers share. */
static H8Timer *timer_at(H8Chip *h, uint32_t address, uint32_t *reg) {
    static const uint8_t first[H8_TIMERS] = { 0x64, 0x6E, 0x78, 0x82, 0x92 }, last[H8_TIMERS] = { 0x6D, 0x77, 0x81, 0x8F, 0x9F };
    for (int i = 0; i < H8_TIMERS; i++) if ((address & 0xFF) >= first[i] && (address & 0xFF) <= last[i]) { *reg = (address & 0xFF) - first[i]; return &h->timer[i]; }
    return NULL;
}
static uint8_t timers_read(H8Chip *h, uint32_t address) {
    uint32_t reg; H8Timer *t = timer_at(h, address, &reg);
    if (t) return timer_read(t, reg);
    switch (address) {
    case 0xFFFF60: return h->running;
    case 0xFFFF61: return h->synchronise;
    case 0xFFFF62: return h->timer_mode;
    case 0xFFFF63: return h->timer_function;
    case 0xFFFF90: return h->outputs_on;
    default: return h->output_levels;
    }
}
static void timers_write(H8Chip *h, uint32_t address, uint8_t value) {
    uint32_t reg; H8Timer *t = timer_at(h, address, &reg);
    if (t) { timer_write(t, reg, value); return; }
    switch (address) {
    case 0xFFFF60: h->running = value | 0xE0; break;
    case 0xFFFF61: h->synchronise = value | 0xE0; break;
    case 0xFFFF62: h->timer_mode = value | 0x80; break;
    case 0xFFFF63: h->timer_function = value | 0xC0; break;
    case 0xFFFF90: h->outputs_on = value | 0xC0; break;
    case 0xFFFF91: h->output_levels = value | 0xEC; break;
    }
}

/* Serial ports (SCI) */

enum { TX_EMPTY = 0x80, RX_FULL = 0x40, TX_END = 4, TX_ON = 0x20 };

void h8_serial_reset(H8Serial *s) {
    for (int i = 0; i < H8_SERIAL_PORTS; i++) {
        s->port[i] = (H8SerialPort){ .divider = 0xFF, .tx_data = 0xFF, .status = 0x84, .status_read = 0xF8 };
        s->wait[i] = 0; s->sent_ready[i] = 0; s->bits[i] = 10;
    }
}

static void start_sending(H8Serial *s, int i) {
    s->sending[i] = s->port[i].tx_data;
    s->wait[i] = (int32_t)((uint32_t)(CLOCK / (s->rate[i] ? s->rate[i] : CLOCK / (32 * 256))) * s->bits[i]);      /* no rate set: what the registers have after a reset */
}

void h8_serial_run(H8Serial *s, int32_t time) {
    for (int i = 0; i < H8_SERIAL_PORTS; i++) {
        if (s->wait[i] <= 0 || (s->wait[i] -= time) > 0) continue;
        s->wait[i] = 0; s->sent[i] = s->sending[i]; s->sent_ready[i] = 1;
        if (s->port[i].status & TX_EMPTY) s->port[i].status |= TX_END;
        else { start_sending(s, i); s->port[i].status |= TX_EMPTY; }
    }
}

static void update_rate(H8Serial *s, int i) { static const int32_t clocks[4] = { 32, 128, 512, 2048 }; s->rate[i] = CLOCK / (clocks[s->port[i].mode & 3] * (s->port[i].divider + 1)); }

uint8_t h8_serial_read(H8Serial *s, uint32_t address) {
    uint32_t reg = address - SERIAL_START; H8SerialPort *p = &s->port[reg >> 3 & 1];
    switch (reg & 7) {
    case 0: return p->mode;
    case 1: return p->divider;
    case 2: return p->control;
    case 3: return p->tx_data;
    case 4: p->status_read = ~p->status & 0xF8; return p->status;
    case 5: return p->rx_data;
    }
    return 0;
}

void h8_serial_write(H8Serial *s, uint32_t address, uint8_t value) {
    uint32_t reg = address - SERIAL_START; int i = reg >> 3 & 1; H8SerialPort *p = &s->port[i];
    if (reg >= 16) return;
    switch (reg & 7) {
    case 0: {
        p->mode = value; update_rate(s, i);
        uint8_t mode = s->port[0].mode;                       /* also for port 1, a mistake of MFME. A bit too many or too few only changes the time it takes */
        s->bits[i] = (uint8_t)(10 + (mode >> 5 & 1) - (mode >> 6 & 1) + (mode >> 3 & 1)); break;
    }
    case 1: p->divider = value; update_rate(s, i); break;
    case 2: p->control = value; if (!(value & TX_ON)) p->status |= TX_EMPTY | TX_END; break;
    case 3: p->tx_data = value; break;
    case 4: {                                                 /* flags can be cleared after reading them as 1. status_read has 0 for those */
        uint8_t on = (value & 1) | (p->status & 2), keep = value | p->status_read;
        if (!(keep & TX_EMPTY) && p->control & TX_ON && !s->wait[i]) { start_sending(s, i); on |= TX_EMPTY; }
        p->status = (p->status & keep) | on; break;
    }
    }
}

void h8_serial_receive(H8Serial *s, uint8_t value, uint32_t port) { H8SerialPort *p = &s->port[port != 0]; p->rx_data = value; p->status |= RX_FULL; }

/* The chip */

void h8_chip_reset(H8Chip *h) {
    h->interrupt = NO_INTERRUPT; h->asleep = h->bad_access = 0;
    h->running = h->synchronise = 0xE0; h->timer_mode = 0x80; h->timer_function = 0xC0; h->outputs_on = h->output_levels = 0xFF;
    for (int i = 0; i < H8_TIMERS; i++) { timer_reset(&h->timer[i]); h->timer[i].vector = (uint8_t)(VECTOR_TIMERS + 4 * i); }
    h8_serial_reset(&h->serial);
    h->system_control = 0x0B; h->ram_on = h->one_mask = 1; h->mode = 0xC4; h->bus_release = 0xFE;
    h->edges = h->lines_on = h->lines = h->lines_read = h->high_a = h->high_b = 0; update_priorities(h);
    h->watchdog = 0x18; h->watchdog_count = h->watchdog_part = 0; h->watchdog_shift = 1; h->watchdog_reset = 0;
    h->no_interrupt = 1;
}

static void watchdog_run(H8Chip *h, int32_t time) {
    if (!(h->watchdog & 0x20)) return;
    uint32_t shift = h->watchdog_shift & 31;
    h->watchdog_part += (uint32_t)time; h->watchdog_count += h->watchdog_part >> shift; h->watchdog_part &= (1u << shift) - 1;
    if (h->watchdog_count <= 0xFF) return;
    h->watchdog_count &= 0xFF; h->watchdog |= 0x80;
    if (h->watchdog & 0x40) h->watchdog_reset = 1; else request(h, VECTOR_WATCHDOG);
}

void h8_chip_run(H8Chip *h, int32_t time) {
    h->interrupt = NO_INTERRUPT;
    timers_run(h, time);
    h8_serial_run(&h->serial, time);
    for (int i = 0; i < H8_SERIAL_PORTS; i++) {
        uint8_t wanted = h->serial.port[i].status & h->serial.port[i].control; uint32_t vector = (uint32_t)(VECTOR_SERIAL + 4 * i);
        if (wanted & RX_FULL) request(h, vector + 1);
        if (wanted & TX_EMPTY) request(h, vector + 2);
        if (wanted & TX_END) request(h, vector + 3);
    }
    watchdog_run(h, time);
}

static int in_ram(const H8Chip *h, uint32_t a) { return h->ram_on && a >= RAM_START && a < RAM_END; }
static int is_timer(uint32_t a) { return a >= TIMER_START && a < TIMER_END; }
static int is_port(uint32_t a) {
    switch (a) { case 0xFFFFC7: case 0xFFFFC9: case 0xFFFFCB: case 0xFFFFCE: case 0xFFFFCF: case 0xFFFFD1: case 0xFFFFD2: case 0xFFFFD3: case 0xFFFFD4: case 0xFFFFD6: return 1; }
    return 0;
}
static int is_serial(uint32_t a, uint32_t registers) { return a >= SERIAL_START && a < SERIAL_START + 16 && (a & 7) < registers; }

uint8_t h8_chip_read8(H8Chip *h, uint32_t a, const H8ChipHost *host, void *to) {
    if (in_ram(h, a)) return h->ram[a - RAM_START];
    if (a < REGISTERS) return host->read8(to, a);
    if (is_timer(a)) return timers_read(h, a);
    if (is_serial(a, 6)) return h8_serial_read(&h->serial, a);
    if (is_port(a)) return host->read_port(to, a);
    switch (a) {
    case 0xFFFFA8: return h->watchdog;
    case 0xFFFFA9: return (uint8_t)h->watchdog_count;
    case 0xFFFFF1: return h->mode;
    case 0xFFFFF2: return h->system_control;
    case 0xFFFFF3: return h->bus_release;
    case 0xFFFFF4: return h->edges;
    case 0xFFFFF5: return h->lines_on;
    case 0xFFFFF6: return h->lines_read = h->lines & 0x3F;
    case 0xFFFFF8: return h->high_a;
    case 0xFFFFF9: return h->high_b;
    }
    h->bad_access = 1; chip_message("Read8 from %08x @ %08x", a, h->pc); return 0;
}

void h8_chip_write8(H8Chip *h, uint32_t a, uint8_t value, const H8ChipHost *host, void *to) {
    if (in_ram(h, a)) { h->ram[a - RAM_START] = value; return; }
    if (a < REGISTERS) { host->write8(to, a, value); return; }
    if (is_timer(a)) { timers_write(h, a, value); return; }
    if (is_serial(a, 5)) { h8_serial_write(&h->serial, a, value); return; }
    if (is_port(a)) { host->write_port(to, a, value); return; }
    switch (a) {
    case 0xFFFFEF: h->wait_control = value; chip_message("WCER %02x @ %08x", value, h->pc); return;
    case 0xFFFFF1: chip_message("MDCR %02x @ %08x", value, h->pc); return;
    case 0xFFFFF2: h->system_control = value & 0xFD; h->ram_on = value & 1; h->one_mask = value >> 3 & 1; chip_message("SYSCR %02x @ %08x", h->system_control, h->pc); return;
    case 0xFFFFF3: h->bus_release = value; chip_message("BRCR %02x @ %08x", value, h->pc); return;
    case 0xFFFFF4: h->edges = value; chip_message("ISCR %02x @ %08x", value, h->pc); return;
    case 0xFFFFF5: h->lines_on = value; return;
    case 0xFFFFF6: h->lines &= (value | ~h->lines_read) & 0x3F; return;
    case 0xFFFFF8: h->high_a = value; update_priorities(h); return;
    case 0xFFFFF9: h->high_b = value; update_priorities(h); return;
    }
    chip_message("Write8 to %08x @ %08x", a, h->pc); h->bad_access = 1;
}

uint16_t h8_chip_read16(H8Chip *h, uint32_t a, const H8ChipHost *host, void *to) {
    if (in_ram(h, a)) return (uint16_t)(h->ram[a - RAM_START] << 8 | h->ram[(a - RAM_START + 1) & 0x1FF]);
    if (a < REGISTERS) return host->read16(to, a);
    if (is_timer(a)) { uint8_t high = timers_read(h, a); return (uint16_t)(high << 8 | timers_read(h, a + 1)); }
    switch (a) {
    case 0xFFFFA8: return h->watchdog | 0x18;
    case 0xFFFFA9: return (uint16_t)h->watchdog_count;
    case 0xFFFFF1: return 0;
    case 0xFFFFF2: return h->system_control;
    }
    chip_message("Read16 from %08x @ %08x", a, h->pc); return 0;
}

static void watchdog_control(H8Chip *h, uint8_t value) {
    static const uint8_t shifts[8] = { 1, 5, 6, 7, 8, 9, 11, 12 };
    h->watchdog = (h->watchdog & value & 0x80) | (value & 0x7F); h->watchdog_shift = shifts[value & 7];
    if (!(value & 0x20)) h->watchdog_count = h->watchdog_part = 0;
}

void h8_chip_write16(H8Chip *h, uint32_t a, uint16_t value, const H8ChipHost *host, void *to) {
    if (in_ram(h, a)) { h->ram[a - RAM_START] = (uint8_t)(value >> 8); h->ram[(a - RAM_START + 1) & 0x1FF] = (uint8_t)value; return; }
    if (a < REGISTERS) { host->write16(to, a, value); return; }
    if (is_timer(a)) { timers_write(h, a, (uint8_t)(value >> 8)); timers_write(h, a + 1, (uint8_t)value); return; }
    switch (a) {
    case 0xFFFFA8:                                            /* the watchdog can only be changed with a password */
        if (value >> 8 == 0xA5) watchdog_control(h, (uint8_t)value); else h->bad_access = 1;
        return;
    case 0xFFFFA9: if (value >> 8 == 0x5A) h->watchdog_count = value & 0xFF; else h->bad_access = 1; return;
    case 0xFFFFF1: case 0xFFFFF2: return;
    }
    chip_message("Write16 to %08x @ %08x", a, h->pc); h->bad_access = 1;
}
