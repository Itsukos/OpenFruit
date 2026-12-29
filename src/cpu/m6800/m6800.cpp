#include "m6800.hpp"

u32 M6800::step() {
	u8 op = read(m_pc.w.l++);
	(this->*(m_type == M6800_6303 ? hd63701_insn : m6800_insn)[op])();
	// SLP also ends when a masked interrupt comes. Its time here is that of the instruction alone, and the program goes on.
	if (m_wai_state & WAITING) m_host->wait(m_to);
	return m_extra + (m_type == M6800_6303 ? cycles_63701 : cycles_6800)[op];
}

// The 6303 goes to the address at FFEE when it meets an instruction that does not exist.
void M6800::take_trap() {
	const PAIR saved[] = { m_pc, m_x };
	for (const PAIR &p : saved) { write(m_s.w.l--, p.b.l); write(m_s.w.l--, p.b.h); }
	write(m_s.w.l--, m_d.b.h); write(m_s.w.l--, m_d.b.l); write(m_s.w.l--, m_cc);
	m_cc |= 0x10; m_pc.d = RM16(0xFFEE);
	m_extra += 12;
}

extern "C" uint32_t m6800_step(M6800Registers *registers, int type, const M6800Host *host, void *to) { return M6800(*registers, type, host, to).step(); }

static uint32_t with_low16(uint32_t old, uint32_t value) { return (old & 0xFFFF0000) | (value & 0xFFFF); }
extern "C" void m6800_reset(M6800Registers *r, const M6800Host *host, void *to) {
	r->cc |= 0x10;
	uint32_t high = host->read(to, 0xFFFE); r->pc = with_low16(r->pc, high << 8 | host->read(to, 0xFFFF));
}
extern "C" void m6800_interrupt(M6800Registers *r, uint32_t vector, int saved, const M6800Host *host, void *to) {
	if (!saved) {
		// from the top of the stack down: PC and X with the low byte first, then A, B and the flags
		const uint8_t bytes[] = { u8(r->pc), u8(r->pc >> 8), u8(r->x), u8(r->x >> 8), u8(r->d >> 8), u8(r->d), r->cc };
		for (uint8_t b : bytes) { host->write(to, r->s & 0xFFFF, b); r->s = with_low16(r->s, r->s - 1); }
	}
	r->cc |= 0x10;
	uint32_t high = host->read(to, vector & 0xFFFF); r->pc = with_low16(r->pc, high << 8 | host->read(to, (vector + 1) & 0xFFFF));
}
