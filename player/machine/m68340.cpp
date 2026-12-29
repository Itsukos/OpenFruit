#include "m68340.h"
namespace {
constexpr uint32_t MODULE_BASE = 0x3FF00;                                               // only MOVES with space 7 sees this
constexpr int CHANGES = 0x4000, IDLE = 20;
}
const Machine68340::Known &Machine68340::answers(uint32_t a) {
    Known &k = known[a >> 8 & 1023]; if (k.block != a >> 8) k = { a >> 8, (uint8_t)sim68340_find(&sim, a, 5), (uint8_t)sim68340_find_writable(&sim, a, 5) };
    return k;
}
// The registers of the chip are kept in reverse byte order: see src/chips.
uint32_t Machine68340::read(uint32_t a, int size, uint32_t space) {
    if (space == 7) { if (a == MODULE_BASE) return module_base; if (a >> 16 == 0xFFFF) return 0; }
    if (module_base & 1 && (a & 0xFFFFF000) == (module_base & 0xFFFFF000)) {
        uint32_t o = a & 0xFFF;
        if (o < 0x60) { o = 0x5F - o; return size == 1 ? sim68340_read8(&sim, &sim_host, o) : size == 2 ? sim68340_read16(&sim, &sim_host, o) : sim68340_read32(&sim, o); }
        if (o >= 0x600 && o < 0x680) { o = 0x67F - o; return size == 1 ? timer68340_read8(&timer, o) : size == 2 ? timer68340_read16(&timer, o) : timer68340_read32(&timer, o); }
        if (o >= 0x700 && o < 0x722) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | uart68340_read(&uart, &uart_host, o - 0x700 + (uint32_t)i); return v; }
        if (o >= 0x780 && o < 0x7C0) { o = 0x7BF - o; return size == 1 ? dma68340_read8(&dma, o) : size == 2 ? dma68340_read16(&dma, o) : dma68340_read32(&dma, o); }
        return 0;
    }
    int s = space == 5 ? answers(a).read : sim68340_find(&sim, a, space); if (!s) strange++; return outside_read(s, a, size);
}
void Machine68340::write(uint32_t a, int size, uint32_t v, uint32_t space) {
    if (space == 7) { if (a == MODULE_BASE) { module_base = v; return; } if (a >> 16 == 0xFFFF) return; }
    if (module_base & 1 && (a & 0xFFFFF000) == (module_base & 0xFFFFF000)) {
        uint32_t o = a & 0xFFF;
        if (o < 0x60) { forget(); o = 0x5F - o; size == 1 ? sim68340_write8(&sim, &sim_host, o, (uint8_t)v) : size == 2 ? sim68340_write16(&sim, &sim_host, o, (uint16_t)v) : sim68340_write32(&sim, &sim_host, o, v); }
        else if (o >= 0x600 && o < 0x680) { o = 0x67F - o; size == 1 ? timer68340_write8(&timer, o, (uint8_t)v) : size == 2 ? timer68340_write16(&timer, o, (uint16_t)v) : timer68340_write32(&timer, o, v); }
        else if (o >= 0x700 && o < 0x722) for (int i = 0; i < size; i++) uart68340_write(&uart, &uart_host, o - 0x700 + (uint32_t)i, (uint8_t)(v >> 8 * (size - 1 - i)));
        else if (o >= 0x780 && o < 0x7C0) { o = 0x7BF - o; size == 1 ? dma68340_write8(&dma, &dma_host, o, (uint8_t)v) : size == 2 ? dma68340_write16(&dma, &dma_host, o, (uint16_t)v) : dma68340_write32(&dma, &dma_host, o, v); }
        return;
    }
    int s = space == 5 ? answers(a).write : sim68340_find_writable(&sim, a, space); if (!s) strange++; outside_write(s, a, size, v);
}

struct Machine68340::Bus {
    template <int size> static uint32_t in(void *m, uint32_t a) { return me(m)->read(a, size); }
    template <int size> static void out(void *m, uint32_t a, uint32_t v) { me(m)->write(a, size, v); }
    template <int size> static uint32_t in_space(void *m, uint32_t a, uint32_t s) { return me(m)->read(a, size, s); }
    template <int size> static void out_space(void *m, uint32_t a, uint32_t s, uint32_t v) { me(m)->write(a, size, v, s); }
};
const M68kHost Machine68340::cpu_host = { Bus::in<2>, Bus::in<2>, Bus::in<4>, Bus::in<1>, Bus::in<2>, Bus::in<4>, Bus::out<1>, Bus::out<2>, Bus::out<4>,
    Bus::in_space<1>, Bus::in_space<2>, Bus::in_space<4>, Bus::out_space<1>, Bus::out_space<2>, Bus::out_space<4>, [](void *, uint32_t, uint32_t) { return 1; },
    [](void *m) { Machine68340 &a = *me(m); uart68340_reset(&a.uart, 1); dma68340_reset(&a.dma, 1); timer68340_reset(&a.timer, 1); a.sim.period_interrupt = 0; uart68340_update_timing(&a.uart, &uart_host); a.outside_reset(); } };
const Sim68340Host Machine68340::sim_host = { [](void *m) { return (uint32_t)me(m)->port_a_in(); }, [](void *m) { return (uint32_t)me(m)->port_b_in(); }, [](void *m, uint8_t v) { me(m)->port_a_out(v); }, [](void *m, uint8_t v) { me(m)->port_b_out(v); },
    [](void *m, uint32_t level, uint32_t vector) { me(m)->raise(level, vector); }, [](void *m) { return me(m)->clock; },
    [](void *m, uint32_t c) { Machine68340 &a = *me(m); a.clock = c; uart68340_update_timing(&a.uart, &uart_host); a.clock_changed(); } };
const Uart68340Host Machine68340::uart_host = { [](void *) { return 1u; }, [](void *m) { return me(m)->clock; } };
const DmaHost Machine68340::dma_host = { [](void *m, uint32_t a, uint32_t size) { return me(m)->read(a, (int)size); }, [](void *m, uint32_t a, uint32_t size, uint32_t v) { me(m)->write(a, (int)size, v); },
    [](void *m, uint32_t channel) { return (int)me(m)->dma_waits(channel ? 0 : 1); }, [](void *m, uint32_t channel, uint32_t, uint32_t, uint32_t, uint32_t) { me(m)->dma_started(channel ? 0 : 1); }, [](void *m, uint32_t channel, uint32_t) { me(m)->dma_stopped(channel ? 0 : 1); }, [](void *m) { return me(m)->mask(); } };

Machine68340::Machine68340() : cpu_memory((m68k_size + 7) / 8), cpu((M68k *)cpu_memory.data()) {
    sim.machine = uart.machine = dma.machine = this;
    uart.sent[0] = { [](void *m, uint8_t v) { me(m)->serial_a(v); }, this }; uart.sent[1] = { [](void *m, uint8_t v) { me(m)->serial_b(v); }, this };
}
void Machine68340::reset_chip() {
    regs = {}; module_base = 0; clock = 8388608; strange = 0; extra = 0; budget = 0;
    sim68340_reset(&sim); forget(); uart68340_reset(&uart, 0); timer68340_reset(&timer, 0); dma68340_reset(&dma, 0); uart68340_update_timing(&uart, &uart_host); clock_changed();
    m68k_connect(cpu, M68K_CPU32, 0xFFFFFFFF, &regs, &cpu_host, this); m68k_set_status(cpu, 0x2700);
    regs.dar[15] = read(0, 4); regs.pc = read(4, 4); strange = 0;
}
bool Machine68340::raise(uint32_t level, uint32_t vector) {
    if (level <= mask() && level != 7) return false;
    extra += m68k_exception(cpu, vector & 0xFF, regs.pc); m68k_set_status(cpu, (m68k_status(cpu) & ~0x700u) | level << 8); return true;
}
int Machine68340::step() {
    before(); int cycles = m68k_stopped(cpu) ? IDLE : m68k_step(cpu); cycles += extra; extra = 0; now += (uint64_t)cycles;
    timer68340_run(&timer, (uint32_t)cycles);
    for (int i = 1; i >= 0; i--) if (const Timer68340Registers &t = timer.timer[i]; t.status & 0x8000) raise(t.interrupt >> 8 & 7, t.interrupt & 0xFF);
    sim68340_run(&sim, cycles); if (sim.period_interrupt && raise(sim.interrupt >> 8 & 7, sim.interrupt & 0xFF)) sim.period_interrupt = 0;
    if (dma.running) dma68340_run(&dma, &dma_host);
    if (uart.busy) uart68340_run(&uart, cycles);
    if (uart.interrupt_mask & uart.interrupts) raise(uart.interrupt_level & 7, uart.vector);
    for (int i = 1; i >= 0; i--) if (const Dma68340Registers &d = dma.channel[i]; d.status & 0x80 && d.control & CHANGES) raise(d.interrupt >> 8 & 7, d.interrupt & 0xFF);
    devices(cycles); return cycles;
}
void Machine68340::run(int microseconds) { for (budget += microseconds * (clock / 1e6); budget > 0;) budget -= step(); }
