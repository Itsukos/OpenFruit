// The processor itself. MAME's functions are members of this class. This file stands in for MAME's own framework.
#include "../mame.h"
#include "ins8060.h"

class Ins8060 {
public:
	Ins8060(Ins8060Registers &r, const Ins8060Host *host, void *to) : m_PC(pair(r.pc)), m_P1(pair(r.p1)), m_P2(pair(r.p2)), m_P3(pair(r.p3)), m_AC(r.ac), m_ER(r.er), m_SR(r.sr), m_host(host), m_to(to) { }
	u32 step(u8 &wait) {
		m_PC.w = ADD12(m_PC.w, -1);
		if (wait) wait = 0;
		else if ((m_SR & 0x08) && m_sensea_func()) take_interrupt();
		bool before = m_SR & 0x08;
		execute_one(ROP());
		if (!before && (m_SR & 0x08)) wait = 1;
		m_PC.w = ADD12(m_PC.w, 1);
		return static_cast<u32>(-m_icount);
	}

private:
	static PAIR16 &pair(u32 &r) { return reinterpret_cast<PAIR16 &>(r); }
	PAIR16 &m_PC, &m_P1, &m_P2, &m_P3;
	u8 &m_AC, &m_ER, &m_SR;
	const Ins8060Host *m_host;
	void *m_to;
	int m_icount = 0;
	// In the places where MAME uses its memory system and pins
	struct Program { Ins8060 *c; u8 read_byte(u32 a) { return c->m_host->read(c->m_to, a & 0xFFFF); } void write_byte(u32 a, u8 v) { c->m_host->write(c->m_to, a & 0xFFFF, v); } } m_program { this }, m_cache { this };
	void m_sout_func(int bit) { m_host->serial_out(m_to, static_cast<u8>(bit)); }
	void m_halt_func(int on) { m_host->halt(m_to, static_cast<u8>(on)); }
	void m_flag_out_func(int value) { m_host->flags(m_to, static_cast<u8>(value)); }
	bool m_sin_func() { return m_host->serial_in(m_to); }
	bool m_sensea_func() { return m_host->sense_a(m_to); }
	bool m_senseb_func() { return m_host->sense_b(m_to); }

	u16 ADD12(u16 addr, s8 val);
	u8 ROP();
	u8 ARG();
	u8 RM(u32 a);
	void WM(u32 a, u8 v);
	void illegal(u8 opcode);
	PAIR16 *GET_PTR_REG(int num);
	void BIN_ADD(u8 val);
	void DEC_ADD(u8 val);
	u16 GET_ADDR(u8 code);
	void execute_one(int opcode);
	void take_interrupt();
};

#include "ins8060_ops.h"

// Adds two numbers of two decimal digits. MAME's version forgets the carry from the first digit when the sum of the digits is 16 or more, so 09 + 09 gives 12.
void Ins8060::DEC_ADD(u8 val) {
	int sum = (m_AC >> 4) * 10 + (m_AC & 15) + (val >> 4) * 10 + (val & 15) + (m_SR >> 7);
	m_AC = static_cast<u8>(sum / 10 % 10 << 4 | sum % 10);
	m_SR = static_cast<u8>((m_SR & 0x7F) | (sum > 99 ? 0x80 : 0));
}

extern "C" {
void ins8060_reset(Ins8060Registers *r, uint8_t *wait) { r->pc = 1; r->p1 = r->p2 = r->p3 = 0; r->ac = r->er = r->sr = 0; *wait = 0; }
uint32_t ins8060_step(Ins8060Registers *registers, uint8_t *wait, const Ins8060Host *host, void *to) { return Ins8060(*registers, host, to).step(*wait); }
}
