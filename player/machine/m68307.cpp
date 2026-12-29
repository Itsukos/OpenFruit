#include "m68307.h"
#include <algorithm>
namespace { constexpr int CYCLES_STOPPED = 20, BUS_TIME = 5000; }
uint8_t Machine68307::sim_read(uint32_t o) {
    if (o != PBDAT && o != PBDAT + 1) return sim[o];
    uint16_t pins = sim_word(PBDDR) & (uint16_t)~sim_word(PBCNT), v = (uint16_t)((sim_word(PBDAT) & pins) | (port_b_in() & ~pins)); return (uint8_t)(o == PBDAT ? v >> 8 : v);
}
void Machine68307::sim_write(uint32_t o, int size, uint32_t v) {
    const uint8_t a = sim[PADAT + 1]; const uint16_t b = sim_word(PBDAT);
    for (int i = 0; i < size && o + (uint32_t)i < sim.size(); i++) sim[o + (uint32_t)i] = (uint8_t)(v >> 8 * (size - 1 - i));
    auto touched = [&](uint32_t place) { return o < place + 2 && o + (uint32_t)size > place; };
    if (touched(PADAT)) port_a_out(a ^ sim[PADAT + 1], sim[PADAT + 1]);
    if (touched(PBDAT) && b != sim_word(PBDAT)) port_b_out(b ^ sim_word(PBDAT), sim_word(PBDAT));
    if (touched(PIVR)) vectors_set = true;                                              // before that there are no interrupts
    if (o + (uint32_t)size > SELECTS) for (uint32_t i = 0; i < 4; i++) { uint16_t r = sim_word(SELECTS + i * 4), m = sim_word(SELECTS + i * 4 + 2); base[i] = (r & 0x1FFCu) << 11; mask[i] = (m & 0x1FFCu) << 11; on[i] = r & 1; }
}
uint8_t Machine68307::mbus_read(uint32_t o) {
    switch (o) { case 1: return mbus.address; case 3: return mbus.divider; case 5: return mbus.control & 0xFB; case 7: return mbus.status;
    case 9: mbus.status &= 0x7F; if (mbus.phase) mbus.wait = BUS_TIME; return mbus.in; }
    return 0;
}
void Machine68307::mbus_write(uint32_t o, uint8_t v) {
    enum { MASTER = 0x20, SEND = 0x10, AGAIN = 4 };
    switch (o) {
    case 1: mbus.address = v; return;
    case 3: mbus.divider = v; return;
    case 5: if ((mbus.control ^ v) & MASTER) { if (v & MASTER) mbus.phase = ADDRESS; else { mbus.phase = IDLE; mbus.status &= 0xDF; mbus.wait = 0; } } else if (v & AGAIN) mbus.phase = ADDRESS;
        mbus.control = v; return;
    case 7: if (!(v & 2)) mbus.status &= 0xFD; if (!(v & 0x10)) mbus.status &= 0xEF; return;
    case 9: if (!(mbus.control & (MASTER | SEND))) return;
        mbus.status = (uint8_t)((mbus.status & 0x7F) | 0x21); mbus.wait = BUS_TIME;
        if (mbus.phase == ADDRESS) { mbus.device = v & 0xFE; mbus.at = mbus.device; mbus.reading = v & 1; } else if (mbus.phase == SENDING) mbus.out = v;
        return;
    }
}
void Machine68307::mbus_run(int cycles) {
    if ((mbus.wait -= cycles) > 0) return;
    mbus.wait = 0; mbus.status = (uint8_t)((mbus.status | 0x82) & 0xFE);                // a byte has gone over the line, and the other end has seen it
    if (mbus.phase == ADDRESS) mbus.phase = mbus.reading ? RECEIVING : SENDING; else if (mbus.phase == SENDING) bus_write(mbus.device, mbus.at++, mbus.out); else if (mbus.phase == RECEIVING) mbus.in = bus_read(mbus.device, mbus.at++);
}
uint32_t Machine68307::read(uint32_t a, int size) {
    a &= 0xFFFFFF;
    if (module_on && (a & 0xFFFFF000) == module_base) {
        uint32_t o = a & 0xFFF, v = 0; if (o >= 0x120 && o < 0x140) { o = 0x13F - o; return size == 1 ? timer68307_read8(&timer, o) : size == 2 ? timer68307_read16(&timer, o) : timer68307_read32(&timer, o); }
        for (int i = 0; i < size; i++, o++) v = v << 8 | (o < 0x50 ? sim_read(o) : o >= 0x100 && o < 0x120 ? uart68307_read(&uart, o - 0x100) : o >= 0x140 && o < 0x14A ? mbus_read(o - 0x140) : 0);
        return v;
    }
    if (a >= 0xF0 && a < 0x100) return size != 2 ? 0 : a == 0xF2 ? module_register : a == 0xF4 ? second_register >> 16 : a == 0xF6 ? second_register & 0xFFFF : 0;
    int s = find(a); if (!s) { strange++; return 0; } return outside_read(s, a - base[(size_t)s - 1], size);
}
void Machine68307::write(uint32_t a, int size, uint32_t v) {
    a &= 0xFFFFFF;
    if (module_on && (a & 0xFFFFF000) == module_base) {
        uint32_t o = a & 0xFFF; if (o < 0x50) { sim_write(o, size, v); return; }
        if (o >= 0x120 && o < 0x140) { o = 0x13F - o; size == 1 ? timer68307_write8(&timer, o, (uint8_t)v) : size == 2 ? timer68307_write16(&timer, o, (uint16_t)v) : timer68307_write32(&timer, o, v); return; }
        for (int i = 0; i < size; i++, o++) { uint8_t b = (uint8_t)(v >> 8 * (size - 1 - i)); if (o >= 0x100 && o < 0x120) uart68307_write(&uart, o - 0x100, b); else if (o >= 0x140 && o < 0x14A) mbus_write(o - 0x140, b); }
        return;
    }
    if (a >= 0xF0 && a < 0x100) {                                                       // where the registers of the chip are
        if (size == 4 && a == 0xF2) { write(0xF2, 2, v >> 16); write(0xF4, 2, v & 0xFFFF); return; }
        if (size == 4 && a == 0xF4) { second_register = v; return; } if (size == 4 && a == 0xF0) { write(0xF2, 2, v & 0xFFFF); return; }
        if (size == 2) { if (a == 0xF2) { module_register = (uint16_t)v; module_base = (v & 0xFFF) << 12; module_on = true; } else if (a == 0xF4) second_register = (second_register & 0xFFFF) | v << 16; else if (a == 0xF6) second_register = (second_register & 0xFFFF0000) | (v & 0xFFFF); }
        return;
    }
    int s = find(a); if (!s) { strange++; return; } outside_write(s, a - base[(size_t)s - 1], size, v);
}
struct Machine68307::Bus {
    template <int size> static uint32_t in(void *m, uint32_t a) { return me(m)->read(a, size); }
    template <int size> static void out(void *m, uint32_t a, uint32_t v) { me(m)->write(a, size, v); }
    template <int size> static uint32_t in_space(void *m, uint32_t a, uint32_t) { return me(m)->read(a, size); }
    template <int size> static void out_space(void *m, uint32_t a, uint32_t, uint32_t v) { me(m)->write(a, size, v); }
};
const M68kHost Machine68307::cpu_host = { Bus::in<2>, Bus::in<2>, Bus::in<4>, Bus::in<1>, Bus::in<2>, Bus::in<4>, Bus::out<1>, Bus::out<2>, Bus::out<4>,
    Bus::in_space<1>, Bus::in_space<2>, Bus::in_space<4>, Bus::out_space<1>, Bus::out_space<2>, Bus::out_space<4>, [](void *, uint32_t, uint32_t) { return 1; }, [](void *) {} };
Machine68307::Machine68307(uint32_t c) : clock(c), cpu_memory((m68k_size + 7) / 8), cpu((M68k *)cpu_memory.data()) {}
void Machine68307::reset_chip() {
    regs = {}; strange = extra = 0; budget = 0; uart_wait = 0; sim = {}; vectors_set = false; module_on = false; module_register = 0xBFFF; second_register = 0x7F010; module_base = 0; mbus = {}; taken = {};
    for (size_t i = 0; i < 4; i++) { sim[SELECTS + i * 4] = 0xC0; sim[SELECTS + i * 4 + 1] = 1; sim[SELECTS + i * 4 + 2] = 0xDF; sim[SELECTS + i * 4 + 3] = 0xFD; base[i] = 0; mask[i] = 0xFFE000; on[i] = true; }
    // The character that was being sent, not the one a program may have written meanwhile.
    sim[PIVR + 1] = 0xF; uart = {}; uart68307_reset(&uart); uart.sent = { [](void *m, uint8_t) { const Uart68307 &u = me(m)->uart; me(m)->serial(u.history[(u.history_at + UART68307_HISTORY - 1) % UART68307_HISTORY]); }, this }; timer = {}; timer68307_reset(&timer);
    m68k_connect(cpu, M68K_68000, 0xFFFFFF, &regs, &cpu_host, this); m68k_set_status(cpu, 0x2700); regs.dar[15] = read(0, 4); regs.pc = read(4, 4);
}
bool Machine68307::raise(uint32_t level, uint32_t vector) {
    if (level <= (m68k_status(cpu) >> 8 & 7) && level != 7) return false;
    extra += m68k_exception(cpu, vector > 15 ? vector : (sim_word(PIVR) & 0xF0u) | vector, regs.pc); m68k_set_status(cpu, (m68k_status(cpu) & ~0x700u) | level << 8); return true;
}
int Machine68307::step() {
    before(); int cycles = m68k_stopped(cpu) ? CYCLES_STOPPED : m68k_step(cpu); cycles += extra; extra = 0; now += (uint64_t)cycles;
    timer68307_run(&timer, (uint32_t)cycles); const uint32_t levels = sim_word(PICR);
    if (uart.busy && (uart_wait -= cycles) <= 0) { uart68307_clock(&uart); uart_wait += 20 * std::max(1, uart.divider_high << 8 | uart.divider_low); if (uart_wait < 0) uart_wait = 0; }
    if (mbus.wait) mbus_run(cycles);
    if (vectors_set) {
        for (uint32_t i = 0; i < 2; i++) { const Timer68307Registers &t = timer.timer[1 - i]; signal(i ? TIMER_2 : TIMER_1, t.events & 2 && t.mode & 0x10, levels >> (i ? 8 : 12) & 7, 10 + i); }
        signal(UART, uart.interrupts & uart.interrupt_mask, levels >> 4 & 7, uart.vector); signal(BUS, mbus.control & 0x40 && mbus.status & 2, levels & 7, 13);
    }
    devices(cycles); return cycles;
}
void Machine68307::run(int microseconds) { for (budget += microseconds * (clock / 1e6); budget > 0;) budget -= step(); }
