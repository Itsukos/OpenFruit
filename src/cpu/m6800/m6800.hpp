// The processor itself. MAME's instructions are members of this class. This file stands in for MAME's own framework.
#pragma once
#include "../mame.h"
#include "m6800.h"

class M6800 {
public:
	M6800(M6800Registers &r, int type, const M6800Host *host, void *to) :
		m_pc(reinterpret_cast<PAIR &>(r.pc)), m_s(reinterpret_cast<PAIR &>(r.s)), m_x(reinterpret_cast<PAIR &>(r.x)), m_d(reinterpret_cast<PAIR &>(r.d)), m_ea(reinterpret_cast<PAIR &>(r.ea)), m_cc(r.cc), m_type(type), m_host(host), m_to(to) { }
	u32 step();

private:
	enum { WAITING = 1, SLEEPING = 2 };
	typedef void (M6800::*op_func)();
	static const u8 flags8i[256], flags8d[256], cycles_6800[256], cycles_63701[256];
	static const op_func m6800_insn[256], hd63701_insn[256];

	PAIR &m_pc, &m_s, &m_x, &m_d, &m_ea;
	u8 &m_cc;
	int m_type, m_wai_state = 0;
	u32 m_extra = 0;
	const M6800Host *m_host;
	void *m_to;

	u8 read(u32 address) { return m_host->read(m_to, address & 0xFFFF); }
	void write(u32 address, u8 value) { m_host->write(m_to, address & 0xFFFF, value); }
	u32 RM16(u32 address) { u32 high = read(address); return high << 8 | read(address + 1); }
	void WM16(u32 address, PAIR *p) { write(address, p->b.h); write(address + 1, p->b.l); }
	void take_trap();
	// The owner looks for interrupts between instructions, so there is nothing to do inside one.
	void execute_one() { }
	void check_irq_lines() { }
	void eat_cycles() { }

#include "m6800_ops.h"
};
