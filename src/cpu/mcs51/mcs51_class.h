// license:BSD-3-Clause
// copyright-holders:Steve Ellenoff, Manuel Abadia, Couriersud
// Made by tools/import_mcs51.py from MAME, see third_party/mame. Do not edit.
enum {
		PSW_CY = 7, // Carry Flag
		PSW_AC = 6, // Aux.Carry Flag
		PSW_FO = 5, // User Flag
		PSW_RS = 3, // R Bank Select
		PSW_OV = 2, // Overflow Flag
		PSW_P  = 0, // Parity Flag
	};

	template<int bit> void set_bit(u8 &reg, bool state) {
		if (state)
			reg |= 1 << bit;
		else
			reg &= ~(1 << bit);
	}

	void set_cy (bool state) { set_bit<PSW_CY>(m_psw, state); }
	void set_ac (bool state) { set_bit<PSW_AC>(m_psw, state); }
	void set_fo (bool state) { set_bit<PSW_FO>(m_psw, state); }
	void set_rs (u8 state)   { m_psw = (m_psw & ~(3 << PSW_RS)) | (state << PSW_RS); }
	void set_ov (bool state) { set_bit<PSW_OV>(m_psw, state); }
	void set_p  (bool state) { set_bit<PSW_P >(m_psw, state); }

	void push_pc();
	void pop_pc();
	u8 bit_address_r(u8 offset);
	void bit_address_w(u8 offset, u8 bit);
	void do_add_flags(u8 a, u8 data, u8 c);
	void do_sub_flags(u8 a, u8 data, u8 c);
	void execute_op(u8 op);
	void acall(u8 r);
	void set_reg(u8 r, u8 v);
	u8 r_reg(u8 r);
	void add_a_byte(u8 r);
	void add_a_mem(u8 r);
	void add_a_ir(u8 r);
	void add_a_r(u8 r);
	void addc_a_byte(u8 r);
	void addc_a_mem(u8 r);
	void addc_a_ir(u8 r);
	void addc_a_r(u8 r);
	void ajmp(u8 r);
	void anl_mem_a(u8 r);
	void anl_mem_byte(u8 r);
	void anl_a_byte(u8 r);
	void anl_a_mem(u8 r);
	void anl_a_ir(u8 r);
	void anl_a_r(u8 r);
	void anl_c_bitaddr(u8 r);
	void anl_c_nbitaddr(u8 r);
	void cjne_a_byte(u8 r);
	void cjne_a_mem(u8 r);
	void cjne_ir_byte(u8 r);
	void cjne_r_byte(u8 r);
	void clr_bitaddr(u8 r);
	void clr_c(u8 r);
	void clr_a(u8 r);
	void cpl_bitaddr(u8 r);
	void cpl_c(u8 r);
	void cpl_a(u8 r);
	void da_a(u8 r);
	void dec_a(u8 r);
	void dec_mem(u8 r);
	void dec_ir(u8 r);
	void dec_r(u8 r);
	void div_ab(u8 r);
	void djnz_mem(u8 r);
	void djnz_r(u8 r);
	void inc_a(u8 r);
	void inc_mem(u8 r);
	void inc_ir(u8 r);
	void inc_r(u8 r);
	void inc_dptr(u8 r);
	void jb(u8 r);
	void jbc(u8 r);
	void jc(u8 r);
	void jmp_iadptr(u8 r);
	void jnb(u8 r);
	void jnc(u8 r);
	void jnz(u8 r);
	void jz(u8 r);
	void lcall(u8 r);
	void ljmp(u8 r);
	void mov_a_byte(u8 r);
	void mov_a_mem(u8 r);
	void mov_a_ir(u8 r);
	void mov_a_r(u8 r);
	void mov_mem_byte(u8 r);
	void mov_mem_mem(u8 r);
	void mov_ir_byte(u8 r);
	void mov_r_byte(u8 r);
	void mov_mem_ir(u8 r);
	void mov_mem_r(u8 r);
	void mov_dptr_byte(u8 r);
	void mov_bitaddr_c(u8 r);
	void mov_ir_mem(u8 r);
	void mov_r_mem(u8 r);
	void mov_mem_a(u8 r);
	void mov_ir_a(u8 r);
	void mov_r_a(u8 r);
	void movc_a_iapc(u8 r);
	void mov_c_bitaddr(u8 r);
	void movc_a_iadptr(u8 r);
	void movx_a_idptr(u8 r);
	void movx_a_ir(u8 r);
	void movx_idptr_a(u8 r);
	void movx_ir_a(u8 r);
	void mul_ab(u8 r);
	void nop(u8 r);
	void orl_mem_a(u8 r);
	void orl_mem_byte(u8 r);
	void orl_a_byte(u8 r);
	void orl_a_mem(u8 r);
	void orl_a_ir(u8 r);
	void orl_a_r(u8 r);
	void orl_c_bitaddr(u8 r);
	void orl_c_nbitaddr(u8 r);
	void pop(u8 r);
	void push(u8 r);
	void ret(u8 r);
	void reti(u8 r);
	void rl_a(u8 r);
	void rlc_a(u8 r);
	void rr_a(u8 r);
	void rrc_a(u8 r);
	void setb_c(u8 r);
	void setb_bitaddr(u8 r);
	void sjmp(u8 r);
	void subb_a_byte(u8 r);
	void subb_a_mem(u8 r);
	void subb_a_ir(u8 r);
	void subb_a_r(u8 r);
	void swap_a(u8 r);
	void xch_a_mem(u8 r);
	void xch_a_ir(u8 r);
	void xch_a_r(u8 r);
	void xchd_a_ir(u8 r);
	void xrl_mem_a(u8 r);
	void xrl_mem_byte(u8 r);
	void xrl_a_byte(u8 r);
	void xrl_a_mem(u8 r);
	void xrl_a_ir(u8 r);
	void xrl_a_r(u8 r);
	void illegal(u8 r);
