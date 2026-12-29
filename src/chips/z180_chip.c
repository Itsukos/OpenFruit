/* The inside of a Z180. See z180_chip.h. Written after MFME, and changed where Zilog's manual is clear:
   - The high byte of timer 1 went to its low byte.
   - Reading the low byte of a timer holds the high byte while the timer runs. MFME did it while the timer stood still.
   - DMA channel 1 never counted down, so it never ended.
   Kept, because the known machines run with it: the serial ports, CSI/O and TRAP never interrupt, the bits that enable the serial interrupts
   cannot be set, and DMA channel 0 also copies when only the main enable bit is on. */
#include "z180_chip.h"
enum { TMDR0L = 0x0C, TMDR0H, RLDR0L, RLDR0H, TCR, TMDR1L = 0x14, TMDR1H, RLDR1L, RLDR1H, SAR0L = 0x20, SAR0H, SAR0B, DAR0L, DAR0H, DAR0B, BCR0L, BCR0H, MAR1L, MAR1H, MAR1B, IAR1L, IAR1H,
    BCR1L = 0x2E, BCR1H, DSTAT, DMODE, DCNTL, IL, ITC, CBR = 0x38, BBR, CBAR, ICR = 0x3F };
enum { DME = 0x01, DIE0 = 0x04, DIE1 = 0x08, DE0 = 0x40, DE1 = 0x80 };   /* DSTAT */
enum { BURST = 0x02 << 1 };                                    /* DMODE */
enum { DREQ0 = 0x800, DREQ1 = 0x1000, TEND0 = 0x20000, TEND1 = 0x40000 };
enum { RDRF = 0x80, OVERRUN = 0x40, TDRE = 0x02 };             /* serial status */
enum { FROM_INT0 = 2, FROM_TIMER0 = 5, FROM_DMA0 = 7 };        /* pending */
typedef struct { Z180Chip *chip; const Z180ChipHost *host; void *to; } Context;

/* Serial ports */

static void set_rate(Z180Serial *s) {
    static const uint8_t bits[8] = { 8, 9, 9, 10, 9, 10, 10, 11 };
    int32_t cycles = (16 * (s->control_b & 0x20 ? 30 : 10) * (s->control_b & 8 ? 4 : 1)) << (s->control_b & 7);
    s->rate = 6144000 / cycles; s->character_time = cycles * bits[s->control_a & 7];
}

static void run_serial(Context *x, uint32_t port, int32_t cycles) {
    Z180Serial *s = &x->chip->serial[port];
    if (s->tx_left > 0) {
        s->tx_left -= cycles;
        if (s->tx_left <= 0) { x->host->sent(x->to, port, s->tx_now); if (!s->tx_waiting) s->status |= TDRE; }
    } else if (s->tx_waiting) { s->tx_waiting = 0; s->tx_now = s->tx_next; s->tx_left = s->character_time; s->status |= TDRE; }
    if (s->rx_left <= 0) return;
    s->rx_left -= cycles;
    if (s->rx_left > 0) return;
    s->rx_left = 0;
    if (s->status & RDRF) s->status |= OVERRUN; else { s->rx_data = s->rx_arriving; s->status |= RDRF; }
}

/* Registers */

static void set_map(Z180Chip *c) {
    uint32_t bank = c->io[CBAR] & 15, common = c->io[CBAR] >> 4;
    for (uint32_t i = 0; i < 16; i++) c->map[i] = ((i + (i < bank ? 0u : i < common ? c->io[BBR] : c->io[CBR])) << 12) & 0xFFFFF;
}

/* Reading TCR and the timer, or the timer twice, ends the timer's interrupt. */
static void timer_was_read(Z180Chip *c, int i) { if (c->timer_reads[i]) c->timer_done[i] = 0; c->timer_reads[i] = !c->timer_reads[i]; }

static int inside(const Z180Chip *c, uint32_t port) { return (((c->io[ICR] & 0xC0u) ^ port) & ~0x3Fu) == 0; }

static uint8_t read_port(void *to, uint32_t port) {
    static const uint8_t bits[0x40] = { [0x0A] = 0xEF, [0x1E] = 0x80, [SAR0B] = 0x0F, [DAR0B] = 0x0F, [MAR1B] = 0x0F, [0x2D] = 0x0F, [DSTAT] = 0xFD, [DMODE] = 0x3E, [IL] = 0xE0, [ITC] = 0xC7, [0x36] = 0xC3 };
    Context *x = to; Z180Chip *c = x->chip; uint8_t v = x->host->in(x->to, port); int i;
    if (!inside(c, port)) return v;
    port &= 0x3F;
    if (port < 0x0A) {
        Z180Serial *s = &c->serial[port & 1];
        switch (port >> 1) {
        case 0: if (!(s->control_a & 8)) s->status &= 0x8F; return s->control_a;
        case 1: return s->control_b;
        case 2: return s->status;
        case 3: return s->tx_next;
        default: s->status &= (uint8_t)~RDRF; return s->rx_data;
        }
    }
    switch (port) {
    case TMDR0L: case TMDR1L:
        i = port == TMDR1L; v = (uint8_t)c->timer[i];
        if (c->io[TCR] >> i & 1) { c->registers.owner |= (uint8_t)(1 << i); c->timer_high[i] = (uint8_t)(c->timer[i] >> 8); }
        timer_was_read(c, i); return v;
    case TMDR0H: case TMDR1H:
        i = port == TMDR1H; v = c->registers.owner >> i & 1 ? c->timer_high[i] : (uint8_t)(c->timer[i] >> 8);
        c->registers.owner &= (uint8_t)~(1 << i);
        timer_was_read(c, i); return v;
    case TCR:
        v = (uint8_t)(c->io[TCR] | c->timer_done[0] << 6 | c->timer_done[1] << 7);
        timer_was_read(c, 0); timer_was_read(c, 1); return v;
    }
    return bits[port] ? c->io[port] & bits[port] : c->io[port];
}

static void write_port(void *to, uint32_t port, uint8_t v) {
    /* The bits that cannot be written */
    static const uint8_t fixed[0x40] = { [0x0A] = 0x80, [TCR] = 0xC0, [0x12] = 0x02, [0x13] = 0x02, [0x1E] = 0x7F, [SAR0B] = 0xF0, [DAR0B] = 0xF0, [MAR1B] = 0xF0, [0x2D] = 0xF0, [DSTAT] = 0x33, [DMODE] = 0xC1, [IL] = 0x1F, [ITC] = 0x78, [0x36] = 0x3C };
    Context *x = to; Z180Chip *c = x->chip; uint8_t old; int i;
    x->host->out(x->to, port, v);
    if (!inside(c, port)) return;
    port &= 0x3F;
    if (port < 0x0A) {
        Z180Serial *s = &c->serial[port & 1];
        switch (port >> 1) {
        case 0: s->control_a = v; set_rate(s); break;
        case 1: s->control_b = v; set_rate(s); break;
        case 2: s->status &= v | 0xF6; break;
        case 3: if (s->control_a & 0x20 && s->status & TDRE) { s->tx_next = v; s->status &= (uint8_t)~TDRE; s->tx_waiting = 1; } break;
        }
        return;
    }
    old = c->io[port]; c->io[port] = (uint8_t)((old & fixed[port]) | (v & ~fixed[port]));
    switch (port) {
    case TMDR0L: case TMDR1L: i = port == TMDR1L; c->timer[i] = (uint16_t)((c->timer[i] & 0xFF00) | v); break;
    case TMDR0H: case TMDR1H: i = port == TMDR1H; c->timer[i] = (uint16_t)((c->timer[i] & 0xFF) | v << 8); break;
    case TCR: for (i = 0; i < 2; i++) if (~old & c->io[TCR] & 1 << i) c->timer[i] = 0; break;      /* starts with what is in RLDR */
    case DSTAT: if ((v & 0xA0) == 0x80 || (v & 0x50) == 0x40) c->io[DSTAT] |= DME; break;     /* DE is only written when DWE is 0 */
    case CBR: case BBR: case CBAR: set_map(c); break;
    }
}

/* Timers */

static void run_timers(Z180Chip *c, int32_t cycles) {
    int32_t total = c->prescaler + cycles;
    for (; total >= 20; total -= 20) for (int i = 0; i < 2; i++) {
        if (c->io[TCR] >> i & 1) {
            if (c->timer[i]) c->timer[i]--;
            else { c->timer[i] = (uint16_t)(c->io[i ? RLDR1L : RLDR0L] | c->io[i ? RLDR1H : RLDR0H] << 8); c->timer_done[i] = 1; c->timer_reads[i] = 0; }
        }
        if (c->io[TCR] >> (4 + i) & 1 && c->timer_done[i] && c->registers.iff1 && !c->after_ei) c->pending[FROM_TIMER0 + i] = 1;
    }
    c->prescaler = (uint8_t)total;
}

/* Copying memory */

static uint32_t get(const uint8_t *r, int bytes) { return r[0] | (uint32_t)r[1] << 8 | (bytes > 2 ? (uint32_t)r[2] << 16 : 0); }
static void put(uint8_t *r, int bytes, uint32_t v) { for (int i = 0; i < bytes; i++) r[i] = (uint8_t)(v >> 8 * i); }
static void copied(Z180Chip *c, int channel) {
    c->requests &= ~(channel ? TEND1 : TEND0); c->io[DSTAT] &= (uint8_t)~(channel ? DE1 : DE0);
    if (c->io[DSTAT] & (channel ? DIE1 : DIE0) && c->registers.iff1) c->pending[FROM_DMA0 + channel] = 1;
}

static int32_t run_dma0(Context *x, int32_t longest) {
    Z180Chip *c = x->chip; uint32_t from = get(&c->io[SAR0L], 3), to = get(&c->io[DAR0L], 3), count = get(&c->io[BCR0L], 2); int32_t time = 0;
    if (!count) { c->io[DSTAT] &= (uint8_t)~DE0; return 0; }
    static const uint32_t steps[4] = { 1, ~0u, 0, 0 };                                    /* up, down, stays, is a port */
    int32_t turns = c->io[DMODE] & BURST ? (int32_t)count : 1;                             /* a burst does half of what is left each time */
    do {
        uint32_t source = c->io[DMODE] >> 2 & 3, target = c->io[DMODE] >> 4 & 3; uint8_t v;
        if (count == 1) c->requests |= TEND0;
        if (source < 3 && target < 3) {
            if (source < 2 || target < 2) { v = x->host->read(x->to, from); x->host->write(x->to, to, v); from += steps[source]; to += steps[target]; }
        } else if ((source < 2 || target < 2) && c->requests & DREQ0) {
            if (source == 3) { v = read_port(x, from); x->host->write(x->to, to, v); }
            else write_port(x, to, x->host->read(x->to, from));
            from += steps[source]; to += steps[target];
            if (c->io[DCNTL] & 1) { c->requests &= ~(uint32_t)DREQ0; turns = 0; }
        }
        count--; turns -= 2; time += 6;
    } while (turns > 0 && time <= longest);
    put(&c->io[SAR0L], 3, from); put(&c->io[DAR0L], 3, to); put(&c->io[BCR0L], 2, count);
    if (!count) copied(c, 0);
    return time;
}

static int32_t run_dma1(Context *x) {
    Z180Chip *c = x->chip; uint32_t memory = get(&c->io[MAR1L], 3), port = get(&c->io[IAR1L], 2), count = get(&c->io[BCR1L], 2); uint8_t control = c->io[DCNTL];
    if (!(c->requests & DREQ1)) return 0;
    if (!count) { c->io[DSTAT] &= (uint8_t)~DE1; return 0; }
    if (count == 1) c->requests |= TEND1;
    if (control & 2) x->host->write(x->to, memory, x->host->in(x->to, port)); else x->host->out(x->to, port, x->host->read(x->to, memory));
    if (control & 2) c->requests &= ~(uint32_t)DREQ1;
    put(&c->io[MAR1L], 3, memory + (control & 1 ? ~0u : 1u)); put(&c->io[BCR1L], 2, --count);
    if (!count) copied(c, 1);
    return 6;
}

/* The processor */

static uint8_t read_memory(void *to, uint32_t a) { Context *x = to; return x->host->read(x->to, a); }
static void write_memory(void *to, uint32_t a, uint8_t v) { Context *x = to; x->host->write(x->to, a, v); }
static const Z180Host processor = { read_port, write_port, read_memory, write_memory };
static Z180Setup setup(Z180Chip *c) { Z180Setup s = { c->map, &c->after_ei, 0, 0 }; return s; }      /* MFME has no waiting time for memory and ports */

uint32_t z180_chip_instruction(Z180Chip *c, uint8_t first, const Z180ChipHost *host, void *to) {
    Context x = { c, host, to }; const Z180Setup s = setup(c); uint32_t time = z180_step(&c->registers, &s, first, &processor, &x);
    if (c->registers.halt == 2) { c->registers.halt = 1; c->registers.pc = (c->registers.pc + 1) & 0xFFFF; }      /* leaving adds 1, but SLP has 2 bytes */
    return time;
}
uint32_t z180_chip_interrupt(Z180Chip *c, uint32_t source, const Z180ChipHost *host, void *to) {
    Context x = { c, host, to }; const Z180Setup s = setup(c);
    c->previous_pc = 0xFFFFFFFF;
    return z180_interrupt(&c->registers, &s, (int)source, c->io[IL], 0xFF, &processor, &x);       /* no chip gives a vector, so it is FF */
}

static void spend(Z180Chip *c, int32_t cycles) { c->left -= cycles; run_timers(c, cycles); }

static void nmi(Context *x) {
    Z180Chip *c = x->chip; Z180Registers *r = &c->registers; uint32_t a;
    c->previous_pc = 0xFFFFFFFF; c->nmi = 0;
    if (r->halt) { r->halt = 0; r->pc = (r->pc + 1) & 0xFFFF; }
    c->io[DSTAT] &= (uint8_t)~DME; r->iff2 = r->iff1; r->iff1 = 0;
    r->sp = (r->sp - 2) & 0xFFFF; a = (r->sp + 1) & 0xFFFF;
    x->host->write(x->to, c->map[r->sp >> 12] | (r->sp & 0xFFF), (uint8_t)r->pc); x->host->write(x->to, c->map[a >> 12] | (a & 0xFFF), (uint8_t)(r->pc >> 8));
    r->pc = 0x66; spend(c, 11);
}

static int32_t interrupts(Context *x) {
    Z180Chip *c = x->chip;
    if (!c->registers.iff1 || c->after_ei) return 0;
    for (int i = 0; i < 3; i++) if (c->lines[i] && c->io[ITC] >> i & 1) { c->pending[FROM_INT0 + i] = 1; break; }
    for (uint32_t i = 0; i < 12; i++) if (c->pending[i]) { int32_t time = (int32_t)z180_chip_interrupt(c, i, x->host, x->to); c->pending[i] = 0; return time; }
    return 0;
}

static void instruction(Context *x) {
    Z180Chip *c = x->chip; Z180Registers *r = &c->registers; int32_t time = 3;
    spend(c, interrupts(x));
    c->after_ei = 0; c->previous_pc = r->pc;
    if (!r->halt) {
        r->r++; c->extra = 0;
        uint8_t first = x->host->read(x->to, c->map[r->pc >> 12 & 15] | (r->pc & 0xFFF)); r->pc = (r->pc + 1) & 0xFFFF;
        time = (int32_t)z180_chip_instruction(c, first, x->host, x->to) + c->extra;
    }
    spend(c, time); run_serial(x, 0, time); run_serial(x, 1, time);
}

int32_t z180_chip_run(Z180Chip *c, const Z180ChipHost *host, void *to) {
    Context x = { c, host, to };
    c->left = 200;
    if (c->nmi) nmi(&x);
    do {
        if (c->io[DSTAT] & DME) {
            if (c->io[DSTAT] & DE0 && c->io[DMODE] & BURST) spend(c, run_dma0(&x, c->left));       /* the processor waits */
            else { instruction(&x); spend(c, run_dma0(&x, 6)); spend(c, run_dma1(&x)); }
        }
        if (c->left < 1) break;
        instruction(&x);
    } while (c->io[DSTAT] & DME);
    return 200 - c->left;
}

void z180_chip_line(Z180Chip *c, uint32_t line, uint8_t on) {
    if (line != Z180_NMI) { if (line < 3) c->lines[line] = on; return; }
    if (on && !c->nmi_line) c->nmi = 1;
    c->nmi_line = on;
}

void z180_chip_reset(Z180Chip *c) {
    static const uint8_t start[0x40] = { [0] = 0x10, 0x10, 7, 7, [5] = 2, [0x0A] = 7, [RLDR0L] = 0xFF, 0xFF, [0x1E] = 0x7F, [DSTAT] = 0x30, [ITC] = 1, [0x36] = 0xC0, [CBAR] = 0xF0 };
    Z180Registers *r = &c->registers;
    c->previous_pc = 0; *r = (Z180Registers){ 0 }; r->af = 0x40; r->ix = r->iy = 0xFFFF;
    c->timer_reads[0] = c->timer_reads[1] = 0; c->requests = 0; c->prescaler = 0; c->nmi_line = c->nmi = c->after_ei = 0; c->unknown_0e0 = 0; c->unknown_0e5[0] = c->unknown_0e5[1] = 0;
    for (int i = 0; i < 0x40; i++) c->io[i] = start[i];
    for (int i = 0; i < 12; i++) c->pending[i] = 0;
    for (int i = 0; i < 3; i++) c->lines[i] = 0;
    set_map(c);
    for (int i = 0; i < 2; i++) {
        Z180Serial *s = &c->serial[i];
        c->timer_high[i] = c->timer_done[i] = 0; c->timer[i] = 0xFFFF;
        s->tx_left = s->rx_left = 0; s->control_a = 0x10; s->control_b = 7; s->status = TDRE; s->tx_waiting = 0;
    }
}
