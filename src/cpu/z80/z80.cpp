// The processor itself. MAME's functions are members of this class. This file stands in for MAME's own framework.
#include "../mame.h"
#include "z80.h"

class Z80 {
public:
	Z80(Z80Registers &r, Z80Hidden &h, const Z80Host *host, void *to) :
		m_af(pair(r.af)), m_bc(pair(r.bc)), m_de(pair(r.de)), m_hl(pair(r.hl)), m_ix(pair(r.ix)), m_iy(pair(r.iy)), m_pc(pair(r.pc)), m_sp(pair(r.sp)),
		m_af2(pair(r.af2)), m_bc2(pair(r.bc2)), m_de2(pair(r.de2)), m_hl2(pair(r.hl2)),
		m_iff1(r.iff1), m_iff2(r.iff2), m_halt(r.halt), m_im(r.im), m_i(r.i), m_r(r.r), m_r2(r.r2), m_hidden(h), m_host(host), m_to(to)
	{
		m_wz.w = h.wz; m_f.q = 0; m_f.qtemp = h.q; set_f(m_af.b.l);
	}
	u32 step();
	u32 interrupt(u32 vector);

private:
	static PAIR16 &pair(u32 &r) { return reinterpret_cast<PAIR16 &>(r); }
	PAIR16 &m_af, &m_bc, &m_de, &m_hl, &m_ix, &m_iy, &m_pc, &m_sp, &m_af2, &m_bc2, &m_de2, &m_hl2;
	u32 &m_iff1, &m_iff2, &m_halt, &m_im, &m_i, &m_r, &m_r2;
	Z80Hidden &m_hidden;
	const Z80Host *m_host;
	void *m_to;
	PAIR16 m_wz, m_shared_data = { }, m_shared_data2 = { };
	u16 m_ea = 0;
	u8 m_service_attention = 0;
	int m_icount = 0, m_tmp_irq_vector = 0;
	static constexpr int m_m1_cycles = 4, m_mreq_cycles = 3, m_iorq_cycles = 4;
	// In the places where MAME uses its memory system
	struct Ports { Z80 *z; u8 read_interruptible(u16 port) { return z->m_host->in(z->m_to, port); } void write_interruptible(u16 port, u8 value) { z->m_host->out(z->m_to, port, value); } } m_io { this };
	u8 data_read(u16 address) { return m_host->read(m_to, address); }
	void data_write(u16 address, u8 value) { m_host->write(m_to, address, value); }
	u8 stack_read(u16 address) { return data_read(address); }
	void stack_write(u16 address, u8 value) { data_write(address, value); }
	u8 opcode_read() { return data_read(m_pc.w); }
	u8 arg_read() { return data_read(m_pc.w); }
	void daisy_call_reti_device() { m_host->reti(m_to); }

	void execute(u32 m_ref);
	void take_nmi();
	void take_interrupt();
	u32 finish();

#include "z80_class.h"
};

#include "z80_ops.h"
#include "z80_functions.h"

inline void Z80::illegal_1() { }
inline void Z80::illegal_2() { }

u32 Z80::finish() {
	F = get_f();
	m_hidden.wz = WZ; m_hidden.q = QT; m_hidden.after_ei = get_service_attention<SA_AFTER_EI>();
	return static_cast<u32>(-m_icount);
}

u32 Z80::step() {
	TDAT8 = opcode_read(); m_icount -= m_m1_cycles;
	R++;
	if (m_halt) return finish();
	PC++;
	Q = QT;
	QT = YXF;
	execute(TDAT8 << 8);
	return finish();
}

u32 Z80::interrupt(u32 vector) {
	if (vector == Z80_NMI) take_nmi();
	else { m_tmp_irq_vector = static_cast<int>(vector); take_interrupt(); }
	return finish();
}

extern "C" {
uint32_t z80_step(Z80Registers *registers, Z80Hidden *hidden, const Z80Host *host, void *to) { return Z80(*registers, *hidden, host, to).step(); }
uint32_t z80_interrupt(Z80Registers *registers, Z80Hidden *hidden, uint32_t vector, const Z80Host *host, void *to) { return Z80(*registers, *hidden, host, to).interrupt(vector); }
}
