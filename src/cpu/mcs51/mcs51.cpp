// The processor itself. MAME's functions are members of this class. This file stands in for MAME's own framework.
#include "../mame.h"
#include "mcs51.h"

class Mcs51 {
public:
	Mcs51(const Mcs51State &s, const Mcs51Host *host, void *to) :
		m_pc(*s.pc), m_dptr { s.special + s.data_pointer }, m_acc(s.special[0xE0]), m_psw(s.special[0xD0]), m_b(s.special[0xF0]), m_sp(s.special[0x81]), m_rwm(*s.changes), m_internal_ram(s.ram), m_host(host), m_to(to) { }
	void execute(u8 first) { execute_op(first); }

private:
	struct DataPointer { u8 *at; operator u16() const { return static_cast<u16>(at[0] | at[1] << 8); } void operator=(int v) { at[0] = static_cast<u8>(v); at[1] = static_cast<u8>(v >> 8); } void operator++(int) { *this = *this + 1; } };
	u16 &m_pc;
	DataPointer m_dptr;
	u8 &m_acc, &m_psw, &m_b, &m_sp, &m_rwm;
	u8 *m_internal_ram;
	const Mcs51Host *m_host;
	void *m_to;
	u8 m_last_op = 0, m_last_bit = 0;
	u16 m_irq_delayed = 0;
	static const u8 parity_value[256];
	// In the places where MAME uses its memory system
	struct Program { Mcs51 *c; u8 read_byte(int a) { return c->m_host->program(c->m_to, a & 0xFFFF); } } m_program { this };
	struct Ram { Mcs51 *c; u8 read_byte(int a) { return c->m_host->read_ram(c->m_to, static_cast<u8>(a)); } void write_byte(int a, int v) { c->m_host->write_ram(c->m_to, static_cast<u8>(a), static_cast<u8>(v)); } } m_idata { this };
	struct Special { Mcs51 *c; u8 read_byte(int a) { return c->m_host->read_special(c->m_to, static_cast<u8>(a)); } void write_byte(int a, int v) { c->m_host->write_special(c->m_to, static_cast<u8>(a), static_cast<u8>(v)); } } m_sfr { this };
	struct External { Mcs51 *c; u8 read_byte(u32 a) { return c->m_host->read_external(c->m_to, a); } void write_byte(u32 a, u8 v) { c->m_host->write_external(c->m_to, a, v); } } m_xdata { this };
	u32 external_ram_iaddr(u32 offset, u32 mask) { return m_host->external_address(m_to, offset, mask); }
	void clear_current_irq() { m_host->interrupt_done(m_to); }
	u8 read_direct(u8 r) { return r < 0x80 ? m_idata.read_byte(r) : m_sfr.read_byte(r); }
	void write_direct(u8 r, int data) { if (r < 0x80) m_idata.write_byte(r, data); else m_sfr.write_byte(r, data); }
	void acc_w(u8 data);
#include "mcs51_class.h"
};

#pragma clang diagnostic ignored "-Wunused-parameter"
#include "mcs51_ops.h"

extern "C" void mcs51_execute(const Mcs51State *state, uint8_t first, const Mcs51Host *host, void *to) { Mcs51(*state, host, to).execute(first); }
