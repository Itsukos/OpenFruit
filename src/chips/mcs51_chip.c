/* A whole 8051 and its relatives. See mcs51_chip.h. Names of registers are those of Intel's manual. */
#include "mcs51_chip.h"
#include "../cpu/mcs51/mcs51.h"

enum { P0 = 0x80, SP = 0x81, DPL = 0x82, DPH = 0x83, DPL1 = 0x84, DPH1 = 0x85, PCON = 0x87, TCON = 0x88, TMOD = 0x89, TL0 = 0x8A, TL1 = 0x8B, TH0 = 0x8C, TH1 = 0x8D, P1 = 0x90, SCON = 0x98, SBUF = 0x99, P2 = 0xA0, IE = 0xA8, SADDR = 0xA9,
    P3 = 0xB0, IPH = 0xB7, IP = 0xB8, SADEN = 0xB9, SCON1 = 0xC0, SBUF1 = 0xC1, UNLOCK = 0xC7, T2CON = 0xC8, RCAP2L = 0xCA, RCAP2H = 0xCB, TL2 = 0xCC, TH2 = 0xCD, PSW = 0xD0, ACC = 0xE0, B = 0xF0 };
enum { IT0 = 1, IE0 = 2, IT1 = 4, IE1 = 8, TR0 = 0x10, TF0 = 0x20, TR1 = 0x40, TF1 = 0x80 };      /* TCON */
enum { RI = 1, TI = 2, RB8 = 4, TB8 = 8, REN = 0x10, SM2 = 0x20 };                                 /* SCON */
enum { CP = 1, C_T2 = 2, TR2 = 4, EXEN2 = 8, TCLK = 0x10, RCLK = 0x20, EXF2 = 0x40, TF2 = 0x80 };  /* T2CON */
enum { IDLE = 1, POWER_DOWN = 2, SMOD = 0x80 };                                                    /* PCON */
enum { FROM_CLOCK, FROM_TIMER1, FROM_TIMER2 };

static const uint8_t times[256] = {
    1,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,2,1,2,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,4,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,2,4,1,2,2,2,2,2,2,2,2,2,2, 2,2,1,1,2,2,2,2,2,2,2,2,2,2,2,2,
    2,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,1,1,1,2,1,1,2,2,2,2,2,2,2,2, 2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1, 2,2,2,2,1,1,1,1,1,1,1,1,1,1,1,1 };

typedef struct { Mcs51Chip *chip; const Mcs51ChipHost *host; void *to; } Context;

/* Serial port */

static uint32_t serial_mode(const Mcs51Chip *c) { return c->special[SCON] >> 6; }

/* source: what gave this pulse. A character takes 16 pulses a bit. */
static void serial_clock(Mcs51Chip *c, int source) {
    uint8_t *scon = &c->special[SCON], t2con = c->special[T2CON]; uint32_t mode = serial_mode(c); int32_t rx = 0, tx = 0; int fast = c->special[PCON] >> 7;
    if (source == FROM_TIMER1) c->rate_half = (c->rate_half + 1) & (2 - fast);
    if (mode == 0) rx = tx = source == FROM_CLOCK ? 16 : 0;
    else if (mode == 2) rx = tx = source == FROM_CLOCK ? fast ? 6 : 3 : 0;
    else if (source == FROM_TIMER1) { tx = !(t2con & TCLK) && !c->rate_half; rx = !(t2con & RCLK) && !c->rate_half; }
    else if (source == FROM_TIMER2) { tx = (t2con & TCLK) != 0; rx = (t2con & RCLK) != 0; }
    c->tx_clock += tx; c->rx_clock += rx;
    if (c->tx_clock > 15) {
        c->tx_clock &= 15;
        if (c->tx_bits && !--c->tx_bits) { c->sent = 1; *scon |= TI; }
    }
    if (c->rx_clock <= 15) return;
    c->rx_clock &= 15;
    if (!c->rx_ready || !(*scon & REN)) return;
    if (mode == 3) *scon = (uint8_t)((*scon & ~RB8) | c->bit9 << 2);
    c->special[SBUF] = c->rx_data; c->rx_ready = 0;
    if (mode != 3 || c->bit9 || !(*scon & SM2)) *scon |= RI;
}

static void send(Mcs51Chip *c, uint8_t value) {
    uint32_t mode = serial_mode(c);
    c->tx_data = value; c->tx_bits = mode < 2 ? 10 : 11;
    if (mode == 3) c->bit9 = c->special[SCON] >> 3 & 1;
}

/* Timers */

/* Adds to timer 0 or 1. Returns whether it went past the end. */
static int count(Mcs51Chip *c, int timer, uint32_t mode, uint32_t pulses) {
    uint8_t *low = &c->special[TL0 + timer], *high = &c->special[TH0 + timer]; uint32_t n; int over;
    if (mode == 0) { n = (uint32_t)(*high << 5 | (*low & 0x1F)) + pulses; *high = (uint8_t)(n >> 5); *low = n & 0x1F; return n > 0x1FFF; }
    if (mode == 1) { n = (uint32_t)(*high << 8 | *low) + pulses; *high = (uint8_t)(n >> 8); *low = (uint8_t)n; return n > 0xFFFF; }
    n = *low + pulses; over = n > 0xFF;
    if (over && mode == 2) n += *high;
    *low = (uint8_t)n; return over;
}

static void timers_run(Mcs51Chip *c, uint32_t time) {
    uint8_t *tcon = &c->special[TCON], tmod = c->special[TMOD]; uint32_t mode0 = tmod & 3, mode1 = tmod >> 4 & 3;
    if (*tcon & TR0) {
        uint32_t pulses = tmod & 4 ? (uint32_t)c->pulses[0] : time;
        c->pulses[0] = 0;
        if (tmod & 8 && !(*tcon & IE0)) pulses = 0;
        if (count(c, 0, mode0, pulses)) *tcon |= TF0;
    }
    if (*tcon & TR1 && mode0 == 3) { uint32_t n = c->special[TH0] + time; if (n > 0xFF) *tcon |= TF1; c->special[TH0] = (uint8_t)n; }
    if (mode0 == 3) {                                         /* timer 1 always runs, but can only make a rate for the serial port */
        c->pulses[1] = 0;
        if (mode1 != 3 && count(c, 1, mode1, time)) serial_clock(c, FROM_TIMER1);
    } else if (*tcon & TR1) {
        uint32_t pulses = tmod & 0x40 ? (uint32_t)c->pulses[1] : time;
        c->pulses[1] = 0;
        if (tmod & 0x80 && !(*tcon & IE1)) pulses = 0;
        if (mode1 != 3 && count(c, 1, mode1, pulses)) { *tcon |= TF1; serial_clock(c, FROM_TIMER1); }
    }
}

static void timer2_run(Mcs51Chip *c, uint32_t time) {
    uint8_t *s = c->special, *t2con = &s[T2CON]; int for_serial = (*t2con & (TCLK | RCLK)) != 0; uint32_t reload = (uint32_t)(s[RCAP2H] << 8 | s[RCAP2L]);
    if (!(*t2con & TR2)) return;
    uint32_t n = (uint32_t)(s[TH2] << 8 | s[TL2]) + (*t2con & C_T2 ? (uint32_t)c->pulses[2] : for_serial ? 6 * time : time); int over = n > 0xFFFF;
    c->pulses[2] = 0;
    if (for_serial) { if (over) { n += reload; serial_clock(c, FROM_TIMER2); } }
    else {
        int pulse = *t2con & EXEN2 && c->capture_pulses > 0;
        if (over) *t2con |= TF2;
        if (*t2con & CP) { if (pulse) { s[RCAP2H] = (uint8_t)(n >> 8); s[RCAP2L] = (uint8_t)n; c->capture_pulses = 0; } }
        else if (over) n += reload;
        else if (pulse) { n += reload; c->capture_pulses = 0; }
    }
    s[TH2] = (uint8_t)(n >> 8); s[TL2] = (uint8_t)n;
}

/* Memory and special registers */

static uint8_t read_ram(void *to, uint8_t a) { Context *x = to; uint8_t v = a <= x->chip->ram_top ? x->chip->ram[a] : 0xFF; x->host->ram_read(x->to, a, v); return v; }
static void write_ram(void *to, uint8_t a, uint8_t v) { Context *x = to; if (a <= x->chip->ram_top) { x->chip->ram[a] = v; x->host->ram_written(x->to, a, v); } }
static uint8_t program(void *to, uint32_t a) { Context *x = to; return x->host->program(x->to, a); }
static uint8_t read_external(void *to, uint32_t a) { Context *x = to; return x->host->read_external(x->to, a); }
static void write_external(void *to, uint32_t a, uint8_t v) { Context *x = to; x->host->write_external(x->to, a, v); }
static uint32_t external_address(void *to, uint32_t offset, uint32_t mask) { Context *x = to; return mask == 0xFF ? (offset & 0xFF) | (uint32_t)x->chip->special[P2] << 8 : offset; }

/* Which kind of chip has this register: 0 all, 1 from the 8052, 2 from the 80C52, 3 the 80C552, 4 none. */
static int kind_with(uint8_t a) {
    switch (a) {
    case P0: case SP: case DPL: case DPH: case PCON: case TCON: case TMOD: case TL0: case TL1: case TH0: case TH1: case P1: case SCON: case SBUF: case P2: case IE: case P3: case IP: case PSW: case ACC: case B: return 0;
    case DPL1: case DPH1: case T2CON: case RCAP2L: case RCAP2H: case TL2: case TH2: return 1;
    case SADDR: case IPH: case SADEN: return 2;
    case 0x86: case 0x8E: case 0xC9: case 0xD8: return 3;
    }
    return 4;
}
static int kind_of(const Mcs51Chip *c) { return c->features & 0x10 ? 3 : c->features & 6 ? 2 : c->features & 1; }

static uint8_t read_special(void *to, uint8_t a) {
    Context *x = to; Mcs51Chip *c = x->chip; int kind = kind_of(c);
    if (kind_with(a) > kind) { chip_message("attemping to read an invalid/non-implemented SFR address: %x at 0x%04x\n", a, c->pc); return 0xFF; }
    if (a == P0 || a == P1 || a == P2 || a == P3) return c->changes ? c->special[a] : (uint8_t)(x->host->read_port(x->to, a >> 4 & 3) & c->special[a]);
    if (kind == 3 && a == IPH) return 0xFF;
    if (a == 0x86) return c->special[a] & 1;
    return c->special[a];
}

static void set_levels(Mcs51Chip *c, uint8_t low, uint8_t high) { for (int i = 0; i < 8; i++) c->levels[i] = (uint8_t)((low >> i & 1) | (high >> i & 1) << 1); }

static void write_special(void *to, uint8_t a, uint8_t v) {
    Context *x = to; Mcs51Chip *c = x->chip; int kind = kind_of(c);
    if (kind == 3) {
        if (a == SBUF1) { send(c, v); return; }               /* the second serial port. MFME uses the first one for it */
        if (a == UNLOCK) { c->unlock = v == 0xAA && !c->unlock ? 1 : v == 0x55 && c->unlock == 1 ? 2 : 0; return; }
        if (a == IPH) return;
        if (a == 0x86) v &= 1;
    }
    if (kind_with(a) > kind) { chip_message("attemping to write to an invalid/non-implemented SFR address: %x at 0x%04x, data=%x\n", a, c->pc, v); return; }
    switch (a) {
    case P0: case P1: case P2: case P3: x->host->write_port(x->to, a >> 4 & 3, v); break;
    case SBUF: send(c, v); return;                            /* reading it gives the last character that came */
    case PSW: case ACC: c->parity_old |= 1; break;
    case IP: set_levels(c, v, kind >= 2 ? c->special[IPH] : 0); break;
    case IPH: set_levels(c, c->special[IP], v); break;
    }
    c->special[a] = v;
}

/* Interrupts */

static void interrupt_done(void *to) {
    Mcs51Chip *c = ((Context *)to)->chip;
    if (c->level >= 0) c->active &= (uint8_t)~(1 << c->level);
    for (c->level = 2; c->level >= 0 && !(c->active >> c->level & 1); c->level--) ;
}

static void interrupts(Context *x) {
    Mcs51Chip *c = x->chip; uint8_t *s = c->special, *tcon = &s[TCON]; int best = -1; int32_t level = -1;
    uint8_t wanted = (uint8_t)((*tcon >> 1 & 1) | (*tcon >> 5 & 1) << 1 | (*tcon >> 3 & 1) << 2 | *tcon >> 7 << 3 | ((s[SCON] & (RI | TI)) != 0) << 4);
    if (c->features & 1) wanted |= (uint8_t)(((s[T2CON] & (TF2 | EXF2)) != 0) << 5);
    if (c->features & 0x16) wanted |= (uint8_t)(((s[SCON1] & (RI | TI)) != 0) << 6);
    wanted &= s[IE] & 0x80 ? s[IE] : 0;
    if (!wanted) return;
    if (c->features & 2) { s[PCON] &= ~IDLE; if (wanted & 1 && *tcon & (IE0 | IE1)) s[PCON] &= ~POWER_DOWN; }
    for (int i = 0; i < c->interrupts; i++) if (wanted >> i & 1 && c->levels[i & 7] > level) { best = i; level = c->levels[i & 7]; }
    if (c->active && c->level >= level) return;
    uint32_t vector = best < 0 ? 0 : (uint32_t)(best << 3 | 3);
    /* A program that waits for INT0 with JB P3.2,$ would never notice that it has been. */
    if (program(x, c->pc) == 0x20 && program(x, (uint16_t)(c->pc + 1)) == 0xB2 && program(x, (uint16_t)(c->pc + 2)) == 0xFD) c->pc += 3;
    write_ram(x, (uint8_t)(s[SP] + 1), (uint8_t)c->pc); s[SP] += 2; write_ram(x, s[SP], (uint8_t)(c->pc >> 8));
    c->pc = (uint16_t)vector; c->time += 2; c->level = level; c->active |= (uint8_t)(1u << (level & 31));
    switch (vector) {                                         /* the flags of the serial port and timer 2 stay */
    case 0x03: if (*tcon & IT0) *tcon &= ~IE0; break;
    case 0x0B: *tcon &= ~TF0; break;
    case 0x13: if (*tcon & IT1) *tcon &= ~IE1; break;
    case 0x1B: *tcon &= ~TF1; break;
    }
}

void mcs51_chip_line(Mcs51Chip *c, uint32_t line, int on) {
    uint8_t *tcon = &c->special[TCON]; uint32_t bit = 1u << (line & 31), rising = on ? ~c->lines & bit : 0;
    switch (line) {
    case MCS51_INT0: case MCS51_INT1: {
        uint8_t edge = line ? IT1 : IT0, flag = line ? IE1 : IE0;
        if (on ? !(*tcon & edge) || rising : 0) *tcon |= flag;
        if (!on && !(*tcon & edge)) *tcon &= (uint8_t)~flag;
        break;
    }
    case MCS51_RX: if (on && c->special[IE] & 0x10 && c->special[SCON] & REN && serial_mode(c) < 2) c->rx_bits = 10; break;
    case MCS51_T0: if (rising && *tcon & TR0) c->pulses[0]++; break;
    case MCS51_T1: if (rising && *tcon & TR1) c->pulses[1]++; break;
    case MCS51_T2: if (rising && c->features & 1 && *tcon & TR1) c->pulses[2]++; break;      /* MFME looks at timer 1's switch here */
    case MCS51_T2EX: if (rising && c->features & 1) { c->special[T2CON] |= EXF2; c->capture_pulses++; } break;
    }
    c->lines = on ? c->lines | bit : c->lines & ~bit;
}

/* The chip */

void mcs51_chip_reset(Mcs51Chip *c, const Mcs51ChipHost *host, void *to) {
    static const uint8_t zero[] = { PSW, ACC, B, IP, IE, SCON, TCON, TMOD, PCON, TH1, TH0, TL1, TL0 }, zero_8052[] = { T2CON, RCAP2L, RCAP2H, TL2, TH2 }, zero_80c52[] = { IPH, SADDR, SADEN }, zero_80c552[] = { SCON1, T2CON, 0xC9, 0xE8, 0xF8, 0x91, 0x86 }, ports[] = { P3, P2, P1, P0 };
    Context x = { c, host, to }; uint8_t *s = c->special; int second = s[c->pointer_choice] & 1;
    c->lines = 0; c->pulses[0] = c->pulses[1] = c->pulses[2] = c->capture_pulses = 0; c->active = 0; c->level = -1; c->pc = 0; c->parity_old |= 1;
    s[second ? DPH1 : DPH] = s[second ? DPL1 : DPL] = 0; s[SP] = 7;
    for (unsigned i = 0; i < sizeof zero; i++) s[zero[i]] = 0;
    set_levels(c, 0, 0);
    for (unsigned i = 0; i < sizeof ports; i++) write_special(&x, ports[i], 0xFF);
    if (c->features & 1) { for (unsigned i = 0; i < sizeof zero_8052; i++) s[zero_8052[i]] = 0; c->pointer_choice = 0xA2; }
    if (c->features & 4) for (unsigned i = 0; i < sizeof zero_80c52; i++) s[zero_80c52[i]] = 0;
    if (c->features & 0x16) { for (unsigned i = 0; i < sizeof zero_80c552; i++) s[zero_80c552[i]] = 0; c->pointer_choice = 0x86; c->unlock = 0; }
}

static void parity(Mcs51Chip *c) { if (c->parity_old) { c->special[PSW] = (uint8_t)((c->special[PSW] & 0xFE) | __builtin_parity(c->special[ACC])); c->parity_old = 0; } }

static void chip_run(Context *x, int32_t time) {
    timers_run(x->chip, (uint32_t)time);
    if (x->chip->features & 1) timer2_run(x->chip, (uint32_t)time);
    for (int32_t i = 0; i < time; i++) serial_clock(x->chip, FROM_CLOCK);
    interrupts(x);
}

int32_t mcs51_chip_run(Mcs51Chip *c, const Mcs51ChipHost *host, void *to) {
    static const Mcs51Host cpu = { program, read_ram, write_ram, read_special, write_special, external_address, read_external, write_external, interrupt_done };
    Context x = { c, host, to }; const uint8_t *pcon = &c->special[PCON];
    c->left = c->time = 0;
    interrupts(&x);
    if (c->features & 2 && *pcon & POWER_DOWN) return 0;
    if (c->features & 2 && *pcon & IDLE) { c->left = -1; chip_run(&x, 1); return 1; }
    c->previous_pc = c->pc;
    uint8_t first = host->program(to, c->pc++);
    c->time = times[first];
    parity(c);
    const Mcs51State state = { &c->pc, c->ram, c->special, &c->changes, c->special[c->pointer_choice] & 1 ? DPL1 : DPL };
    mcs51_execute(&state, first, &cpu, &x);
    c->parity_old = 1; c->left = -c->time;
    if (c->features & 2 && *pcon & POWER_DOWN) return -c->left;
    chip_run(&x, c->time);
    return c->features & 2 && *pcon & IDLE && !(*pcon & POWER_DOWN) ? -c->left : c->time;
}
