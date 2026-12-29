// Runs MAME's H8/300H instructions one at a time. h8_ops.h and h8_class.h come from MAME.
#include "h8.h"
#include "../mame.h"

namespace {
class H8 {
public:
	H8(H8State *s, const H8Host *h, void *t) : state(*s), host(*h), to(t), m_NPC(s->pc & 0xffffff), m_PC(m_NPC), m_CCR(s->flags) {}
	int32_t step() {
		m_inst_state = m_IR[0] = host.fetch(to, m_PC);
		m_PC += 2;
		return run();
	}
	int32_t interrupt(int vector) {
		m_taken_irq_vector = vector;
		m_inst_state = 0x10001;
		return run();
	}
private:
#include "h8_class.h"
	H8State &state;
	const H8Host &host;
	void *to;
	u32 m_NPC, m_PC, m_TMP1 = 0, m_TMP2 = 0;
	u16 m_IR[5] = {};
	u8 m_CCR;
	int m_inst_state = 0, m_taken_irq_vector = 0, m_time = 0;
	bool m_done = false, m_no_interrupt = false, m_asleep = false, m_unknown = false;
	static constexpr bool m_mode_advanced = true, m_has_hc = true, m_has_mac = false;
	static constexpr u8 EXR_NC = 0;
	u8 m_EXR = 0;                       // only the H8S has it

	int32_t run() {
		while (!m_done) do_exec();
		state.pc = m_NPC; state.flags = m_CCR; state.no_interrupt = m_no_interrupt; state.asleep = m_asleep; state.unknown = m_unknown;
		return m_time;
	}
	// The memory outside the chip takes 3 states, and the registers inside 2. MFME also counts 3 for the memory inside.
	static int access_time(u32 a) { return (a & 0xffffff) >= 0xffff10 ? 2 : 3; }
	void fetch_time() { m_time += 3; }
	void internal(int cycles) { m_time += cycles + 1; }     // always an even number
	u16 read16i(u32 a) { fetch_time(); return host.read16(to, a & 0xfffffe); }
	u8 read8(u32 a) { m_time += access_time(a); return host.read8(to, a & 0xffffff); }
	u16 read16(u32 a) { m_time += access_time(a); return host.read16(to, a & 0xfffffe); }
	void write8(u32 a, u8 v) { m_time += access_time(a); host.write8(to, a & 0xffffff, v); }
	void write16(u32 a, u16 v) { m_time += access_time(a); host.write16(to, a & 0xfffffe, v); }

	void prefetch_done() { m_done = true; }
	void prefetch_done_notrace() { m_done = true; }
	void prefetch_done_noirq() { m_done = m_no_interrupt = true; }
	void illegal() { m_done = m_unknown = true; m_NPC = m_PC & 0xffffff; fetch_time(); }
	void irq_setup() { m_CCR |= state.one_mask ? F_I : F_I | F_UI; }
	int trapa_setup() { irq_setup(); return 8; }
	void interrupt_taken() { m_no_interrupt = false; }
	void update_irq_filter() {}
	static bool exr_in_stack() { return false; }

	u32 r32_r(int r) const { return state.registers[r & 7]; }
	void r32_w(int r, u32 v) { state.registers[r & 7] = v; }
	u16 r16_r(int r) const { return r & 8 ? state.registers[r & 7] >> 16 : state.registers[r & 7]; }
	void r16_w(int r, u16 v) { u32 &e = state.registers[r & 7]; e = r & 8 ? (e & 0xffff) | u32(v) << 16 : (e & 0xffff0000) | v; }
	u8 r8_r(int r) const { return r & 8 ? state.registers[r & 7] : state.registers[r & 7] >> 8; }
	void r8_w(int r, u8 v) { u32 &e = state.registers[r & 7]; e = r & 8 ? (e & 0xffffff00) | v : (e & 0xffff00ff) | u32(v) << 8; }
};
#include "h8_ops.h"
}

extern "C" {
int32_t h8_step(H8State *state, const H8Host *host, void *to) { return H8(state, host, to).step(); }
int32_t h8_interrupt(H8State *state, uint32_t vector, const H8Host *host, void *to) { return H8(state, host, to).interrupt(static_cast<int>(vector)); }
}
