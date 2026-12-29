/* What a 68340 has around its processor. See sim68340.h. */
#include "sim68340.h"

enum { SELECT_ON = 1, SELECT_READ_ONLY = 8 };
enum { PERIOD_SLOW = 0x100, WATCHDOG_SLOW = 0x200, WATCHDOG_ON = 0x80, PORT_B_ALL = 0x1000 };
enum { MODULE = 0x00, CLOCK = 0x04, PORT_A = 0x10, DIRECTION_A = 0x12, PORT_B = 0x18, PORT_B_2 = 0x1A, DIRECTION_B = 0x1C, PINS_B = 0x1E, PROTECTION = 0x20, PERIOD = 0x24, SERVICE = 0x26, SELECTS = 0x40 };

void sim68340_reset(Sim68340 *s) {
    s->module = 0x608F; s->protection = 0x0F00; s->interrupt = 15; s->period = s->service = 0; s->clock_control = (uint16_t)((s->clock_control & 0xFFE7) | 0x3F00);
    s->pins_a1 = 0xFF; s->pins_a2 = 0; s->direction_a = 0; s->output_a = 0; s->pins_b = 0xFF; s->direction_b = 0;
    for (int i = 0; i < SIM68340_SELECTS; i++) s->select_register[i].base &= ~3u;
    s->last_service = s->period_left = s->period_interrupt = 0; s->watchdog_cycles = s->watchdog_length = 0; s->watchdog_expired = 0;
    for (int i = 0; i < 4; i++) s->unknown_74[i] = 0;
}

static void set_period(Sim68340 *s, uint32_t clock) { s->period_length = (clock >> 15) << (s->period & PERIOD_SLOW ? 11 : 2); }
static void set_watchdog(Sim68340 *s, uint32_t clock) {
    static const uint32_t length[8] = { 0x200, 0x800, 0x2000, 0x8000, 0x40000, 0x100000, 0x400000, 0x1000000 };
    s->watchdog_length = (int32_t)(length[(s->period & WATCHDOG_SLOW ? 4 : 0) + (s->protection >> 4 & 3)] * (clock >> 15));
}
static void clock_written(Sim68340 *s, const Sim68340Host *host) {
    s->clock_control |= 8; uint32_t clock = (0x20000u << (s->clock_control >> 14)) * ((s->clock_control >> 8 & 63) + 1u);
    if (clock != host->clock(s->machine)) host->set_clock(s->machine, clock);
    set_period(s, clock); set_watchdog(s, clock);
}
static void port_a_written(Sim68340 *s, const Sim68340Host *host) {
    uint8_t out = (uint8_t)((s->data_a & s->direction_a) | (s->input_a & ~s->direction_a)); s->changed_a = out ^ s->output_a; s->output_a = out;
    if (s->changed_a & s->pins_a1) host->write_a(s->machine, out & (uint8_t)s->pins_a1);
}
static void port_b_written(Sim68340 *s, const Sim68340Host *host) {
    uint8_t pins = (uint8_t)~s->pins_b; if (!pins) return;                /* pins that do something else */
    host->write_b(s->machine, (uint8_t)(((s->output_b & s->direction_b & (s->module & PORT_B_ALL ? 0xFD : 0xF1)) | (s->input_b & ~s->direction_b)) & pins));
}
/* i counts from the end. */
static void select_written(Sim68340 *s, int i, int mask_too) {
    int n = SIM68340_SELECTS - 1 - i; uint32_t mask = s->select_register[i].mask, base = s->select_register[i].base;
    if (mask_too) s->mask[n] = s->select[n].mask = mask | 0xFF; else s->base[n] = s->select[n].base = base & 0xFFFFFF00;
    if (n == 2 && s->mask[n] & s->base[n]) {                              /* seen with a real program. Not checked for the others */
        chip_message("Sim40 CS2 Dodgy mask %08x %08x !", s->mask[n], s->base[n]); s->mask[n] &= ~s->base[n]; s->select[n].mask = s->mask[n];
    }
    if (mask_too) { s->space[n].ignored = s->select[n].spaces_ignored = ~mask >> 4 & 15; s->select[n].wait = mask >> 2 & 3; }
    s->space[n].value = s->select[n].space = (~mask & base) >> 4 & 15;
}

/* Acts on a write that has already been stored. */
static void written(Sim68340 *s, const Sim68340Host *host, uint32_t offset) {
    uint32_t address = (0x5F - offset) & 0xFE;
    if (address >= SELECTS && address < 0x60) { uint32_t n = (address - SELECTS) / 8; select_written(s, (int)(SIM68340_SELECTS - 1 - n), !(address & 4)); return; }
    switch (address) {
    case MODULE: case 0x06: case 0x14: case 0x16: case 0x22: break;
    case CLOCK: clock_written(s, host); break;
    case DIRECTION_A: s->changed_direction_a = s->last_direction_a ^ (uint8_t)s->direction_a; s->last_direction_a = (uint8_t)s->direction_a; port_a_written(s, host); break;
    case PORT_A: port_a_written(s, host); break;
    case PORT_B: case PORT_B_2: s->output_b = (uint8_t)s->data_b; port_b_written(s, host); break;
    case DIRECTION_B: s->changed_direction_b = s->last_direction_b ^ (uint8_t)s->direction_b; s->last_direction_b = (uint8_t)s->direction_b; port_b_written(s, host); break;
    case PINS_B: port_b_written(s, host); break;
    case PROTECTION: set_watchdog(s, host->clock(s->machine)); break;
    case PERIOD: { uint32_t clock = host->clock(s->machine); set_watchdog(s, clock); set_period(s, clock); break; }
    case SERVICE: if (s->last_service == 0x55 && s->service == 0xAA) s->watchdog_cycles = 0; s->last_service = (uint8_t)s->service; s->service = 0; break;
    default: chip_message("Sim40 write %02x", address);
    }
}

static uint16_t word(const Sim68340 *s, uint32_t offset) { return (uint16_t)(s->bytes[offset] << 8 | s->bytes[offset - 1]); }
static uint8_t in_a(const Sim68340 *s, uint32_t pins) { return (uint8_t)((s->output_a & s->direction_a) | (pins & ~s->direction_a)); }
static uint8_t in_b(const Sim68340 *s, uint32_t pins) { return (uint8_t)((s->output_b & s->direction_b) | (pins & ~s->direction_b)); }
uint8_t sim68340_read8(Sim68340 *s, const Sim68340Host *host, uint32_t offset) {
    uint32_t address = (0x5F - offset) & 0xFE;
    return address == PORT_A ? in_a(s, host->read_a(s->machine)) : address == PORT_B ? in_b(s, host->read_b(s->machine)) : s->bytes[offset];
}
uint16_t sim68340_read16(Sim68340 *s, const Sim68340Host *host, uint32_t offset) {
    uint32_t address = (0x5F - offset) & 0xFE;
    if (address == PORT_A) return in_a(s, s->input_a = (uint8_t)host->read_a(s->machine));
    if (address == PORT_B) return in_b(s, s->input_b = (uint8_t)host->read_b(s->machine));
    return word(s, offset);
}
uint32_t sim68340_read32(const Sim68340 *s, uint32_t offset) { return (uint32_t)word(s, offset) << 16 | word(s, offset - 2); }
void sim68340_write8(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint8_t value) { s->bytes[offset] = value; written(s, host, offset); }
void sim68340_write16(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint16_t value) { s->bytes[offset] = (uint8_t)(value >> 8); s->bytes[offset - 1] = (uint8_t)value; written(s, host, offset); }
void sim68340_write32(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint32_t value) { for (uint32_t i = 0; i < 4; i++) s->bytes[offset - i] = (uint8_t)(value >> (24 - 8 * i)); written(s, host, offset); }

void sim68340_run(Sim68340 *s, int32_t cycles) {
    uint8_t count = (uint8_t)s->period;
    if (!count) s->period_left = 0;
    else {
        if (!s->period_left) s->period_left = count;
        s->period_cycles += (uint32_t)cycles;
        while (s->period_length && s->period_length <= s->period_cycles) {           /* MFME never ends if the length is 0 */
            s->period_cycles -= s->period_length;
            if (!--s->period_left) { if (s->interrupt >> 8 & 7) s->period_interrupt = 1; s->period_left = count; }
        }
    }
    if (s->protection & WATCHDOG_ON) { s->watchdog_cycles += cycles; if (s->watchdog_length <= s->watchdog_cycles) s->watchdog_expired = 1; }
}

void sim68340_interrupt(Sim68340 *s, const Sim68340Host *host, uint32_t level, uint32_t vector) { host->interrupt(s->machine, level, 1u << (level & 31) & s->autovector ? level + 0x18 : vector); }

static int answers(const Sim68340 *s, int n, uint32_t address, uint32_t space) {
    uint32_t base = s->base[n]; return (address & base) == base && (s->mask[n] & address) == (~base & address) && (s->space[n].ignored & space) == s->space[n].value;
}
int sim68340_find(const Sim68340 *s, uint32_t address, uint32_t space) {
    if (!(s->select_register[SIM68340_SELECTS - 1].base & SELECT_ON) || answers(s, 0, address, space)) return 1;      /* before it is set up, the first one answers everywhere */
    for (int n = 1; n < SIM68340_SELECTS; n++) if (s->select_register[SIM68340_SELECTS - 1 - n].base & SELECT_ON && answers(s, n, address, space)) return n + 1;
    return 0;
}
int sim68340_find_writable(const Sim68340 *s, uint32_t address, uint32_t space) {
    if (!(s->select_register[SIM68340_SELECTS - 1].base & SELECT_ON)) return 1;
    for (int n = 0; n < SIM68340_SELECTS; n++) { uint32_t r = s->select_register[SIM68340_SELECTS - 1 - n].base; if ((n == 0 || r & SELECT_ON) && answers(s, n, address, space) && !(r & SELECT_READ_ONLY)) return n + 1; }
    return 0;
}
