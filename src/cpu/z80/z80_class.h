// license:BSD-3-Clause
// copyright-holders:Juergen Buchmueller, Andrei I. Holub
// Made by tools/import_z80.py from MAME, see third_party/mame. Do not edit.
void illegal_1();
	void illegal_2();
	template <u8 Bit, bool State> void set_service_attention() { static_assert(Bit < 8, "out of range bit index"); if (State) m_service_attention |= (1 << Bit); else m_service_attention &= ~(1 << Bit); };
	template <u8 Bit> bool get_service_attention() { static_assert(Bit < 8, "out of range bit index"); return m_service_attention & (1 << Bit); };

	void halt();
	void leave_halt();
	void inc(u8 &r);
	void dec(u8 &r);
	void rlca();
	void rrca();
	void rla();
	void rra();
	void add_a(u8 value);
	void adc_a(u8 value);
	void sub_a(u8 value);
	void sbc_a(u8 value);
	void neg();
	void daa();
	void and_a(u8 value);
	void or_a(u8 value);
	void xor_a(u8 value);
	void cp(u8 value);
	void exx();
	u8 rlc(u8 value);
	u8 rrc(u8 value);
	u8 rl(u8 value);
	u8 rr(u8 value);
	u8 sla(u8 value);
	u8 sra(u8 value);
	u8 sll(u8 value);
	u8 srl(u8 value);
	void bit(int bit, u8 value);
	void bit_hl(int bit, u8 value);
	void bit_xy(int bit, u8 value);
	u8 res(int bit, u8 value);
	u8 set(int bit, u8 value);
	void ei();
	void block_io_interrupted_flags();

	static constexpr u8 SA_BUSREQ        = 0;
	static constexpr u8 SA_NMI_PENDING   = 1;
	static constexpr u8 SA_IRQ_ON        = 2;
	static constexpr u8 SA_HALT          = 3;
	static constexpr u8 SA_AFTER_EI      = 4;
	static constexpr u8 SA_AFTER_LDAIR   = 5;
	static constexpr u8 SA_NSC800_IRQ_ON = 6;
	struct
	{
		u8 s_val;  // bit 7, other bits = don't care
		u8 z_val;  // 0 or not 0
		u8 yx_val; // bit 5 for Y, bit 3 for X, other bits = don't care
		u8 h_val;  // bit 4, other bits = don't care
		u8 pv_val; // overflow case set in the way that pv() returns desired value
		bool n;
		bool c;

		u8 q;      // CCF/SCF YX mask
		u8 qtemp;

		u8 s() const { return s_val & 0x80; }
		u8 z() const { return z_val ? 0 : 0x40; }
		u8 yx() const { return yx_val & 0x28; }
		u8 h() const { return h_val & 0x10; }
		u8 pv() const {
			u8 val = pv_val;
			val ^= val >> 4;
			val ^= val << 2;
			val ^= val >> 1;
			return ~val & 0x04;
		}
	} m_f;
	u8 get_f();
	void set_f(u8 f);
