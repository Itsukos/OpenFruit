#include "m5206.h"
namespace { constexpr int CYCLES_STOPPED = 20; enum { PLAIN, CACHED, FILLS_CACHE }; }
int Machine5206::find(uint32_t a, int fetch) {
    if (sim.started && (a & sim.select[0].mask) != sim.select[0].base) {
        for (int i = 1; i < SIM5206_SELECTS; i++) if (const auto &s = sim.select[i]; (a & s.mask) == s.base && s.writable) { waits((int)s.wait); return i; }
        return -1;
    }
    const int w = (int)sim.select[0].wait; waits(fetch == PLAIN ? w : fetch == CACHED ? 1 : w * 4 + 4); return 0;
}
int Machine5206::fetch_kind(uint32_t a) {
    if (!cache) return PLAIN;
    const uint32_t p = a & 0xFFFFFE00, n = a >> 4 & 31; if (p == page || lines[n] == p) return CACHED;
    lines[page_line] = page; page = p; page_line = n; return FILLS_CACHE;
}
uint8_t Machine5206::chip_read(uint32_t o) {
    if (o < 0x100) return sim5206_read8(&sim, 0xFF - o); if (o < 0x140) return timer5206_read8(&timer, 0x13F - o); if (o < 0x1C0) return uart5206_read(&uart, o - 0x140);
    if (o >= 0x1E0 && o < 0x200) return mbus5206_read(&mbus, o - 0x1E0);
    return o == 0x1C5 ? pin_direction : o == 0x1C9 ? (uint8_t)((port_in() & ~pin_direction) | (pins & pin_direction)) : 0;
}
void Machine5206::chip_write(uint32_t o, uint8_t v) {
    if (o >= 0x140 && o < 0x1C0) uart5206_write(&uart, o - 0x140, v); else if (o >= 0x1E0 && o < 0x200) mbus5206_write(&mbus, &bus_host, o - 0x1E0, v);
    else if (o == 0x1C5) pin_direction = v; else if (o == 0x1C9) { pins = v; if (pins != pins_before) { pins_before = pins; port_out(pins); } }
}
uint32_t Machine5206::get(uint32_t a, int size, int fetch) {
    if (chip_on && (a & 0xFFFFFC00) == chip_at) {
        const uint32_t o = a & 0x3FF; if (o < 0x100 && size > 1) return size == 2 ? sim5206_read16(&sim, 0xFF - o) : sim5206_read32(&sim, 0xFF - o); if (o >= 0x100 && o < 0x140 && size > 1) return size == 2 ? timer5206_read16(&timer, 0x13F - o) : timer5206_read32(&timer, 0x13F - o);
        uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | chip_read(o + (uint32_t)i); return v;
    }
    if (ram_on && (a & 0xFFFFE000) == ram_at) { waits(1); uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | own_ram[(a + (uint32_t)i) & 0x1FFF]; return v; }
    const int s = find(a, fetch); if (s < 0) { strange++; return 0xFFFFFFFFu >> (32 - 8 * size); } return outside_read(s, a - sim.select[s].base, size);
}
uint32_t Machine5206::read(uint32_t a, int size) { return get(a, size, PLAIN); }
void Machine5206::write(uint32_t a, int size, uint32_t v) {
    if (chip_on && (a & 0xFFFFFC00) == chip_at) {
        const uint32_t o = a & 0x3FF; auto pc = [](void *m) { return me(m)->regs.pc; };
        if (o < 0x100) { const uint32_t at = 0xFF - o; if (size == 1) sim5206_write8(&sim, pc, at, (uint8_t)v); else if (size == 2) sim5206_write16(&sim, pc, at, (uint16_t)v); else sim5206_write32(&sim, pc, at, v); }
        else if (o < 0x140) { const uint32_t at = 0x13F - o; if (size == 1) timer5206_write8(&timer, at, (uint8_t)v); else if (size == 2) timer5206_write16(&timer, at, (uint16_t)v); else timer5206_write32(&timer, at, v); }
        else for (int i = 0; i < size; i++) chip_write(o + (uint32_t)i, (uint8_t)(v >> 8 * (size - 1 - i)));
        return;
    }
    if (ram_on && (a & 0xFFFFE000) == ram_at) { waits(1); for (int i = 0; i < size; i++) own_ram[(a + (uint32_t)i) & 0x1FFF] = (uint8_t)(v >> 8 * (size - 1 - i)); return; }
    const int s = find(a, PLAIN); if (s < 0) strange++; else outside_write(s, a - sim.select[s].base, size, v);
}
struct Machine5206::Bus {
    template <int size> static uint32_t fetch(void *m, uint32_t a) { return me(m)->get(a, size, me(m)->fetch_kind(a)); }
    template <int size> static uint32_t in(void *m, uint32_t a) { return me(m)->read(a, size); }
    template <int size> static void out(void *m, uint32_t a, uint32_t v) { me(m)->write(a, size, v); }
    template <int size> static uint32_t in_space(void *m, uint32_t a, uint32_t) { return me(m)->read(a, size); }
    template <int size> static void out_space(void *m, uint32_t a, uint32_t, uint32_t v) { me(m)->write(a, size, v); }
    static int control(void *to, uint32_t n, uint32_t v) {
        Machine5206 *m = me(to);
        switch (n) {
        case 2: m->cache = v >> 31; if (v & 0x1000000) { m->lines = {}; m->waits(256); } return 1;
        case 4: case 5: return 1;                                                       // what may be cached
        case 0xC04: m->ram_at = v & 0xFFFFE000; m->ram_on = v & 1; return 1;
        case 0xC0F: m->chip_at = v & 0xFFFFFC00; m->chip_on = v & 1; return 1;
        }
        return 1;
    }
};
const M68kHost Machine5206::cpu_host = { Bus::fetch<2>, Bus::fetch<2>, Bus::fetch<4>, Bus::in<1>, Bus::in<2>, Bus::in<4>, Bus::out<1>, Bus::out<2>, Bus::out<4>,
    Bus::in_space<1>, Bus::in_space<2>, Bus::in_space<4>, Bus::out_space<1>, Bus::out_space<2>, Bus::out_space<4>, Bus::control, [](void *) {} };
const MbusHost Machine5206::bus_host = { [](void *m) { me(m)->bus_start(); }, [](void *m, uint8_t a, uint8_t, uint8_t *ack) { *ack = me(m)->bus_answers(a); }, [](void *m, uint8_t a, uint8_t) { me(m)->bus_stop(a); },
    [](void *m, uint8_t a, uint8_t at, uint8_t v) { me(m)->bus_write(a, at, v); }, [](void *m, uint8_t a, uint8_t at, uint8_t *v) { *v = me(m)->bus_read(a, at); } };
Machine5206::Machine5206() : cpu_memory((m68k_size + 7) / 8), cpu((M68k *)cpu_memory.data()) {}
void Machine5206::reset_chip() {
    regs = {}; strange = extra = 0; budget = 0; chip_on = ram_on = cache = false; chip_at = ram_at = 0; lines = {}; page = page_line = 0; pin_direction = pins = pins_before = 0; taken = {};
    sim = {}; sim.machine = this; sim5206_reset(&sim); timer = {}; timer5206_reset(&timer); uart = {}; uart5206_reset(&uart); mbus = {}; mbus.machine = this; mbus5206_reset(&mbus);
    uart.sent[0] = { [](void *m, uint8_t v) { me(m)->serial(0, v); }, this }; uart.sent[1] = { [](void *m, uint8_t v) { me(m)->serial(1, v); }, this };
    m68k_connect(cpu, M68K_COLDFIRE, 0xFFFFFFFF, &regs, &cpu_host, this); m68k_set_status(cpu, 0x2700); regs.dar[15] = read(0, 4); regs.pc = read(4, 4); extra = 0;
}
// control: the register that gives a source its level. Level 7 cannot be refused, so it only counts when the line changes.
void Machine5206::signal(int s, bool on, uint32_t mask_bit, uint32_t control) {
    if (!on || masked() >> mask_bit & 1) { taken[(size_t)s] = false; return; }
    const uint32_t level = sim.bytes[control] >> 2 & 7; if (!level || (level == 7 ? taken[(size_t)s] : level <= (m68k_status(cpu) >> 8 & 7))) return;
    extra += m68k_exception(cpu, 24 + level, regs.pc); m68k_set_status(cpu, (m68k_status(cpu) & ~0x700u) | level << 8); taken[(size_t)s] = true;
}
void Machine5206::interrupt(int line, bool on) { signal(line, on, (uint32_t)line, 0xEC - (uint32_t)line); }
int Machine5206::step() {
    before(); int cycles = m68k_stopped(cpu) ? CYCLES_STOPPED : m68k_step(cpu); cycles += extra; extra = 0; now += (uint64_t)cycles;
    timer5206_run(&timer, (uint32_t)cycles); signal(TIMER_1, timer.timer[1].events & 2, 9, 0xE3); signal(TIMER_2, timer.timer[0].events & 2, 10, 0xE2);
    if (uart.busy) uart5206_run(&uart, cycles);
    signal(UART_1, uart.port0.interrupts & uart.port0.interrupt_mask, 12, 0xE0); signal(UART_2, uart.port1.interrupts & uart.port1.interrupt_mask, 13, 0xDF);
    if (mbus.left) mbus5206_run(&mbus, &bus_host, cycles);
    signal(BUS, mbus.control & 0x40 && mbus.status & 2, 11, 0xE1);
    devices(cycles); return cycles;
}
void Machine5206::run(int microseconds) { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) budget -= step(); }
