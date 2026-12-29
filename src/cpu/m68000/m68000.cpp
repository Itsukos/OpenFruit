// Runs Musashi's instructions, and adds the CPU32 instructions it lacks.
#include "m68000.hpp"

u16 m68000_musashi_device::m68ki_instruction_state_table[NUM_CPU_TYPES][0x10000];
u8 m68000_musashi_device::m68ki_cycles[NUM_CPU_TYPES][0x10000];

void m68000_musashi_device::build_opcode_table()
{
	if (m68ki_instruction_state_table[0][0x4afc]) return;
	for (int type = 0; type < NUM_CPU_TYPES; type++)
		for (u32 op = 0; op < 0x10000; op++) m68ki_instruction_state_table[type][op] = m68k_state_illegal;
	// The table goes from general patterns to special ones, so later entries replace earlier ones
	for (u16 state = 0; m68k_opcode_table[state].mask; state++)
	{
		const opcode_handler_struct &s = m68k_opcode_table[state];
		u16 extra = 0;
		do
		{
			for (int type = 0; type < NUM_CPU_TYPES; type++)
				if (s.cycles[type] != 255)
				{
					u16 op = s.match | extra;
					m68ki_instruction_state_table[type][op] = state;
					m68ki_cycles[type][op] = s.cycles[type];
				}
			extra = ((extra | s.mask) + 1) & ~s.mask;
		} while (extra);
	}
	// MAME gives the CPU32 the times of a 68020 with a cache and fast 32-bit memory. The machines here have neither, so use the
	// 68000's, as MFME does.
	m68ki_cycles[M68K_CPU32][0x4e73] = 24; m68ki_cycles[M68K_CPU32][0x4e72] = 8;       // RTE, STOP
	for (u32 op = 0; op < 0x10000; op++) if ((op & 0xff38) == 0x4a08) m68ki_cycles[M68K_CPU32][op] = 4;                     // TST An
	for (u32 op = 0; op < 0x10000; op++)
		if (m68ki_instruction_state_table[M68K_68000][op] != m68k_state_illegal && m68ki_instruction_state_table[M68K_CPU32][op] != m68k_state_illegal && op >> 1 != 0x4e72 >> 1) m68ki_cycles[M68K_CPU32][op] = m68ki_cycles[M68K_68000][op];
}

void m68000_musashi_device::connect(int type, u32 jump_mask, M68kRegisters *registers, const M68kHost *host, void *to)
{
	build_opcode_table();
	*this = m68000_musashi_device();
	m_registers = registers; m_host = host; m_to = to; m_type = type; m_jump_mask = jump_mask;
	m_state_table = m68ki_instruction_state_table[type]; m_cyc_instruction = m68ki_cycles[type]; m_cyc_exception = m68ki_exception_cycle_table[type];
	m_cyc_bcc_notake_b = m_cyc_bcc_notake_w = -2;
	m_cpu_type = type == M68K_68000 ? CPU_TYPE_000 : type == M68K_CPU32 ? CPU_TYPE_FSCPU32 : CPU_TYPE_COLDFIRE;
	m_sr_mask = type == M68K_68000 ? 0xa71f : 0xf71f;
	if (type != M68K_COLDFIRE)
	{
		m_cyc_exception = m68ki_exception_cycle_table[M68K_68000];
		m_cyc_bcc_notake_w = 2; m_cyc_dbcc_f_noexp = -2; m_cyc_dbcc_f_exp = 2; m_cyc_scc_r_true = 2;
		m_cyc_movem_w = 4; m_cyc_movem_l = 8; m_cyc_shift = 2; m_cyc_reset = 132;
	}
	else
	{
		m_cyc_movem_l = 1; m_cyc_reset = 132;
	}
	m_cyc_movem_store_w = m_cyc_movem_w; m_cyc_movem_store_l = m_cyc_movem_l;
}

int m68000_musashi_device::step()
{
	m_icount = 0;
	m_ppc = m_pc;
	m_ir = m_host->fetch_opcode(m_to, m_pc) & 0xffff;
	m_pc += 2;
	if (m_type == M68K_CPU32 && (m_ir & 0xffc0) == 0xf800) { cpu32_table_or_stop(); return -m_icount; }
	(this->*m68k_handler_table[m_state_table[m_ir]])();
	return int(m_cyc_instruction[m_ir]) - m_icount;
}

int m68000_musashi_device::step_with(M68kFlags &f)
{
	m_t1_flag = f.t1; m_t0_flag = f.t0; m_s_flag = f.s ? 4 : 0; m_m_flag = f.m ? 2 : 0; m_int_mask = f.interrupt_mask << 8;
	m_x_flag = f.x ? XFLAG_SET : 0; m_n_flag = f.n ? NFLAG_SET : 0; m_not_z_flag = f.not_z; m_v_flag = f.v ? VFLAG_SET : 0; m_c_flag = f.c ? CFLAG_SET : 0;
	int const cycles = step();
	f.t1 = m_t1_flag; f.t0 = m_t0_flag; f.s = m_s_flag >> 2; f.m = m_m_flag; f.interrupt_mask = m_int_mask >> 8;
	f.x = m_x_flag & XFLAG_SET; f.n = m_n_flag & NFLAG_SET; f.not_z = m_not_z_flag; f.v = m_v_flag & VFLAG_SET; f.c = m_c_flag & CFLAG_SET;
	return cycles;
}

int m68000_musashi_device::exception(u32 vector, u32 pc)
{
	m_stopped = 0;
	u32 const status = m68ki_init_exception(vector);
	m68ki_stack_frame_0000(pc, status, vector);
	m68ki_jump_vector(vector);
	return m_cyc_exception[vector];
}

void m68000_musashi_device::load_status(u32 value)
{
	m68ki_set_ccr(value);
	m_t1_flag = value & 0x8000; m_t0_flag = value & 0x4000; m_s_flag = value >> 11 & 4; m_m_flag = value >> 11 & 2; m_int_mask = value & 0x700;
}

// F800 to F83F. From the CPU32 Reference Manual, section 4: LPSTOP and the table look-up instructions TBLS, TBLSN, TBLU and TBLUN.
void m68000_musashi_device::cpu32_table_or_stop()
{
	u32 const extension = m68ki_read_imm_16();
	u32 const mode = m_ir >> 3 & 7, reg = m_ir & 7;

	if (m_ir == 0xf800 && extension == 0x01c0)          // LPSTOP: STOP that also turns off the clock
	{
		if (!m_s_flag) { m68ki_exception_privilege_violation(); return; }
		u32 const status = m68ki_read_imm_16();
		m_stopped |= STOP_LEVEL_STOP;
		m68ki_set_sr(status);
		m_icount -= 20;
		return;
	}

	bool const in_memory = extension & 0x100, has_address = mode == 2 || mode == 5 || mode == 6 || (mode == 7 && reg < 4);
	u32 const size = extension >> 6 & 3, bytes = 1 << size, index = REG_D()[extension >> 12 & 7] >> 8 & 0xff;
	if ((extension & 0x8238) || size == 3 || (in_memory ? !has_address : mode != 0)) { m68ki_exception_1111(); return; }

	if (!in_memory)                                     // between two registers
	{
		cpu32_look_up(extension, REG_D()[reg], REG_D()[extension & 7]);
		m_icount -= 26;
		return;
	}
	u32 ea = mode == 2 ? AY() : mode == 5 ? EA_AY_DI_8() : mode == 6 ? EA_AY_IX_8() : reg == 0 ? EA_AW_8() : reg == 1 ? EA_AL_8() : reg == 2 ? EA_PCDI_8() : EA_PCIX_8();
	ea += index * bytes;
	u32 const first = size == 0 ? m68ki_read_8(ea) : size == 1 ? m68ki_read_16(ea) : m68ki_read_32(ea);
	ea += bytes;
	u32 const second = size == 0 ? m68ki_read_8(ea) : size == 1 ? m68ki_read_16(ea) : m68ki_read_32(ea);
	cpu32_look_up(extension, first, second);
	m_icount -= 30;
}

// The result lies between first and second, as far as the low byte of the register says (in 256ths).
void m68000_musashi_device::cpu32_look_up(u32 extension, u32 first, u32 second)
{
	bool const is_signed = extension & 0x800, keep_fraction = extension & 0x400;
	u32 const size = extension >> 6 & 3, bits = 8 << size;
	u32 &result = REG_D()[extension >> 12 & 7];
	s64 const range = s64(1) << bits;
	s64 a = first & (range - 1), b = second & (range - 1);
	if (is_signed) { if (a >= range / 2) a -= range; if (b >= range / 2) b -= range; }
	s64 const exact = a * 256 + (b - a) * s64(result & 0xff);        // in 256ths

	m_v_flag = VFLAG_CLEAR; m_c_flag = CFLAG_CLEAR;
	if (keep_fraction)
	{
		result = u32(exact);
		if (size == 2) { s64 const whole = exact >> 8, limit = s64(1) << 23; m_v_flag = (is_signed ? whole < -limit || whole >= limit : whole >= limit * 2) ? VFLAG_SET : VFLAG_CLEAR; }
		m_n_flag = NFLAG_32(result); m_not_z_flag = result;
		return;
	}
	// To the nearest whole number, halves away from zero
	u32 const whole = u32(exact < 0 ? -((-exact + 128) >> 8) : (exact + 128) >> 8), mask = u32(range - 1);
	result = (result & ~mask) | (whole & mask);
	m_n_flag = (whole & mask) >> (bits - 8); m_not_z_flag = whole & mask;
}

// From the ColdFire Family Programmer's Reference Manual
void m68000_musashi_device::coldfire_movec()
{
	if (!m_s_flag) { m68ki_exception_privilege_violation(); return; }
	u32 const extension = m68ki_read_imm_16(), number = extension & 0xfff, value = REG_DA()[extension >> 12];
	if (number == 0x801) m_vbr = value & 0xfff00000;
	else
	{
		if (number == 2) m_cacr = value;
		if (!m_host->write_control(m_to, number, value)) m68ki_exception_illegal();
	}
}

// DIVU.L, DIVS.L, REMU.L and REMS.L: always 32 bits divided by 32. Gives the remainder if two registers are named, or else the quotient.
void m68000_musashi_device::coldfire_divide(u32 extension, u32 divisor)
{
	u32 const to = extension >> 12 & 7, remainder_to = extension & 7, dividend = REG_D()[to];
	bool const is_signed = extension & 0x800;
	if (divisor == 0) { m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE); return; }
	m_c_flag = CFLAG_CLEAR;
	if (is_signed && dividend == 0x80000000 && divisor == 0xffffffff) { m_v_flag = VFLAG_SET; return; }
	u32 const quotient = is_signed ? u32(s32(dividend) / s32(divisor)) : dividend / divisor;
	REG_D()[remainder_to] = to == remainder_to ? quotient : is_signed ? u32(s32(dividend) % s32(divisor)) : dividend % divisor;
	m_n_flag = NFLAG_32(quotient); m_not_z_flag = quotient; m_v_flag = VFLAG_CLEAR;
}

struct M68k { m68000_musashi_device device; };
extern "C" {
const uint32_t m68k_size = sizeof(M68k);
void m68k_connect(M68k *cpu, int type, uint32_t jump_mask, M68kRegisters *registers, const M68kHost *host, void *to) { cpu->device.connect(type, jump_mask, registers, host, to); }
int m68k_step(M68k *cpu) { return cpu->device.step(); }
int m68k_step_with(M68k *cpu, M68kFlags *flags) { return cpu->device.step_with(*flags); }
int m68k_exception(M68k *cpu, uint32_t vector, uint32_t pc) { return cpu->device.exception(vector, pc); }
uint32_t m68k_status(const M68k *cpu) { return cpu->device.status(); }
void m68k_set_status(M68k *cpu, uint32_t value) { cpu->device.set_status(value); }
void m68k_load_status(M68k *cpu, uint32_t value) { cpu->device.load_status(value); }
int m68k_stopped(const M68k *cpu) { return cpu->device.stopped(); }
void m68k_wake(M68k *cpu) { cpu->device.wake(); }
}
