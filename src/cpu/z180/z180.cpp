// The processor itself. MAME's functions are members of this class. This file stands in for MAME's own framework.
#include "../mame.h"
#include "z180.h"

class Z180 {
public:
	Z180(Z180Registers &r, const Z180Setup &setup, const Z180Host *host, void *to) :
		m_PC(pair(r.pc)), m_SP(pair(r.sp)), m_AF(pair(r.af)), m_BC(pair(r.bc)), m_DE(pair(r.de)), m_HL(pair(r.hl)), m_IX(pair(r.ix)), m_IY(pair(r.iy)),
		m_AF2(pair(r.af2)), m_BC2(pair(r.bc2)), m_DE2(pair(r.de2)), m_HL2(pair(r.hl2)),
		m_R(r.r), m_R2(r.r2), m_IFF1(r.iff1), m_IFF2(r.iff2), m_HALT(r.halt), m_IM(r.im), m_I(r.i), m_after_EI(*setup.after_ei),
		m_mmu(setup.map), m_setup(setup), m_host(host), m_to(to) { }
	u32 step(u8 first) { int cycles = exec_op(first); return static_cast<u32>(cycles + m_extra_cycles); }
	u32 interrupt(int source, u8 il, u32 vector) { m_il = il; m_vector = static_cast<int>(vector); int cycles = take_interrupt(source); return static_cast<u32>(cycles + m_extra_cycles); }

private:
	static PAIR &pair(u32 &r) { return reinterpret_cast<PAIR &>(r); }
	PAIR &m_PC, &m_SP, &m_AF, &m_BC, &m_DE, &m_HL, &m_IX, &m_IY, &m_AF2, &m_BC2, &m_DE2, &m_HL2;
	u8 &m_R, &m_R2, &m_IFF1, &m_IFF2, &m_HALT, &m_IM, &m_I, &m_after_EI;
	const u32 *m_mmu;
	const Z180Setup &m_setup;
	const Z180Host *m_host;
	void *m_to;
	u32 m_ea = 0;
	int m_extra_cycles = 0, m_vector = 0;
	u8 m_il = 0;
	static const u8 *const *const m_cc;
	// In the places where MAME uses its memory system
	struct Program { Z180 *z; u8 read_byte(u32 address) { return z->z180_read_memory(address); } } m_cprogram { this }, m_copcodes { this };
	u8 z180_read_memory(u32 address) { return m_host->read(m_to, address); }
	void z180_write_memory(u32 address, u8 value) { m_host->write(m_to, address, value); }
	int memory_wait_states() const { return m_setup.memory_wait; }
	void daisy_call_reti_device() { }

	int take_interrupt(int irq);
#include "z180_class.h"
};

// MAME makes tables of the flags when it starts. These work them out in the same way.
namespace {
constexpr u8 sign_zero(unsigned v) { return static_cast<u8>((v & 0xA8) | (v ? 0 : 0x40)); }
constexpr u8 even(unsigned v) { return __builtin_parity(v) ? 0 : 4; }
constexpr struct { u8 operator[](unsigned v) const { return sign_zero(v); } } SZ;
constexpr struct { u8 operator[](unsigned v) const { return static_cast<u8>(sign_zero(v) | (v ? 0 : 4)); } } SZ_BIT;
constexpr struct { u8 operator[](unsigned v) const { return static_cast<u8>(sign_zero(v) | even(v)); } } SZP;
constexpr struct { u8 operator[](unsigned v) const { return static_cast<u8>(sign_zero(v) | (v == 0x80 ? 4 : 0) | ((v & 15) == 0 ? 0x10 : 0)); } } SZHV_inc;
constexpr struct { u8 operator[](unsigned v) const { return static_cast<u8>(sign_zero(v) | 2 | (v == 0x7F ? 4 : 0) | ((v & 15) == 15 ? 0x10 : 0)); } } SZHV_dec;
// The index is the carry, the old value and the new value
constexpr struct { u8 operator[](unsigned i) const {
	int c = i >> 16 & 1, before = i >> 8 & 0xFF, after = i & 0xFF, v = after - before - c;
	return static_cast<u8>(sign_zero(i & 0xFF) | ((after & 15) < (before & 15) + c ? 0x10 : 0) | (after < before + c ? 1 : 0) | (((v ^ before ^ 0x80) & (v ^ after) & 0x80) ? 4 : 0));
} } SZHVC_add;
constexpr struct { u8 operator[](unsigned i) const {
	int c = i >> 16 & 1, before = i >> 8 & 0xFF, after = i & 0xFF, v = before - after - c;
	return static_cast<u8>(sign_zero(i & 0xFF) | 2 | ((after & 15) + c > (before & 15) ? 0x10 : 0) | (after + c > before ? 1 : 0) | (((v ^ before) & (before ^ after) & 0x80) ? 4 : 0));
} } SZHVC_sub;
}

#undef BIT
#include "z180_ops.h"
const u8 *const *const Z180::m_cc = cc_default;

u8 Z180::IN(u16 port) { m_extra_cycles += m_setup.port_wait; return m_host->in(m_to, port); }
void Z180::OUT(u16 port, u8 value) { m_extra_cycles += m_setup.port_wait; m_host->out(m_to, port, value); }

extern "C" {
uint32_t z180_step(Z180Registers *registers, const Z180Setup *setup, uint8_t first, const Z180Host *host, void *to) { return Z180(*registers, *setup, host, to).step(first); }
uint32_t z180_interrupt(Z180Registers *registers, const Z180Setup *setup, int source, uint8_t il, uint32_t vector, const Z180Host *host, void *to) { return Z180(*registers, *setup, host, to).interrupt(source, il, vector); }
}
