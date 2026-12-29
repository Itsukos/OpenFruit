// The TMS9980. MAME's functions are members of this class, and work in small steps. This file stands in for MAME's own framework.
#include "tms_common.h"
namespace {
enum { LOAD_INT = -1, RESET_INT = -2 };
constexpr int NOPRG = -1;
struct Cpu {
	typedef void (Cpu::*ophandler)();
	static const ophandler s_microoperation[];

	u16 &WP, &PC, &ST, &IR;
	Tms9900 *m_chip; const Tms9900Host *m_host; void *m_to;
	static constexpr u16 m_prgaddr_mask = 0xFFFE, m_cruaddr_mask = 0xFFE;      // only 14 of the address bits have a pin
	int m_icount = 0, m_irq_level = 0, m_pass = 1, m_state = 0, m_regnumber = 0, m_count = 0, MPC = 0, m_program_index = NOPRG, m_caller_index = NOPRG, m_caller_MPC = 0;
	u16 m_address = 0, m_current_value = 0, m_command = 0, m_source_address = 0, m_source_value = 0, m_address_saved = 0, m_address_copy = 0, m_register_contents = 0, m_cru_address = 0, m_value_copy = 0;
	u32 m_value = 0;
	bool m_byteop = false, m_get_destination = false, m_source_even = false, m_destination_even = false, m_log_interrupt = false;
	static constexpr int m_mem_phase = 1;     // a memory access is never interrupted here
	struct Idle { Cpu *c; void operator=(bool v) { c->m_chip->idle = v; } } m_idle_state { this };
	struct Bits {
		Cpu *c; Bits *operator->() { return this; }
		u8 read_byte(u32 a) { return c->m_host->read_bit(c->m_to, a >> 1); }
		void write_byte(u32 a, u8 v) { c->m_host->write_bit(c->m_to, a >> 1, v); }
	} m_cru { this };
	struct External { Cpu *c; bool isunset() { return false; } void operator()(u32 code, int, int) { c->external(code); } } m_external_operation { this };

	Cpu(Tms9900 *chip, const Tms9900Host *host, void *to) : WP(chip->wp), PC(chip->pc), ST(chip->st), IR(chip->ir), m_chip(chip), m_host(host), m_to(to) { }
	void external(u32 code) { if (code == 3) ST &= 0xFFF0; m_host->write_bit(m_to, (code & 3) << 11, code >> 2 & 1); }     // these codes appear on address pins 0, 1 and 13. RSET also does not allow any more interrupts, which MAME leaves out here
	void pulse_clock(int count) { m_icount += count; }
	void mem_read() { m_current_value = m_host->read16(m_to, m_address & 0x3FFE); pulse_clock(4); }
	void mem_write() { m_host->write16(m_to, m_address & 0x3FFE, m_current_value); pulse_clock(4); }
	void acquire_instruction() { m_address = PC; mem_read(); decode(m_current_value); PC += 2; }
	void set_status_bit(int bit, bool state); void set_status_parity(uint8_t value); void compare_and_set_lae(uint16_t value1, uint16_t value2);
	bool byte_operation();
	void register_read(); void register_write(); void cru_input_operation(); void cru_output_operation(); void data_derivation_subprogram(); void return_from_subprogram(); void command_completed(); void abort_operation() { command_completed(); }
	void alu_nop(); void alu_clear(); void alu_source(); void alu_setaddr(); void alu_addone(); void alu_setaddr_addone(); void alu_pcaddr_advance(); void alu_add_register(); void alu_imm(); void alu_reg(); void alu_f1(); void alu_comp(); void alu_f3();
	void alu_multiply(); void alu_divide(); void alu_xop(); void alu_clr_swpb(); void alu_abs(); void alu_x(); void alu_b(); void alu_blwp(); void alu_ldcr(); void alu_stcr(); void alu_sbz_sbo(); void alu_tb(); void alu_jmp(); void alu_shift();
	void alu_ai_ori(); void alu_ci(); void alu_li(); void alu_lwpi(); void alu_limi(); void alu_stwp_stst(); void alu_external(); void alu_rtwp(); void alu_int();
	void decode(u16 inst);
	int execute();
	int correction();
	int interrupt(int level);
	void run();
};
#pragma clang diagnostic ignored "-Wunused-const-variable"
#include "tms9980_ops.h"

constexpr int COMMANDS = sizeof(s_command) / sizeof(s_command[0]) - 1;      // the last one is for interrupts
constexpr int lengths[] = { 0, 4, 8, 6, 6, 8, 10, 11, 11, 6 };     // MAME has 16 and 12 for formats 7 and 8, but TI's manual says that the other bits are not used
constexpr OpcodeTable table = make_table(s_command, lengths, COMMANDS);
void Cpu::decode(u16 inst) {
	u8 i = table.index[inst];
	if (m_command == X) m_icount -= 2;      // TI: X takes 4 more than the instruction it runs
	m_state = 0; m_get_destination = false; m_byteop = false; IR = inst; m_pass = 1; MPC = -1; m_program_index = NOPRG;
	if (i == 0xFF) { m_command = ILL; pulse_clock(4); return; }     // nothing happens
	const tms_instruction &d = s_command[i];
	m_program_index = i; m_command = static_cast<u16>(d.id);
	m_byteop = (d.format == 1 && inst & 0x1000) || (d.format == 4 && (inst >> 6 & 15) > 0 && (inst >> 6 & 15) < 9);
}
void Cpu::run() {
	while (m_program_index != NOPRG && m_icount < 10000) {     // an X instruction that executes itself never ends
		(this->*s_microoperation[(m_caller_index == NOPRG ? s_command[m_program_index].prog : data_derivation)[MPC]])();
		if (--m_pass <= 0) { m_pass = 1; MPC++; }
	}
}
// Where MAME's time differs from the table in TI's manual, which games ran with until now
int Cpu::correction() {
	switch (m_command) {
	case STCR: return m_count & 7 ? -8 : -6;     // 42 for up to 7 bits, 44 for 8, 58 for up to 15, 60 for 16
	case NEG: case LIMI: return 2;               // 12 and 16
	case ABS: return ST & ST_LH && ST & ST_AGT ? 2 : ST & ST_EQ ? 2 : 0;      // 12 for numbers that stay the same
	case DIV: return ST & ST_OV ? 4 : 0;         // 16 when the result does not fit
	default: return 0;
	}
}
int Cpu::execute() {
	u16 start = PC;
	acquire_instruction(); MPC = 0; run();
	if (m_program_index != NOPRG) PC = start;
	m_icount += correction();
	m_chip->no_interrupt = m_command == BLWP || m_command == XOP;
	return m_icount;
}
int Cpu::interrupt(int level) { m_irq_level = level; m_program_index = COMMANDS; m_command = INTR; MPC = level != RESET_INT; run();     // TI: 26 for a reset, 22 for the others
	 if (level < 0) ST &= 0xFFF0; return m_icount; }
}
extern "C" int32_t tms9980_execute(Tms9900 *chip, const Tms9900Host *host, void *to) { return Cpu(chip, host, to).execute(); }
extern "C" int32_t tms9980_interrupt(Tms9900 *chip, int32_t level, const Tms9900Host *host, void *to) { return Cpu(chip, host, to).interrupt(level); }
