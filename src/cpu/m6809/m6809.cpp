#include "m6809_functions.h"
#pragma clang diagnostic ignored "-Wunused-label"     // the 16-bit instructions of the Hitachi 6309

inline uint16_t M6809::get_pending_interrupt() {
	return m_nmi_asserted ? VECTOR_NMI : m_firq_line ? VECTOR_FIRQ : m_irq_line ? VECTOR_IRQ : 0;
}

void M6809::execute_one() {
	switch (pop_state()) {
#include "m6809_ops.h"
	}
}

int M6809::run(uint32_t start) {
	m_calls = start;
	do execute_one(); while (m_calls);
	if (m_lds_encountered) m_state |= M6809_NMI_ALLOWED;
	return -m_icount;
}

int M6809::step() {
	if (m_state & (WAITING | SYNCING)) return 2;
	return run(0);
}

int M6809::interrupt(int kind) {
	m_state &= ~SYNCING;                // even an interrupt that is not allowed ends SYNC
	if (kind == M6809_NMI ? !m_lds_encountered : (m_cc & (kind == M6809_FIRQ ? CC_F : CC_I)) != 0) return 0;
	if (m_state & WAITING) {            // CWAI has saved the registers already
		m_state &= ~WAITING;
		m_cc |= kind == M6809_IRQ ? CC_I : CC_I | CC_F;
		set_ea(kind == M6809_NMI ? VECTOR_NMI : kind == M6809_FIRQ ? VECTOR_FIRQ : VECTOR_IRQ);
		return run(1);
	}
	(kind == M6809_NMI ? m_nmi_asserted : kind == M6809_FIRQ ? m_firq_line : m_irq_line) = true;
	return run(0);
}

extern "C" {
uint32_t m6809_step(M6809Registers *registers, uint8_t *state, const M6809Host *host, void *to) { return static_cast<uint32_t>(M6809(*registers, *state, host, to).step()); }
uint32_t m6809_interrupt(M6809Registers *registers, uint8_t *state, int kind, const M6809Host *host, void *to) { return static_cast<uint32_t>(M6809(*registers, *state, host, to).interrupt(kind)); }
}
