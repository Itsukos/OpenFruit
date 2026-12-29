// The processor itself. Musashi's instructions and helpers are members of this class, as they are in MAME, so that MAME's code
// can be used as it is. This file stands in for MAME's own framework and holds what the import leaves out.
#pragma once
#include "m68000.h"
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;

class m68000_musashi_device
{
public:
	M68kRegisters *m_registers;
	const M68kHost *m_host;
	void *m_to;
	u32 m_jump_mask;
	int m_type;

	void connect(int type, u32 jump_mask, M68kRegisters *registers, const M68kHost *host, void *to);
	int step();
	int exception(u32 vector, u32 pc);
	void load_status(u32 value);
	int step_with(M68kFlags &f);
	void set_status(u32 value) { m68ki_set_sr(value); }
	u32 status() const { return m68ki_get_sr(); }
	bool stopped() const { return m_stopped != 0; }
	void wake() { m_stopped = 0; }

private:
	static constexpr int NUM_CPU_TYPES = 3;     // in the order of the M68K_ numbers
	typedef void (m68000_musashi_device::*opcode_handler_ptr)();
	struct opcode_handler_struct { u16 match, mask; u8 cycles[NUM_CPU_TYPES]; };
	static const opcode_handler_ptr m68k_handler_table[];
	static const opcode_handler_struct m68k_opcode_table[];
	static const u16 m68k_state_illegal;
	static u16 m68ki_instruction_state_table[NUM_CPU_TYPES][0x10000];
	static u8 m68ki_cycles[NUM_CPU_TYPES][0x10000];
	static void build_opcode_table();

	const u16 *m_state_table;
	const u8 *m_cyc_instruction, *m_cyc_exception;
	u32 m_cpu_type, m_sr_mask;
	u32 m_t1_flag, m_t0_flag, m_s_flag, m_m_flag, m_x_flag, m_n_flag, m_not_z_flag, m_v_flag, m_c_flag, m_int_mask, m_stopped;
	u32 m_cyc_bcc_notake_b, m_cyc_bcc_notake_w, m_cyc_dbcc_f_noexp, m_cyc_dbcc_f_exp, m_cyc_scc_r_true, m_cyc_movem_w, m_cyc_movem_l, m_cyc_movem_store_w, m_cyc_movem_store_l, m_cyc_shift, m_cyc_reset;
	int m_icount;
	// Musashi keeps these up to date but nothing here uses them
	u32 m_run_mode, m_instr_mode, m_tracing, m_pref_addr;

	// Registers kept by the owner
	#define m_ppc m_registers->ppc
	#define m_pc m_registers->pc
	#define m_vbr m_registers->vbr
	#define m_sfc m_registers->sfc
	#define m_dfc m_registers->dfc
	#define m_cacr m_registers->cacr
	#define m_caar m_registers->caar
	#define m_ir m_registers->ir
	u32 (&REG_DA())[16] { return m_registers->dar; }
	u32 (&REG_D())[16] { return m_registers->dar; }
	u32 *REG_A() { return m_registers->dar + 8; }
	u32 &REG_SP() { return m_registers->dar[15]; }
	struct saved_stack_pointers { u32 *sp; u32 &operator[](u32 mode) { return sp[mode >> 2 | (mode & 2)]; } };     // Musashi numbers them 0, 4 and 6
	saved_stack_pointers REG_SP_BASE() { return { m_registers->sp }; }
	u32 &REG_USP() { return m_registers->sp[0]; }
	u32 &REG_ISP() { return m_registers->sp[1]; }
	u32 &REG_MSP() { return m_registers->sp[3]; }

	// Memory
	u32 m68ki_read_8(u32 a) { return m_host->read8(m_to, a); }
	u32 m68ki_read_16(u32 a) { return m_host->read16(m_to, a); }
	u32 m68ki_read_32(u32 a) { return m_host->read32(m_to, a); }
	void m68ki_write_8(u32 a, u32 v) { m_host->write8(m_to, a, v & 0xff); }
	void m68ki_write_16(u32 a, u32 v) { m_host->write16(m_to, a, v & 0xffff); }
	void m68ki_write_32(u32 a, u32 v) { m_host->write32(m_to, a, v); }
	void m68ki_write_32_pd(u32 a, u32 v) { m68ki_write_16(a + 2, v & 0xffff); m68ki_write_16(a, v >> 16); }     // the low half goes first
	u32 m68ki_read_8_fc(u32 a, u32 fc) { return m_host->read8_space(m_to, a, fc); }
	u32 m68ki_read_16_fc(u32 a, u32 fc) { return m_host->read16_space(m_to, a, fc); }
	u32 m68ki_read_32_fc(u32 a, u32 fc) { return m_host->read32_space(m_to, a, fc); }
	void m68ki_write_8_fc(u32 a, u32 fc, u32 v) { m_host->write8_space(m_to, a, fc, v & 0xff); }
	void m68ki_write_16_fc(u32 a, u32 fc, u32 v) { m_host->write16_space(m_to, a, fc, v & 0xffff); }
	void m68ki_write_32_fc(u32 a, u32 fc, u32 v) { m_host->write32_space(m_to, a, fc, v); }
	u32 m68ki_read_pcrel_8(u32 a) { return m68ki_read_8(a); }
	u32 m68ki_read_pcrel_16(u32 a) { return m68ki_read_16(a); }
	u32 m68ki_read_pcrel_32(u32 a) { return m68ki_read_32(a); }
	u32 m68ki_read_data_32(u32 a) { return m68ki_read_32(a); }
	u32 m68ki_read_imm_16() { u32 v = m_host->fetch16(m_to, m_pc) & 0xffff; m_pc += 2; return v; }
	u32 m68ki_read_imm_32() { u32 v = m_host->fetch32(m_to, m_pc); m_pc += 4; return v; }
	u32 m68ki_read_imm_8() { return m68ki_read_imm_16() & 0xff; }

	// Interrupts are up to the owner, between instructions
	void m68ki_check_interrupts() { }
	void m68ki_ic_clear() { }
	void debugger_privilege_hook() { }
	void debugger_exception_hook(int) { }
	void m_reset_cb(int on) { if (on) m_host->reset(m_to); }
	void m68ki_jump(u32 new_pc) { m_pc = new_pc & m_jump_mask; }
	const char *tag() { return ""; }
	template <typename... T> void logerror(const char *, T...) { }
	struct no_cpu_space { u32 read_word(u32, u32) { return 0; } };
	no_cpu_space *m_cpu_space;

	// The table has the average time of a 68000 multiplication, 54. It is 38, plus 2 for each set bit (MULU) or change between bits (MULS)
	template <typename T> T time_mulu(T by) { if (!CPU_TYPE_IS_COLDFIRE()) m_icount += 16 - 2 * __builtin_popcount(by & 0xffff); return by; }
	template <typename T> T time_muls(T by) { if (!CPU_TYPE_IS_COLDFIRE()) m_icount += 16 - 2 * __builtin_popcount((by ^ u32(by) << 1) & 0xffff); return by; }

	// CPU32 instructions that MAME does not have
	void cpu32_table_or_stop();
	void cpu32_look_up(u32 extension, u32 first, u32 second);

	// ColdFire instructions that differ from everyone else's
	void coldfire_movec();
	void coldfire_divide(u32 extension, u32 divisor);

#include "musashi_helpers.h"
#include "musashi_ops.h"
};
