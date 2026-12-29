// The processor itself. MAME's functions are members of this class. This file stands in for MAME's own framework.
#pragma once
#include "../mame.h"
#include "m6809.h"

class M6809 {
public:
	M6809(M6809Registers &r, uint8_t &state, const M6809Host *host, void *to) :
		m_pc(reinterpret_cast<PAIR16 &>(r.pc)), m_x(reinterpret_cast<PAIR16 &>(r.x)), m_y(reinterpret_cast<PAIR16 &>(r.y)), m_u(reinterpret_cast<PAIR16 &>(r.u)), m_s(reinterpret_cast<PAIR16 &>(r.s)),
		m_q(reinterpret_cast<Q &>(r.d)), m_dp(r.dp), m_cc(r.cc), m_state(state), m_lds_encountered(state & M6809_NMI_ALLOWED), m_host(host), m_to(to) { }
	int step();
	int interrupt(int kind);

private:
	enum { WAITING = M6809_WAITING, SYNCING = M6809_SYNCING };
	union Q {
		union { struct { uint8_t b, a; }; uint16_t d; } r;
		struct { PAIR16 d; } p;
	};
	PAIR16 &m_pc, &m_x, &m_y, &m_u, &m_s;
	Q &m_q;
	uint8_t &m_dp, &m_cc, &m_state;
	PAIR16 m_ppc, m_temp = { }, m_ea = { };
	uint8_t m_opcode = 0;
	uint8_t *m_reg8 = nullptr;
	PAIR16 *m_reg16 = nullptr;
	bool m_nmi_asserted = false, m_firq_line = false, m_irq_line = false, m_lds_encountered, m_cond = false;
	int m_icount = 0, m_addressing_mode = 0;
	uint32_t m_calls = 0;               // where to go on after the current part of an instruction
	const M6809Host *m_host;
	void *m_to;

	void execute_one();
	int run(uint32_t start);
	uint16_t get_pending_interrupt();
	void log_illegal() { }

#include "m6809_class.h"
};
