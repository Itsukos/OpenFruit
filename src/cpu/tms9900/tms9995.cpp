// The TMS9995. MAME's functions are members of this class, and work in small steps. This file stands in for MAME's own framework.
// The real chip reads each instruction during the last step of the one before. Here it is read first, which takes the same time.
#include "tms_common.h"
namespace {
struct Cpu {
	typedef void (Cpu::*ophandler)();
	static const ophandler s_microoperation[];

	u16 &WP, &PC, &ST, &IR;
	Tms9900 *m_chip; const Tms9900Host *m_host; void *m_to;
	int m_icount = 0, m_pass = 1, m_mem_phase = 1, m_regnumber = 0, m_count = 0, m_index = 0, m_inst_state = 0, MPC = 0, m_caller_index = 0, m_caller_MPC = 0, m_intmask = 0;
	u16 m_command = 0, m_address = 0, m_current_value = 0, m_source_value = 0, m_address_add = 0, m_address_saved = 0, m_address_copy = 0, m_value_copy = 0, m_cru_address = 0, m_cru_value = 0;
	bool m_get_destination = false, m_word_access = false, m_byteop = false, m_cru_first_read = false, m_log_interrupt = false, m_done = false, m_int_overflow = false;
	static constexpr bool m_check_overflow = false;     // TI: the interrupt for overflows does not work
	struct Idle { Cpu *c; void operator=(bool v) { c->m_chip->idle = v; } } m_idle_state { this };
	struct External { bool isunset() { return true; } void operator()(u32, int, int) { } } m_external_operation;

	Cpu(Tms9900 *chip, const Tms9900Host *host, void *to) : WP(chip->wp), PC(chip->pc), ST(chip->st), IR(chip->ir), m_chip(chip), m_host(host), m_to(to) { }
	void pulse_clock(int count) { m_icount += count; }
	static bool is_onchip(u16 a) { return (a >= 0xF000 && a < 0xF0FC) || a >= 0xFFFC; }
	u8 read_outside(int a) { return m_host->read8(m_to, a & 0xFFFF); }
	void write_outside(int a, int v) { m_host->write8(m_to, a & 0xFFFF, static_cast<u8>(v)); }
	u16 timer() const { return static_cast<u16>(m_chip->flags & 1 ? m_chip->events : m_chip->timer_on ? m_chip->timer / 4 : 0); }
	void mem_read(); void mem_write();
	void word_read() { m_word_access = true; mem_read(); m_word_access = false; }
	void word_write() { m_word_access = true; mem_write(); m_word_access = false; }
	void int_prefetch_and_decode() { } void prefetch_and_decode() { }
	void abort_operation() { command_completed(); }
	void command_completed() { m_done = true; }
	void next_command() { m_inst_state = 0; m_get_destination = false; m_address = static_cast<u16>(WP + ((IR & 15) << 1)); MPC = -1; }
	void decode(u16 inst);
	bool bit_inside(u16 bit) { return (bit >= 0xF70 && bit < 0xF80) || bit == 0xFED; }
	void cru_input_operation(); void cru_output_operation();
	void set_status_bit(int bit, bool state); void set_status_parity(uint8_t value); void compare_and_set_lae(uint16_t value1, uint16_t value2);
	void operand_address_subprogram(); void increment_register(); void indexed_addressing(); void set_immediate(); void return_with_address(); void return_with_address_copy();
	void alu_nop(); void alu_add_s_sxc(); void alu_b(); void alu_blwp(); void alu_c(); void alu_ci(); void alu_clr_seto(); void alu_divide(); void alu_divide_signed(); void alu_external(); void alu_f3(); void alu_imm_arithm(); void alu_jump(); void alu_ldcr();
	void alu_li(); void alu_limi_lwpi(); void alu_lst_lwp(); void alu_mov(); void alu_multiply(); void alu_rtwp(); void alu_sbo_sbz(); void alu_shift(); void alu_single_arithm(); void alu_stcr(); void alu_stst_stwp(); void alu_tb(); void alu_x(); void alu_xop(); void alu_int();
	void run();
	int execute();
	int correction();
	int interrupt(u16 vector, u16 mask);
	static const int m_operand_address_derivation_index;
};
#include "tms9995_ops.h"

constexpr int COMMANDS = sizeof(s_command) / sizeof(s_command[0]) - 2;      // the last two are for interrupts and addresses
const int Cpu::m_operand_address_derivation_index = COMMANDS + 1;
constexpr OpcodeTable table = make_table(s_command, format_mask_len, COMMANDS);

// Accesses inside the chip also appear on its pins, except at FFFA-FFFF.
void Cpu::mem_read() {
	bool word = m_word_access || !m_byteop; u16 a = word ? m_address & 0xFFFE : m_address;
	if ((a & 0xFFFE) == 0xFFFA) {
		m_current_value = timer(); pulse_clock(1);
		if (!word) m_current_value = static_cast<u16>(a & 1 ? m_current_value << 8 : m_current_value & 0xFF00);
	} else if (is_onchip(a)) {
		if (a < 0xF100) { read_outside(a); if (word) read_outside(a + 1); }
		m_address = a; pulse_clock(1);
		m_current_value = static_cast<u16>(m_chip->ram[a & 0xFF] << 8 | (word ? m_chip->ram[(a & 0xFF) + 1] : 0));
	} else {
		m_current_value = static_cast<u16>(read_outside(a) << 8); pulse_clock(1);
		if (word) { m_current_value |= read_outside(a + 1); pulse_clock(1); }
	}
}
void Cpu::mem_write() {
	bool word = m_word_access || !m_byteop; u16 a = word ? m_address & 0xFFFE : m_address; int high = m_current_value >> 8, low = m_current_value & 0xFF;
	if ((a & 0xFFFE) == 0xFFFA) { m_chip->timer_start = static_cast<u16>(word ? m_current_value : high << 8 | high); tms9995_timer_setup(m_chip); pulse_clock(1); return; }      // MAME: tests with a real chip show that a byte goes to both halves
	pulse_clock(1);
	if (is_onchip(a)) {
		m_address = a; m_chip->ram[a & 0xFF] = static_cast<u8>(high); if (word) m_chip->ram[(a & 0xFF) + 1] = static_cast<u8>(low);
		if (a >= 0xF100) return;
	} else if (word) pulse_clock(1);
	write_outside(a, high); if (word) write_outside(a + 1, low);
}
void Cpu::cru_output_operation() {
	for (int i = 0; i < m_count; i++, m_cru_address += 2, m_cru_value >>= 1) {
		u16 bit = m_cru_address >> 1, v = m_cru_value & 1, n = bit & 15;
		if (!bit_inside(bit)) m_host->write_bit(m_to, bit, static_cast<u8>(v));
		else if (bit == 0xFED) m_chip->illegal = v;
		else if (n < 2 || n > 4) { m_chip->flags = static_cast<u16>((m_chip->flags & ~(1 << n)) | v << n); if (n < 2) tms9995_timer_setup(m_chip); }     // 2 to 4 are the interrupt latches, which can only be read
		pulse_clock(2);
	}
}
void Cpu::cru_input_operation() {
	m_cru_value = 0;
	for (int i = 0; i < m_count; i++, m_cru_address += 2) {
		u16 bit = m_cru_address >> 1;
		m_cru_value = static_cast<u16>(m_cru_value | ((bit == 0xFED ? m_chip->illegal : bit_inside(bit) ? m_chip->flags >> (bit & 15) : m_host->read_bit(m_to, bit)) & 1) << i); pulse_clock(2);
	}
}
void Cpu::decode(u16 inst) {
	u8 i = table.index[inst]; IR = inst;
	if (i == 0xFF) { m_command = MID; return; }
	m_index = i; m_command = static_cast<u16>(s_command[i].id); m_byteop = s_command[i].format == 1 && inst & 0x1000;
}
void Cpu::run() {
	while (!m_done && m_icount < 5000) {     // an X instruction that executes itself never ends
		(this->*s_microoperation[s_command[m_index].prog[MPC]])();
		if (m_command == MID) { m_chip->illegal = 1; interrupt(8, 1); m_command = MID; return; }
		if (--m_pass <= 0) { m_pass = 1; MPC++; }
	}
}
// Where MAME's time differs from the table in TI's manual. MAME's authors marked most of these as not checked.
int Cpu::correction() {
	switch (m_command) {
	case LDCR: return 1;                 // 9 + 2 for each bit
	case STCR: return -m_count;          // 19 + 1 for each bit, 27 above 8 bits
	case SRA: case SRL: case SLA: case SRC: return !(IR & 0xF0);      // 5 + the count, 7 + the count when that is in R0
	case DIV: return ST & ST_OV ? 1 : 0; // 6 when the result does not fit
	case DIVS: return ST & ST_OV ? 3 : 0;      // 10
	default: return 0;
	}
}
int Cpu::execute() {
	u16 start = PC; bool ended = true;
	m_address = PC; word_read(); decode(m_current_value); PC = static_cast<u16>((PC + 2) & 0xFFFE); m_chip->no_interrupt = 0;
	if (m_command == MID) { m_chip->illegal = 1; interrupt(8, 1); m_command = MID; }
	else { next_command(); MPC = 0; run(); ended = m_done; }
	if (!ended) PC = start;
	m_icount += correction();
	m_chip->no_interrupt = m_command == BLWP || m_command == XOP || m_command == MID;
	return m_icount;
}
int Cpu::interrupt(u16 vector, u16 mask) {
	m_address = vector; m_intmask = mask; m_index = COMMANDS; m_command = INTR; m_byteop = false; m_inst_state = 0; m_pass = 1; MPC = 0; m_done = false;
	PC += 2; run(); return m_icount;      // the function for interrupts expects that the next instruction was already read
}
}
extern "C" int32_t tms9995_execute(Tms9900 *chip, const Tms9900Host *host, void *to) { return Cpu(chip, host, to).execute(); }
extern "C" int32_t tms9995_interrupt(Tms9900 *chip, uint16_t vector, uint16_t mask, const Tms9900Host *host, void *to) { return Cpu(chip, host, to).interrupt(vector, mask); }
extern "C" void tms9995_timer_setup(Tms9900 *chip) {
	chip->timer = 0; chip->timer_on = chip->flags & 2 && chip->timer_start;
	if (chip->timer_on && chip->flags & 1) chip->events = chip->timer_start;
	else if (chip->timer_on) chip->timer = chip->timer_start * 4;
}
