#include "m68000.h"
#include <algorithm>
namespace { constexpr int CYCLES_STOPPED = 20; }
struct Machine68000::Bus {
    template <int size> static uint32_t in(void *m, uint32_t a) { return me(m)->read(a & 0xFFFFFF, size); }
    template <int size> static void out(void *m, uint32_t a, uint32_t v) { me(m)->write(a & 0xFFFFFF, size, v); }
    template <int size> static uint32_t in_space(void *m, uint32_t a, uint32_t) { return in<size>(m, a); }
    template <int size> static void out_space(void *m, uint32_t a, uint32_t, uint32_t v) { out<size>(m, a, v); }
};
const M68kHost Machine68000::cpu_host = { Bus::in<2>, Bus::in<2>, Bus::in<4>, Bus::in<1>, Bus::in<2>, Bus::in<4>, Bus::out<1>, Bus::out<2>, Bus::out<4>,
    Bus::in_space<1>, Bus::in_space<2>, Bus::in_space<4>, Bus::out_space<1>, Bus::out_space<2>, Bus::out_space<4>, [](void *, uint32_t, uint32_t) { return 1; }, [](void *m) { me(m)->outside_reset(); } };
Machine68000::Machine68000(uint32_t c) : clock(c), cpu_memory((m68k_size + 7) / 8), cpu((M68k *)cpu_memory.data()) {}
void Machine68000::reset_processor() {
    regs = {}; strange = extra = 0; budget = 0; m68k_connect(cpu, M68K_68000, 0xFFFFFF, &regs, &cpu_host, this); m68k_set_status(cpu, 0x2700); regs.dar[15] = read(0, 4); regs.pc = read(4, 4);
}
bool Machine68000::interrupt(uint32_t level, uint32_t vector) {
    if (level <= (m68k_status(cpu) >> 8 & 7) && level != 7) return false;
    extra += m68k_exception(cpu, vector, regs.pc); m68k_set_status(cpu, (m68k_status(cpu) & ~0x700u) | level << 8); return true;
}
int Machine68000::step() {
    before(); int cycles = m68k_stopped(cpu) ? CYCLES_STOPPED : m68k_step(cpu); cycles += extra; extra = 0; now += (uint64_t)cycles; devices(cycles); return cycles;
}
std::vector<uint8_t> Machine68000::pairs(const std::vector<std::vector<uint8_t>> &files, bool lower_first) {
    if (files.size() < 2) return files.empty() ? std::vector<uint8_t>{} : files[0];
    std::vector<uint8_t> r; size_t base = 0;
    for (size_t k = 0; k < files.size(); k += 2) {
        size_t half = files[k].size(); if (k + 1 < files.size()) half = std::max(half, files[k + 1].size());
        r.resize(base + 2 * half, 0xFF); for (size_t n = 0; n < 2 && k + n < files.size(); n++) for (size_t i = 0; i < files[k + n].size(); i++) r[base + 2 * i + (n ^ (size_t)lower_first)] = files[k + n][i];
        base = r.size();
    }
    return r;
}
