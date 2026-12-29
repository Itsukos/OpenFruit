// license:BSD-3-Clause
// copyright-holders:Olivier Galibert
// Made by tools/import_h8.py from MAME, see third_party/mame. Do not edit.
u8 H8::do_addx8(u8 v1, u8 v2)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	u16 res = v1 + v2 + c;
	m_CCR &= ~(F_N|F_V|F_C);
	if(m_has_hc) {
		if(((v1 & 0xf) + (v2 & 0xf) + c) & 0x10)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(u8(res))
		m_CCR &= ~F_Z;
	if(s8(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	if(res & 0x100)
		m_CCR |= F_C;
	return res;
}

u8 H8::do_subx8(u8 v1, u8 v2)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	u16 res = v1 - v2 - c;
	m_CCR &= ~(F_N|F_V|F_C);
	if(m_has_hc) {
		if(((v1 & 0xf) - (v2 & 0xf) - c) & 0x10)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(u8(res))
		m_CCR &= ~F_Z;
	if(s8(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	if(res & 0x100)
		m_CCR |= F_C;
	return res;
}

u8 H8::do_inc8(u8 v1, u8 v2)
{
	u8 res = v1 + v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s8(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	return res;
}

u16 H8::do_inc16(u16 v1, u16 v2)
{
	u16 res = v1 + v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s16(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x8000)
		m_CCR |= F_V;
	return res;
}

u32 H8::do_inc32(u32 v1, u32 v2)
{
	u32 res = v1 + v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s32(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x80000000)
		m_CCR |= F_V;
	return res;
}

u8 H8::do_add8(u8 v1, u8 v2)
{
	u16 res = v1 + v2;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xf) + (v2 & 0xf)) & 0x10)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u8(res))
		m_CCR |= F_Z;
	else if(s8(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	if(res & 0x100)
		m_CCR |= F_C;
	return res;
}

u16 H8::do_add16(u16 v1, u16 v2)
{
	u32 res = v1 + v2;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xfff) + (v2 & 0xfff)) & 0x1000)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u16(res))
		m_CCR |= F_Z;
	else if(s16(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x8000)
		m_CCR |= F_V;
	if(res & 0x10000)
		m_CCR |= F_C;
	return res;
}

u32 H8::do_add32(u32 v1, u32 v2)
{
	u64 res = u64(v1) + u64(v2);
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xfffffff) + (v2 & 0xfffffff)) & 0x10000000)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u32(res))
		m_CCR |= F_Z;
	else if(s32(res) < 0)
		m_CCR |= F_N;
	if(~(v1^v2) & (v1^res) & 0x80000000)
		m_CCR |= F_V;
	if(res & 0x100000000ULL)
		m_CCR |= F_C;
	return u32(res);
}

u8 H8::do_dec8(u8 v1, u8 v2)
{
	u8 res = v1 - v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s8(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	return res;
}

u16 H8::do_dec16(u16 v1, u16 v2)
{
	u16 res = v1 - v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s16(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x8000)
		m_CCR |= F_V;
	return res;
}

u32 H8::do_dec32(u32 v1, u32 v2)
{
	u32 res = v1 - v2;
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!res)
		m_CCR |= F_Z;
	else if(s32(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x80000000)
		m_CCR |= F_V;
	return res;
}

u8 H8::do_sub8(u8 v1, u8 v2)
{
	u16 res = v1 - v2;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xf) - (v2 & 0xf)) & 0x10)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u8(res))
		m_CCR |= F_Z;
	else if(s8(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x80)
		m_CCR |= F_V;
	if(res & 0x100)
		m_CCR |= F_C;
	return res;
}

u16 H8::do_sub16(u16 v1, u16 v2)
{
	u32 res = v1 - v2;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xfff) - (v2 & 0xfff)) & 0x1000)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u16(res))
		m_CCR |= F_Z;
	else if(s16(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x8000)
		m_CCR |= F_V;
	if(res & 0x10000)
		m_CCR |= F_C;
	return res;
}

u32 H8::do_sub32(u32 v1, u32 v2)
{
	u64 res = u64(v1) - u64(v2);
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(m_has_hc) {
		if(((v1 & 0xfffffff) - (v2 & 0xfffffff)) & 0x10000000)
			m_CCR |= F_H;
		else
			m_CCR &= ~F_H;
	}
	if(!u32(res))
		m_CCR |= F_Z;
	else if(s32(res) < 0)
		m_CCR |= F_N;
	if((v1^v2) & (v1^res) & 0x80000000)
		m_CCR |= F_V;
	if(res & 0x100000000ULL)
		m_CCR |= F_C;
	return u32(res);
}

u8 H8::do_shal8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80)
		m_CCR |= F_C;
	if((v & 0xc0) == 0x40 || (v & 0xc0) == 0x80)
		m_CCR |= F_V;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_shal16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x8000)
		m_CCR |= F_C;
	if((v & 0xc000) == 0x4000 || (v & 0xc000) == 0x8000)
		m_CCR |= F_V;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_shal32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80000000)
		m_CCR |= F_C;
	if((v & 0xc0000000) == 0x40000000 || (v & 0xc0000000) == 0x80000000)
		m_CCR |= F_V;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

u8 H8::do_shar8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(v & 0x40) {
		v |= 0x80;
		m_CCR |= F_N;
	}
	return v;
}

u16 H8::do_shar16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(v & 0x4000) {
		v |= 0x8000;
		m_CCR |= F_N;
	}
	return v;
}

u32 H8::do_shar32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(v & 0x40000000) {
		v |= 0x80000000;
		m_CCR |= F_N;
	}
	return v;
}

u8 H8::do_shll8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80)
		m_CCR |= F_C;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_shll16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x8000)
		m_CCR |= F_C;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_shll32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80000000)
		m_CCR |= F_C;
	v <<= 1;
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

u8 H8::do_shlr8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	return v;
}

u16 H8::do_shlr16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	return v;
}

u32 H8::do_shlr32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 1)
		m_CCR |= F_C;
	v >>= 1;
	if(!v)
		m_CCR |= F_Z;
	return v;
}

u8 H8::do_rotl8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80)
		m_CCR |= F_C;
	v = (v << 1) | (v >> 7);
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_rotl16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x8000)
		m_CCR |= F_C;
	v = (v << 1) | (v >> 15);
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_rotl32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80000000)
		m_CCR |= F_C;
	v = (v << 1) | (v >> 31);
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

u8 H8::do_rotr8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x01)
		m_CCR |= F_C;
	v = (v << 7) | (v >> 1);
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_rotr16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x0001)
		m_CCR |= F_C;
	v = (v << 15) | (v >> 1);
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_rotr32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x00000001)
		m_CCR |= F_C;
	v = (v << 31) | (v >> 1);
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

u8 H8::do_rotxl8(u8 v)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80)
		m_CCR |= F_C;
	v = (v << 1) | c;
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_rotxl16(u16 v)
{
	u16 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x8000)
		m_CCR |= F_C;
	v = (v << 1) | c;
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_rotxl32(u32 v)
{
	u32 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x80000000)
		m_CCR |= F_C;
	v = (v << 1) | c;
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

u8 H8::do_rotxr8(u8 v)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x01)
		m_CCR |= F_C;
	v = (v >> 1) | (c << 7);
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
	return v;
}

u16 H8::do_rotxr16(u16 v)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x0001)
		m_CCR |= F_C;
	v = (v >> 1) | (c << 15);
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
	return v;
}

u32 H8::do_rotxr32(u32 v)
{
	u8 c = m_CCR & F_C ? 1 : 0;
	m_CCR &= ~(F_N|F_V|F_Z|F_C);
	if(v & 0x00000001)
		m_CCR |= F_C;
	v = (v >> 1) | (c << 31);
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
	return v;
}

void H8::set_nzv8(u8 v)
{
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!v)
		m_CCR |= F_Z;
	else if(s8(v) < 0)
		m_CCR |= F_N;
}

void H8::set_nzv16(u16 v)
{
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
}

void H8::set_nzv32(u32 v)
{
	m_CCR &= ~(F_N|F_V|F_Z);
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
}

void H8::set_nz16(u16 v)
{
	m_CCR &= ~(F_N|F_Z);
	if(!v)
		m_CCR |= F_Z;
	else if(s16(v) < 0)
		m_CCR |= F_N;
}

void H8::set_nz32(u32 v)
{
	m_CCR &= ~(F_N|F_Z);
	if(!v)
		m_CCR |= F_Z;
	else if(s32(v) < 0)
		m_CCR |= F_N;
}

void H8::nop()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_l_r32ih_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP2 = r32_r(m_IR[1] >> 4);
	m_TMP1 = read16(m_TMP2) << 16;
	m_TMP1 |= read16(m_TMP2+2);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32l_r32ih()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP2 = r32_r(m_IR[1] >> 4);
	m_TMP1 = r32_r(m_IR[1]);
	set_nzv32(m_TMP1);
	write16(m_TMP2, m_TMP1 >> 16);
	write16(m_TMP2+2, m_TMP1);
	prefetch_done();
}

void H8::mov_l_abs16_r32l()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP2 = s16(m_IR[2]);
	m_TMP1 = read16(m_TMP2) << 16;
	m_TMP1 |= read16(m_TMP2+2);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	prefetch_done();
}

void H8::mov_l_abs32_r32l()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP2 = (m_IR[2] << 16) | m_IR[3];
	m_TMP1 = read16(m_TMP2) << 16;
	m_TMP1 |= read16(m_TMP2+2);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32l_abs16()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1]);
	m_TMP2 = s16(m_IR[2]);
	set_nzv32(m_TMP1);
	write16(m_TMP2, m_TMP1 >> 16);
	write16(m_TMP2+2, m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32l_abs32()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1]);
	m_TMP2 = (m_IR[2] << 16) | m_IR[3];
	set_nzv32(m_TMP1);
	write16(m_TMP2, m_TMP1 >> 16);
	write16(m_TMP2+2, m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32ph_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP2 = r32_r(m_IR[1] >> 4);
	m_TMP1 = read16(m_TMP2) << 16;
	m_TMP1 |= read16(m_TMP2+2);
	m_TMP2 += 4;
	r32_w(m_IR[1] >> 4, m_TMP2);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32l_pr32h()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP2 = r32_r(m_IR[1] >> 4);
	m_TMP2 -= 4;
	r32_w(m_IR[1] >> 4, m_TMP2);
	m_TMP1 = r32_r(m_IR[1]);
	set_nzv32(m_TMP1);
	write16(m_TMP2, m_TMP1 >> 16);
	write16(m_TMP2+2, m_TMP1);
	prefetch_done();
}

void H8::mov_l_r32d16h_r32l()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + s16(m_IR[2]);
	m_TMP2 = read16(m_TMP1) << 16;
	m_TMP2 |= read16(m_TMP1+2);
	set_nzv32(m_TMP2);
	r32_w(m_IR[1], m_TMP2);
	prefetch_done();
}

void H8::mov_l_r32l_r32d16h()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + s16(m_IR[2]);
	m_TMP2 = r32_r(m_IR[1]);
	set_nzv32(m_TMP2);
	write16(m_TMP1, m_TMP2 >> 16);
	write16(m_TMP1+2, m_TMP2);
	prefetch_done();
}

void H8::mov_l_r32d32hh_r32l()
{
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_IR[4] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + (m_IR[3] << 16) + m_IR[4];
	m_TMP2 = read16(m_TMP1) << 16;
	m_TMP2 |= read16(m_TMP1+2);
	set_nzv32(m_TMP2);
	r32_w(m_IR[2], m_TMP2);
	prefetch_done();
}

void H8::mov_l_r32l_r32d32hh()
{
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_IR[4] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + (m_IR[3] << 16) + m_IR[4];
	m_TMP2 = r32_r(m_IR[2]);
	set_nzv32(m_TMP2);
	write16(m_TMP1, m_TMP2 >> 16);
	write16(m_TMP1+2, m_TMP2);
	prefetch_done();
}

void H8::ldc_w_r32ih_ccr()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4);
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::stc_w_ccr_r32ih()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4);
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::ldc_w_abs16_ccr()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = s16(m_IR[2]);
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::ldc_w_abs32_ccr()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = (m_IR[2] << 16) | m_IR[3];
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::stc_w_ccr_abs16()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = s16(m_IR[2]);
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::stc_w_ccr_abs32()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = (m_IR[2] << 16) | m_IR[3];
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::ldc_w_r32ph_ccr()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP1 = r32_r(m_IR[1] >> 4);
	r32_w(m_IR[1] >> 4, m_TMP1+2);
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::stc_w_ccr_pr32h()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP1 = r32_r(m_IR[1] >> 4) - 2;
	r32_w(m_IR[1] >> 4, m_TMP1);
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::ldc_w_r32d16h_ccr()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + s16(m_IR[2]);
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::stc_w_ccr_r32d16h()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + s16(m_IR[2]);
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::ldc_w_r32d32hh_ccr()
{
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_IR[4] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + (m_IR[3] << 16) + m_IR[4];
	m_CCR = read16(m_TMP1) >> 8;
	update_irq_filter();
	prefetch_done_noirq();
}

void H8::stc_w_ccr_r32d32hh()
{
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_IR[4] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[1] >> 4) + (m_IR[3] << 16) + m_IR[4];
	write16(m_TMP1, (m_CCR << 8) | m_CCR);
	prefetch_done();
}

void H8::sleep()
{
	m_asleep = true;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mulxs_b_r8h_r16l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = s8(r16_r(m_IR[1])) * s8(r8_r(m_IR[1] >> 4));
	set_nz16(m_TMP1);
	r16_w(m_IR[1], m_TMP1);
	internal(m_has_mac ? 2 : 11);
	prefetch_done();
}

void H8::mulxs_w_r16h_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = s16(r32_r(m_IR[1])) * s16(r16_r(m_IR[1] >> 4));
	set_nz32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	internal(m_has_mac ? 3 : 19);
	prefetch_done();
}

void H8::divxs_b_r8h_r16l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(11);
	m_TMP1 = s16(r16_r(m_IR[1]));
	m_TMP2 = s8(r8_r(m_IR[1] >> 4));
	m_CCR &= ~(F_Z|F_N);
	if(!m_TMP2) {
		m_CCR |= F_Z;
	} else {
		// Conditions:
		//    p = q*d + r
		//    abs(r) < abs(d)
		//    p and r are same sign or r=0
		// p = +20, d = +3 -> q =  6, r =  2
		// p = +20, d = -3 -> q = -7, r =  1
		// p = -20, d = +3 -> q = -6, r = -2
		// p = -20, d = -3 -> q =  7, r = -1
		int q, r;
		if(m_TMP2 & 0x80000000) {
			if(m_TMP1 & 0x80000000) { // - -
				q = (-m_TMP1) / (-m_TMP2);
				r = -((-m_TMP1) % (-m_TMP2));
			} else {       // + -
				q = -(m_TMP1 / (-m_TMP2));
				r = m_TMP1 % (-m_TMP2);
			}
		} else {
			if(m_TMP1 & 0x80000000) { // - +
				q = -((-m_TMP1) / m_TMP2);
				r = -((-m_TMP1) % m_TMP2);
			} else {       // + +
				q = m_TMP1 / m_TMP2;
				r = m_TMP1 % m_TMP2;
			}
		}
		if(q < 0)
			m_CCR |= F_N;
		r16_w(m_IR[1], (q & 0xff) | ((r & 0xff) << 8));
	}
	prefetch_done();
}

void H8::divxs_w_r16h_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(19);
	m_TMP1 = r32_r(m_IR[1]);
	m_TMP2 = s16(r16_r(m_IR[1] >> 4));
	m_CCR &= ~(F_Z|F_N);
	if(!m_TMP2) {
		m_CCR |= F_Z;
	} else {
		// Conditions:
		//    p = q*d + r
		//    abs(r) < abs(d)
		//    p and r are same sign or r=0
		// p = +20, d = +3 -> q =  6, r =  2
		// p = +20, d = -3 -> q = -7, r =  1
		// p = -20, d = +3 -> q = -6, r = -2
		// p = -20, d = -3 -> q =  7, r = -1
		int q, r;
		if(m_TMP2 & 0x80000000) {
			if(m_TMP1 & 0x80000000) { // - -
				q = (-m_TMP1) / (-m_TMP2);
				r = -((-m_TMP1) % (-m_TMP2));
			} else {       // + -
				q = -(m_TMP1 / (-m_TMP2));
				r = m_TMP1 % (-m_TMP2);
			}
		} else {
			if(m_TMP1 & 0x80000000) { // - +
				q = -((-m_TMP1) / m_TMP2);
				r = -((-m_TMP1) % m_TMP2);
			} else {       // + +
				q = m_TMP1 / m_TMP2;
				r = m_TMP1 % m_TMP2;
			}
		}
		if(q < 0)
			m_CCR |= F_N;
		r32_w(m_IR[1], (q & 0xffff) | ((r & 0xffff) << 16));
	}
	prefetch_done();
}

void H8::or_l_r32h_r32l()
{
	m_TMP1 = r32_r(m_IR[1] >> 4) | r32_r(m_IR[1]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_l_r32h_r32l()
{
	m_TMP1 = r32_r(m_IR[1] >> 4) ^ r32_r(m_IR[1]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_l_r32h_r32l()
{
	m_TMP1 = r32_r(m_IR[1] >> 4) & r32_r(m_IR[1]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[1], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::stc_ccr_r8l()
{
	r8_w(m_IR[0], m_CCR);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::ldc_r8l_ccr()
{
	m_CCR = r8_r(m_IR[0]);
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::orc_imm8_ccr()
{
	m_CCR |= m_IR[0];
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::xorc_imm8_ccr()
{
	m_CCR ^= m_IR[0];
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::andc_imm8_ccr()
{
	m_CCR &= m_IR[0];
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::ldc_imm8_ccr()
{
	m_CCR = m_IR[0];
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::add_b_r8h_r8l()
{
	r8_w(m_IR[0], do_add8(r8_r(m_IR[0]), r8_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::add_w_r16h_r16l()
{
	r16_w(m_IR[0], do_add16(r16_r(m_IR[0]), r16_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::inc_b_one_r8l()
{
	r8_w(m_IR[0], do_inc8(r8_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::add_l_r32h_r32l()
{
	r32_w(m_IR[0], do_add32(r32_r(m_IR[0]), r32_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::adds_l_one_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])+1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::inc_w_one_r16l()
{
	r16_w(m_IR[0], do_inc16(r16_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::inc_l_one_r32l()
{
	r32_w(m_IR[0], do_inc32(r32_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::adds_l_two_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])+2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::adds_l_four_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])+4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::inc_w_two_r16l()
{
	r16_w(m_IR[0], do_inc16(r16_r(m_IR[0]), 2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::inc_l_two_r32l()
{
	r32_w(m_IR[0], do_inc32(r32_r(m_IR[0]), 2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_b_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0] >> 4);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_w_r16h_r16l()
{
	m_TMP1 = r16_r(m_IR[0] >> 4);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::addx_b_r8h_r8l()
{
	r8_w(m_IR[0], do_addx8(r8_r(m_IR[0]), r8_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::daa_b_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP2 = 0;
	if(m_CCR & F_C) {
		if(m_has_hc && (m_CCR & F_H)) {
			if((m_TMP1 & 0xf0) <= 0x30 && (m_TMP1 & 0x0f) <= 3)
				m_TMP2 = 0x66;
		} else {
			if((m_TMP1 & 0xf0) <= 0x20)
				m_TMP2 = (m_TMP1 & 0x0f) <= 9 ? 0x60 : 0x66;
		}
	} else {
		if(m_has_hc && (m_CCR & F_H)) {
			if((m_TMP1 & 0x0f) <= 3)
				m_TMP2 = (m_TMP1 & 0xf0) <= 0x90 ? 0x06 : 0x66;
		} else {
			if((m_TMP1 & 0x0f) <= 9)
				m_TMP2 = (m_TMP1 & 0xf0) <= 0x90 ? 0x00 : 0x60;
			else
				m_TMP2 = (m_TMP1 & 0xf0) <= 0x80 ? 0x06 : 0x66;
		}
	}
	r8_w(m_IR[0], do_add8(m_TMP1, m_TMP2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_l_r32h_r32l()
{
	m_TMP1 = r32_r(m_IR[0] >> 4);
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shll_b_r8l()
{
	r8_w(m_IR[0], do_shll8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shll_w_r16l()
{
	r16_w(m_IR[0], do_shll16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shll_l_r32l()
{
	r32_w(m_IR[0], do_shll32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shal_b_r8l()
{
	r8_w(m_IR[0], do_shal8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shal_w_r16l()
{
	r16_w(m_IR[0], do_shal16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shal_l_r32l()
{
	r32_w(m_IR[0], do_shal32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shlr_b_r8l()
{
	r8_w(m_IR[0], do_shlr8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shlr_w_r16l()
{
	r16_w(m_IR[0], do_shlr16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shlr_l_r32l()
{
	r32_w(m_IR[0], do_shlr32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shar_b_r8l()
{
	r8_w(m_IR[0], do_shar8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shar_w_r16l()
{
	r16_w(m_IR[0], do_shar16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::shar_l_r32l()
{
	r32_w(m_IR[0], do_shar32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxl_b_r8l()
{
	r8_w(m_IR[0], do_rotxl8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxl_w_r16l()
{
	r16_w(m_IR[0], do_rotxl16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxl_l_r32l()
{
	r32_w(m_IR[0], do_rotxl32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotl_b_r8l()
{
	r8_w(m_IR[0], do_rotl8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotl_w_r16l()
{
	r16_w(m_IR[0], do_rotl16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotl_l_r32l()
{
	r32_w(m_IR[0], do_rotl32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxr_b_r8l()
{
	r8_w(m_IR[0], do_rotxr8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxr_w_r16l()
{
	r16_w(m_IR[0], do_rotxr16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotxr_l_r32l()
{
	r32_w(m_IR[0], do_rotxr32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotr_b_r8l()
{
	r8_w(m_IR[0], do_rotr8(r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotr_w_r16l()
{
	r16_w(m_IR[0], do_rotr16(r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::rotr_l_r32l()
{
	r32_w(m_IR[0], do_rotr32(r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::or_b_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0] >> 4) | r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_b_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0] >> 4) ^ r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_b_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0] >> 4) & r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::not_b_r8l()
{
	m_TMP1 = ~r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::not_w_r16l()
{
	m_TMP1 = ~r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::not_l_r32l()
{
	m_TMP1 = ~r32_r(m_IR[0]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::extu_w_r16l()
{
	m_TMP1 = u8(r16_r(m_IR[0]));
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::extu_l_r32l()
{
	m_TMP1 = u16(r32_r(m_IR[0]));
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::neg_b_r8l()
{
	r8_w(m_IR[0], do_sub8(0, r8_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::neg_w_r16l()
{
	r16_w(m_IR[0], do_sub16(0, r16_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::neg_l_r32l()
{
	r32_w(m_IR[0], do_sub32(0, r32_r(m_IR[0])));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::exts_w_r16l()
{
	m_TMP1 = s8(r16_r(m_IR[0]));
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::exts_l_r32l()
{
	m_TMP1 = s16(r32_r(m_IR[0]));
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::sub_b_r8h_r8l()
{
	r8_w(m_IR[0], do_sub8(r8_r(m_IR[0]), r8_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::sub_w_r16h_r16l()
{
	r16_w(m_IR[0], do_sub16(r16_r(m_IR[0]), r16_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::dec_b_one_r8l()
{
	r8_w(m_IR[0], do_dec8(r8_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::sub_l_r32h_r32l()
{
	r32_w(m_IR[0], do_sub32(r32_r(m_IR[0]), r32_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::subs_l_one_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])-1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::dec_w_one_r16l()
{
	r16_w(m_IR[0], do_dec16(r16_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::dec_l_one_r32l()
{
	r32_w(m_IR[0], do_dec32(r32_r(m_IR[0]), 1));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::subs_l_two_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])-2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::subs_l_four_r32l()
{
	r32_w(m_IR[0], r32_r(m_IR[0])-4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::dec_w_two_r16l()
{
	r16_w(m_IR[0], do_dec16(r16_r(m_IR[0]), 2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::dec_l_two_r32l()
{
	r32_w(m_IR[0], do_dec32(r32_r(m_IR[0]), 2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_b_r8h_r8l()
{
	do_sub8(r8_r(m_IR[0]), r8_r(m_IR[0] >> 4));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_w_r16h_r16l()
{
	do_sub16(r16_r(m_IR[0]), r16_r(m_IR[0] >> 4));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::subx_b_r8h_r8l()
{
	r8_w(m_IR[0], do_subx8(r8_r(m_IR[0]), r8_r(m_IR[0] >> 4)));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::das_b_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP2 = 0;
	if(m_CCR & F_C) {
		if(m_has_hc && (m_CCR & F_H)) {
			if((m_TMP1 & 0xf0) >= 0x60 && (m_TMP1 & 0x0f) >= 6)
				m_TMP2 = 0x9a;
		} else {
			if((m_TMP1 & 0xf0) >= 0x70 && (m_TMP1 & 0x0f) <= 9)
				m_TMP2 = 0xa0;
		}
	} else {
		if(m_has_hc && (m_CCR & F_H)) {
			if((m_TMP1 & 0xf0) <= 0x80 && (m_TMP1 & 0x0f) >= 6)
				m_TMP2 = 0xfa;
		}
	}
	r8_w(m_IR[0], do_add8(m_TMP1, m_TMP2));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_l_r32h_r32l()
{
	do_sub32(r32_r(m_IR[0]), r32_r(m_IR[0] >> 4));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_b_abs8_r8u()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read8(0xffffff00 | m_IR[0]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0] >> 8, m_TMP1);
	prefetch_done();
}

void H8::mov_b_r8u_abs8()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r8_r(m_IR[0] >> 8);
	set_nzv8(m_TMP1);
	write8(0xffffff00 | m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::bt_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(true)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bf_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(false)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bhi_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & (F_C|F_Z)))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bls_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & (F_C|F_Z))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bcc_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_C))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bcs_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_C)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bne_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_Z))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::beq_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_Z)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bvc_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bvs_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bpl_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_N))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bmi_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_N)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bge_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!((m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::blt_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if((m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bgt_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!((m_CCR & F_Z) || (m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::ble_rel8()
{
	const int extra = 3;
	m_TMP1 = m_PC + s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if((m_CCR & F_Z) || (m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::mulxu_b_r8h_r16l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	r16_w(m_IR[0], u8(r16_r(m_IR[0])) * r8_r(m_IR[0] >> 4));
	internal(m_has_mac ? 2 : 11);
	prefetch_done();
}

void H8::divxu_b_r8h_r16l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(11);
	m_TMP1 = r16_r(m_IR[0]);
	m_TMP2 = r8_r(m_IR[0] >> 4);
	m_CCR &= ~(F_Z|F_N);
	if(m_TMP2 & 0x80)
		m_CCR |= F_N;
	if(!m_TMP2) {
		m_CCR |= F_Z;
	} else {
		int q = m_TMP1 / m_TMP2;
		int r = m_TMP1 % m_TMP2;
		r16_w(m_IR[0], (q & 0xff) | ((r & 0xff) << 8));
	}
	prefetch_done();
}

void H8::mulxu_w_r16h_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	r32_w(m_IR[0], u16(r32_r(m_IR[0])) * r16_r(m_IR[0] >> 4));
	internal(m_has_mac ? 3 : 19);
	prefetch_done();
}

void H8::divxu_w_r16h_r32l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(19);
	m_TMP1 = r32_r(m_IR[0]);
	m_TMP2 = r16_r(m_IR[0] >> 4);
	m_CCR &= ~(F_Z|F_N);
	if(m_TMP2 & 0x8000)
		m_CCR |= F_N;
	if(!m_TMP2) {
		m_CCR |= F_Z;
	} else {
		int q = m_TMP1 / m_TMP2;
		int r = m_TMP1 % m_TMP2;
		r32_w(m_IR[0], (q & 0xffff) | ((r & 0xffff) << 16));
	}
	prefetch_done();
}

void H8::rts()
{
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(7);
	if(m_mode_advanced) {
		m_TMP2 = read16(m_TMP1) << 16;
		m_TMP2 |= read16(m_TMP1+2);
		r32_w(7, m_TMP1+4);
	} else {
		m_TMP2 = read16(m_TMP1);
		r32_w(7, m_TMP1+2);
	}
	internal(1);
	m_PC = m_TMP2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bsr_rel8()
{
	fetch_time();
	m_TMP2 = m_PC;
	m_PC += s8(m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = r32_r(7) - 4;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2 >> 16);
		write16(m_TMP1+2, m_TMP2);
	} else {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2);
	}
	prefetch_done();
}

void H8::rte()
{
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(7);
	if(exr_in_stack()) {
		m_EXR = (read16(m_TMP1) >> 8) | EXR_NC;
		m_TMP1 += 2;
	}
	m_TMP2 = read16(m_TMP1);
	m_CCR = m_TMP2 >> 8;
	if(m_mode_advanced) {
		m_TMP2 = (m_TMP2 & 0xff) << 16;
		m_TMP2 |= read16(m_TMP1+2);
	} else {
		m_TMP2 = read16(m_TMP1+2);
	}
	r32_w(7, m_TMP1+4);
	internal(1);
	m_PC = m_TMP2;
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_notrace();
}

void H8::trapa_imm2()
{
	fetch_time();
	internal(1);
	m_TMP1 = r32_r(7) - 2;
	r32_w(7, m_TMP1);
	write16(m_TMP1, m_PC);
	m_TMP1 = r32_r(7) - 2;
	r32_w(7, m_TMP1);
	write16(m_TMP1, (m_CCR << 8) | ((m_PC >> 16) & 0xff));
	if(exr_in_stack()) {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_EXR << 8);
	}
	m_taken_irq_vector = trapa_setup() + ((m_IR[0] >> 4) & 3);
	if(m_mode_advanced) {
		m_IR[0] = read16i(4*m_taken_irq_vector);
		m_IR[1] = read16i(4*m_taken_irq_vector+2);
		m_PC = (m_IR[0] << 16) | m_IR[1];
	} else {
		m_PC = read16i(2*m_taken_irq_vector);
	}
	internal(1);
	update_irq_filter();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bt_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(true)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bf_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(false)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bhi_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & (F_C|F_Z)))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bls_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & (F_C|F_Z))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bcc_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_C))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bcs_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_C)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bne_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_Z))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::beq_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_Z)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bvc_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bvs_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bpl_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!(m_CCR & F_N))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bmi_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(m_CCR & F_N)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bge_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!((m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::blt_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if((m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::bgt_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if(!((m_CCR & F_Z) || (m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V))
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::ble_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	const int extra = 2;     // Hitachi: 2 internal states, not another read
	m_TMP1 = m_PC + s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_time += extra;
	if((m_CCR & F_Z) || (m_CCR & (F_N|F_V)) == F_N || (m_CCR & (F_N|F_V)) == F_V)
		m_NPC = m_TMP1 & 0xffffff;
	prefetch_done();
}

void H8::jmp_r32h()
{
	fetch_time();
	m_PC += 2;
	m_PC = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::jmp_abs24e()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	internal(1);
	m_PC = ((m_IR[0] & 0xff) << 16) | m_IR[1];
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::jmp_abs8i()
{
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = read16(m_IR[0] & 0xff) << 16;
		m_TMP1 |= read16((m_IR[0] & 0xff) + 2);
		m_PC = m_TMP1;
	} else {
		m_PC = read16(m_IR[0] & 0xff);
	}
	internal(1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bsr_rel16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	internal(1);
	m_TMP2 = m_PC;
	m_PC += s16(m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = r32_r(7) - 4;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2 >> 16);
		write16(m_TMP1+2, m_TMP2);
	} else {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2);
	}
	prefetch_done();
}

void H8::jsr_r32h()
{
	fetch_time();
	m_TMP2 = m_PC;
	m_PC = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = r32_r(7) - 4;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2 >> 16);
		write16(m_TMP1+2, m_TMP2);
	} else {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2);
	}
	prefetch_done();
}

void H8::jsr_abs24e()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	internal(1);
	m_TMP2 = m_PC;
	m_PC = ((m_IR[0] & 0xff) << 16) | m_IR[1];
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = r32_r(7) - 4;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2 >> 16);
		write16(m_TMP1+2, m_TMP2);
	} else {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2);
	}
	prefetch_done();
}

void H8::jsr_abs8i()
{
	fetch_time();
	m_TMP2 = m_PC;
	if(m_mode_advanced) {
		m_TMP1 = read16(m_IR[0] & 0xff) << 16;
		m_TMP1 |= read16((m_IR[0] & 0xff) + 2);
		m_PC = m_TMP1;
	} else {
		m_PC = read16(m_IR[0] & 0xff);
	}
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_mode_advanced) {
		m_TMP1 = r32_r(7) - 4;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2 >> 16);
		write16(m_TMP1+2, m_TMP2);
	} else {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_TMP2);
	}
	prefetch_done();
}

void H8::bset_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 |= 1 << ((r8_r(m_IR[0] >> 4)) & 7);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bnot_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 ^= 1 << ((r8_r(m_IR[0] >> 4)) & 7);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bclr_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 &= ~(1 << ((r8_r(m_IR[0] >> 4)) & 7));
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::btst_r8h_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((r8_r(m_IR[0] >> 4)) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::or_w_r16h_r16l()
{
	m_TMP1 = r16_r(m_IR[0] >> 4) | r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_w_r16h_r16l()
{
	m_TMP1 = r16_r(m_IR[0] >> 4) ^ r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_w_r16h_r16l()
{
	m_TMP1 = r16_r(m_IR[0] >> 4) & r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bst_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_CCR & F_C)
		m_TMP1 |= 1 << ((m_IR[0] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[0] >> 4) & 7));
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bist_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(!(m_CCR & F_C))
		m_TMP1 |= 1 << ((m_IR[0] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[0] >> 4) & 7));
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_b_r32ih_r8l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read8(r32_r(m_IR[0] >> 4));
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_b_r8l_r32ih()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	write8(r32_r(m_IR[0] >> 4), m_TMP1);
	prefetch_done();
}

void H8::mov_w_r32ih_r16l()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read16(r32_r(m_IR[0] >> 4));
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_w_r16l_r32ih()
{
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	write16(r32_r(m_IR[0] >> 4), m_TMP1);
	prefetch_done();
}

void H8::mov_b_abs16_r8l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read8(s16(m_IR[1]));
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_b_abs32_r8l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read8((m_IR[1] << 16) | m_IR[2]);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::movfpe_abs16_r8l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	// TODO: timing
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read8(s16(m_IR[1]));
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_b_r8l_abs16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	write8(s16(m_IR[1]), m_TMP1);
	prefetch_done();
}

void H8::mov_b_r8l_abs32()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	write8((m_IR[1] << 16) | m_IR[2], m_TMP1);
	prefetch_done();
}

void H8::movtpe_r8l_abs16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	// TODO: timing
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	write8(s16(m_IR[1]), m_TMP1);
	prefetch_done();
}

void H8::mov_w_abs16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read16(s16(m_IR[1]));
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_w_abs32_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = read16((m_IR[1] << 16) | m_IR[2]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_w_r16l_abs16()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	write16(s16(m_IR[1]), m_TMP1);
	prefetch_done();
}

void H8::mov_w_r16l_abs32()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	write16((m_IR[1] << 16) | m_IR[2], m_TMP1);
	prefetch_done();
}

void H8::mov_b_r32ph_r8l()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP1 = read8(m_TMP2);
	m_TMP2 += 1;
	r32_w(m_IR[0] >> 4, m_TMP2);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_b_r8l_pr32h()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP2 -= 1;
	r32_w(m_IR[0] >> 4, m_TMP2);
	m_TMP1 = r8_r(m_IR[0]);
	set_nzv8(m_TMP1);
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::mov_w_r32ph_r16l()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP1 = read16(m_TMP2);
	m_TMP2 += 2;
	r32_w(m_IR[0] >> 4, m_TMP2);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	prefetch_done();
}

void H8::mov_w_r16l_pr32h()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	internal(1);
	m_TMP2 -= 2;
	r32_w(m_IR[0] >> 4, m_TMP2);
	m_TMP1 = r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	write16(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::mov_b_r32d16h_r8l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + s16(m_IR[1]);
	m_TMP2 = read8(m_TMP1);
	set_nzv8(m_TMP2);
	r8_w(m_IR[0], m_TMP2);
	prefetch_done();
}

void H8::mov_b_r8l_r32d16h()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + s16(m_IR[1]);
	m_TMP2 = r8_r(m_IR[0]);
	set_nzv8(m_TMP2);
	write8(m_TMP1, m_TMP2);
	prefetch_done();
}

void H8::mov_w_r32d16h_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + s16(m_IR[1]);
	m_TMP2 = read16(m_TMP1);
	set_nzv16(m_TMP2);
	r16_w(m_IR[0], m_TMP2);
	prefetch_done();
}

void H8::mov_w_r16l_r32d16h()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + s16(m_IR[1]);
	m_TMP2 = r16_r(m_IR[0]);
	set_nzv16(m_TMP2);
	write16(m_TMP1, m_TMP2);
	prefetch_done();
}

void H8::bset_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 |= 1 << ((m_IR[0] >> 4) & 7);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bnot_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 ^= 1 << ((m_IR[0] >> 4) & 7);
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bclr_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	m_TMP1 &= ~(1 << ((m_IR[0] >> 4) & 7));
	r8_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::btst_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bor_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7)))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bior_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(!(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7))))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bxor_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7)))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bixor_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(!(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7))))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::band_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(!(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7))))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::biand_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7)))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bld_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7)))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bild_imm3_r8l()
{
	m_TMP1 = r8_r(m_IR[0]);
	if(!(m_TMP1 & (1 << ((m_IR[0] >> 4) & 7))))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_b_r32d32hh_r8l()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + (m_IR[2] << 16) + m_IR[3];
	m_TMP2 = read8(m_TMP1);
	set_nzv8(m_TMP2);
	r8_w(m_IR[1], m_TMP2);
	prefetch_done();
}

void H8::mov_b_r8l_r32d32hh()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + (m_IR[2] << 16) + m_IR[3];
	m_TMP2 = r8_r(m_IR[1]);
	set_nzv8(m_TMP2);
	write8(m_TMP1, m_TMP2);
	prefetch_done();
}

void H8::mov_w_r32d32hh_r16l()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + (m_IR[2] << 16) + m_IR[3];
	m_TMP2 = read16(m_TMP1);
	set_nzv16(m_TMP2);
	r16_w(m_IR[1], m_TMP2);
	prefetch_done();
}

void H8::mov_w_r16l_r32d32hh()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_IR[3] = read16i(m_PC);
	m_PC += 2;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0] >> 4) + (m_IR[2] << 16) + m_IR[3];
	m_TMP2 = r16_r(m_IR[1]);
	set_nzv16(m_TMP2);
	write16(m_TMP1, m_TMP2);
	prefetch_done();
}

void H8::mov_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	set_nzv16(m_IR[1]);
	r16_w(m_IR[0], m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::add_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	r16_w(m_IR[0], do_add16(r16_r(m_IR[0]), m_IR[1]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	do_sub16(r16_r(m_IR[0]), m_IR[1]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::sub_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	r16_w(m_IR[0], do_sub16(r16_r(m_IR[0]), m_IR[1]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::or_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = m_IR[1] | r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = m_IR[1] ^ r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_w_imm16_r16l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = m_IR[1] & r16_r(m_IR[0]);
	set_nzv16(m_TMP1);
	r16_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = (m_IR[1] << 16) | m_IR[2];
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::add_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	r32_w(m_IR[0], do_add32(r32_r(m_IR[0]), (m_IR[1] << 16) | m_IR[2]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	do_sub32(r32_r(m_IR[0]), (m_IR[1] << 16) | m_IR[2]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::sub_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	r32_w(m_IR[0], do_sub32(r32_r(m_IR[0]), (m_IR[1] << 16) | m_IR[2]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::or_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0]) | ((m_IR[1] << 16) | m_IR[2]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0]) ^ ((m_IR[1] << 16) | m_IR[2]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_l_imm32_r32l()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_TMP1 = r32_r(m_IR[0]) & ((m_IR[1] << 16) | m_IR[2]);
	set_nzv32(m_TMP1);
	r32_w(m_IR[0], m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::eepmov_b()
{
	m_time += access_time(r32_r(5)) + access_time(r32_r(6));     // reads and writes once more than needed
	while(r8_r(4+8)) {
		m_TMP1 = read8(r32_r(5));
		write8(r32_r(6), m_TMP1);
		r32_w(5, r32_r(5)+1);
		r32_w(6, r32_r(6)+1);
		r8_w(4+8, r8_r(4+8)-1);
	}
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::eepmov_w()
{
	m_time += access_time(r32_r(5)) + access_time(r32_r(6));     // reads and writes once more than needed
	while(r16_r(4)) {
		m_TMP1 = read8(r32_r(5));
		write8(r32_r(6), m_TMP1);
		r32_w(5, r32_r(5)+1);
		r32_w(6, r32_r(6)+1);
		r16_w(4, r16_r(4)-1);
	}
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::btst_r8h_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((r8_r(m_IR[1] >> 4)) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::btst_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bor_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bior_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bxor_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bixor_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::band_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::biand_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bld_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bild_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bset_r8h_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 |= 1 << ((r8_r(m_IR[1] >> 4)) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bnot_r8h_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 ^= 1 << ((r8_r(m_IR[1] >> 4)) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bclr_r8h_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 &= ~(1 << ((r8_r(m_IR[1] >> 4)) & 7));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bst_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(m_CCR & F_C)
		m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bist_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	if(!(m_CCR & F_C))
		m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bset_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bnot_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 ^= 1 << ((m_IR[1] >> 4) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bclr_imm3_r32ihh()
{
	m_TMP2 = r32_r(m_IR[0] >> 4);
	m_TMP1 = read8(m_TMP2);
	m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::btst_r8h_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((r8_r(m_IR[1] >> 4)) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::btst_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR &= ~F_Z;
	else
		m_CCR |= F_Z;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bor_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bior_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR |= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bxor_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bixor_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR ^= F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::band_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::biand_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bld_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7)))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bild_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	if(!(m_TMP1 & (1 << ((m_IR[1] >> 4) & 7))))
		m_CCR |= F_C;
	else
		m_CCR &= ~F_C;
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::bset_r8h_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_TMP1 |= 1 << ((r8_r(m_IR[1] >> 4)) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bnot_r8h_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_TMP1 ^= 1 << ((r8_r(m_IR[1] >> 4)) & 7);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bclr_r8h_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_TMP1 &= ~(1 << ((r8_r(m_IR[1] >> 4)) & 7));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bst_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(m_CCR & F_C)
		m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bist_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	if(!(m_CCR & F_C))
		m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	else
		m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bset_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 |= 1 << ((m_IR[1] >> 4) & 7);
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bnot_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 ^= 1 << ((m_IR[1] >> 4) & 7);
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::bclr_imm3_abs8()
{
	m_TMP2 = 0xffffff00 | m_IR[0];
	m_TMP1 = read8(m_TMP2);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	m_TMP1 &= ~(1 << ((m_IR[1] >> 4) & 7));
	write8(m_TMP2, m_TMP1);
	prefetch_done();
}

void H8::add_b_imm8_r8u()
{
	r8_w(m_IR[0] >> 8, do_add8(r8_r(m_IR[0] >> 8), m_IR[0]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::addx_b_imm8_r8u()
{
	r8_w(m_IR[0] >> 8, do_addx8(r8_r(m_IR[0] >> 8), m_IR[0]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::cmp_b_imm8_r8u()
{
	do_sub8(r8_r(m_IR[0] >> 8), m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::subx_b_imm8_r8u()
{
	r8_w(m_IR[0] >> 8, do_subx8(r8_r(m_IR[0] >> 8), m_IR[0]));
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::or_b_imm8_r8u()
{
	m_TMP1 = m_IR[0] | r8_r(m_IR[0] >> 8);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0] >> 8, m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::xor_b_imm8_r8u()
{
	m_TMP1 = m_IR[0] ^ r8_r(m_IR[0] >> 8);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0] >> 8, m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::and_b_imm8_r8u()
{
	m_TMP1 = m_IR[0] & r8_r(m_IR[0] >> 8);
	set_nzv8(m_TMP1);
	r8_w(m_IR[0] >> 8, m_TMP1);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::mov_b_imm8_r8u()
{
	set_nzv8(m_IR[0]);
	r8_w(m_IR[0] >> 8, m_IR[0]);
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done();
}

void H8::state_irq()
{
	internal(1);
	m_TMP1 = r32_r(7) - 2;
	r32_w(7, m_TMP1);
	write16(m_TMP1, m_NPC);
	m_TMP1 = r32_r(7) - 2;
	r32_w(7, m_TMP1);
	write16(m_TMP1, (m_CCR << 8) | ((m_NPC >> 16) & 0xff));
	if(exr_in_stack()) {
		m_TMP1 = r32_r(7) - 2;
		r32_w(7, m_TMP1);
		write16(m_TMP1, m_EXR << 8);
	}
	if(m_mode_advanced) {
		m_IR[0] = read16i(4*m_taken_irq_vector);
		m_IR[1] = read16i(4*m_taken_irq_vector+2);
		m_PC = (m_IR[0] << 16) | m_IR[1];
	} else {
		m_PC = read16i(2*m_taken_irq_vector);
	}
	internal(3);
	fetch_time();
	irq_setup();
	update_irq_filter();
	interrupt_taken();
	m_NPC = m_PC & 0xffffff;
	fetch_time();
	m_PC += 2;
	prefetch_done_noirq();
}

void H8::dispatch_0100()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x20000 | m_IR[1];
}

void H8::dispatch_01007800()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x30000 | m_IR[2];
}

void H8::dispatch_0140()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x70000 | m_IR[1];
}

void H8::dispatch_01407800()
{
	m_IR[2] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x80000 | m_IR[2];
}

void H8::dispatch_01c0()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0xd0000 | m_IR[1];
}

void H8::dispatch_01d0()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0xe0000 | m_IR[1];
}

void H8::dispatch_01f0()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x100000 | m_IR[1];
}

void H8::dispatch_7800()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x150000 | m_IR[1];
}

void H8::dispatch_7b5c()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x160000 | m_IR[1];
}

void H8::dispatch_7bd4()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x170000 | m_IR[1];
}

void H8::dispatch_7c00()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x180000 | m_IR[1];
}

void H8::dispatch_7d00()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x190000 | m_IR[1];
}

void H8::dispatch_7e00()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x1a0000 | m_IR[1];
}

void H8::dispatch_7f00()
{
	m_IR[1] = read16i(m_PC);
	m_PC += 2;
	m_inst_state = 0x1b0000 | m_IR[1];
}

void H8::do_exec()
{
	switch(m_inst_state >> 16) {
	case 0x00: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x00: {
			switch(m_inst_state & 0xff) {
			case 0x00: nop(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x01: {
			switch(m_inst_state & 0xff) {
			case 0x00: dispatch_0100(); break;
			case 0x40: dispatch_0140(); break;
			case 0x80: sleep(); break;
			case 0xc0: dispatch_01c0(); break;
			case 0xd0: dispatch_01d0(); break;
			case 0xf0: dispatch_01f0(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x02: {
			switch(m_inst_state & 0xf0) {
			case 0x00: stc_ccr_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x03: {
			switch(m_inst_state & 0xf0) {
			case 0x00: ldc_r8l_ccr(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x04: {
			orc_imm8_ccr();
			break;
		}
		case 0x05: {
			xorc_imm8_ccr();
			break;
		}
		case 0x06: {
			andc_imm8_ccr();
			break;
		}
		case 0x07: {
			ldc_imm8_ccr();
			break;
		}
		case 0x08: {
			add_b_r8h_r8l();
			break;
		}
		case 0x09: {
			add_w_r16h_r16l();
			break;
		}
		case 0x0a: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: inc_b_one_r8l(); break;
			case 0x80: case 0x90: case 0xa0: case 0xb0: case 0xc0: case 0xd0: case 0xe0: case 0xf0: add_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x0b: {
			switch(m_inst_state & 0xf8) {
			case 0x00: adds_l_one_r32l(); break;
			case 0x50: case 0x58: inc_w_one_r16l(); break;
			case 0x70: inc_l_one_r32l(); break;
			case 0x80: adds_l_two_r32l(); break;
			case 0x90: adds_l_four_r32l(); break;
			case 0xd0: case 0xd8: inc_w_two_r16l(); break;
			case 0xf0: inc_l_two_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x0c: {
			mov_b_r8h_r8l();
			break;
		}
		case 0x0d: {
			mov_w_r16h_r16l();
			break;
		}
		case 0x0e: {
			addx_b_r8h_r8l();
			break;
		}
		case 0x0f: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: daa_b_r8l(); break;
			case 0x80: case 0x90: case 0xa0: case 0xb0: case 0xc0: case 0xd0: case 0xe0: case 0xf0: mov_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x10: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: shll_b_r8l(); break;
			case 0x10: case 0x18: shll_w_r16l(); break;
			case 0x30: shll_l_r32l(); break;
			case 0x80: case 0x88: shal_b_r8l(); break;
			case 0x90: case 0x98: shal_w_r16l(); break;
			case 0xb0: shal_l_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x11: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: shlr_b_r8l(); break;
			case 0x10: case 0x18: shlr_w_r16l(); break;
			case 0x30: shlr_l_r32l(); break;
			case 0x80: case 0x88: shar_b_r8l(); break;
			case 0x90: case 0x98: shar_w_r16l(); break;
			case 0xb0: shar_l_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x12: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: rotxl_b_r8l(); break;
			case 0x10: case 0x18: rotxl_w_r16l(); break;
			case 0x30: rotxl_l_r32l(); break;
			case 0x80: case 0x88: rotl_b_r8l(); break;
			case 0x90: case 0x98: rotl_w_r16l(); break;
			case 0xb0: rotl_l_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x13: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: rotxr_b_r8l(); break;
			case 0x10: case 0x18: rotxr_w_r16l(); break;
			case 0x30: rotxr_l_r32l(); break;
			case 0x80: case 0x88: rotr_b_r8l(); break;
			case 0x90: case 0x98: rotr_w_r16l(); break;
			case 0xb0: rotr_l_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x14: {
			or_b_r8h_r8l();
			break;
		}
		case 0x15: {
			xor_b_r8h_r8l();
			break;
		}
		case 0x16: {
			and_b_r8h_r8l();
			break;
		}
		case 0x17: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: not_b_r8l(); break;
			case 0x10: case 0x18: not_w_r16l(); break;
			case 0x30: not_l_r32l(); break;
			case 0x50: case 0x58: extu_w_r16l(); break;
			case 0x70: extu_l_r32l(); break;
			case 0x80: case 0x88: neg_b_r8l(); break;
			case 0x90: case 0x98: neg_w_r16l(); break;
			case 0xb0: neg_l_r32l(); break;
			case 0xd0: case 0xd8: exts_w_r16l(); break;
			case 0xf0: exts_l_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x18: {
			sub_b_r8h_r8l();
			break;
		}
		case 0x19: {
			sub_w_r16h_r16l();
			break;
		}
		case 0x1a: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: dec_b_one_r8l(); break;
			case 0x80: case 0x90: case 0xa0: case 0xb0: case 0xc0: case 0xd0: case 0xe0: case 0xf0: sub_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x1b: {
			switch(m_inst_state & 0xf8) {
			case 0x00: subs_l_one_r32l(); break;
			case 0x50: case 0x58: dec_w_one_r16l(); break;
			case 0x70: dec_l_one_r32l(); break;
			case 0x80: subs_l_two_r32l(); break;
			case 0x90: subs_l_four_r32l(); break;
			case 0xd0: case 0xd8: dec_w_two_r16l(); break;
			case 0xf0: dec_l_two_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x1c: {
			cmp_b_r8h_r8l();
			break;
		}
		case 0x1d: {
			cmp_w_r16h_r16l();
			break;
		}
		case 0x1e: {
			subx_b_r8h_r8l();
			break;
		}
		case 0x1f: {
			switch(m_inst_state & 0xf8) {
			case 0x00: case 0x08: das_b_r8l(); break;
			case 0x80: case 0x90: case 0xa0: case 0xb0: case 0xc0: case 0xd0: case 0xe0: case 0xf0: cmp_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c: case 0x2d: case 0x2e: case 0x2f: {
			mov_b_abs8_r8u();
			break;
		}
		case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: case 0x3a: case 0x3b: case 0x3c: case 0x3d: case 0x3e: case 0x3f: {
			mov_b_r8u_abs8();
			break;
		}
		case 0x40: {
			bt_rel8();
			break;
		}
		case 0x41: {
			bf_rel8();
			break;
		}
		case 0x42: {
			bhi_rel8();
			break;
		}
		case 0x43: {
			bls_rel8();
			break;
		}
		case 0x44: {
			bcc_rel8();
			break;
		}
		case 0x45: {
			bcs_rel8();
			break;
		}
		case 0x46: {
			bne_rel8();
			break;
		}
		case 0x47: {
			beq_rel8();
			break;
		}
		case 0x48: {
			bvc_rel8();
			break;
		}
		case 0x49: {
			bvs_rel8();
			break;
		}
		case 0x4a: {
			bpl_rel8();
			break;
		}
		case 0x4b: {
			bmi_rel8();
			break;
		}
		case 0x4c: {
			bge_rel8();
			break;
		}
		case 0x4d: {
			blt_rel8();
			break;
		}
		case 0x4e: {
			bgt_rel8();
			break;
		}
		case 0x4f: {
			ble_rel8();
			break;
		}
		case 0x50: {
			mulxu_b_r8h_r16l();
			break;
		}
		case 0x51: {
			divxu_b_r8h_r16l();
			break;
		}
		case 0x52: {
			switch(m_inst_state & 0x08) {
			case 0x00: mulxu_w_r16h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x53: {
			switch(m_inst_state & 0x08) {
			case 0x00: divxu_w_r16h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x54: {
			switch(m_inst_state & 0xff) {
			case 0x70: rts(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x55: {
			bsr_rel8();
			break;
		}
		case 0x56: {
			switch(m_inst_state & 0xff) {
			case 0x70: rte(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x57: {
			switch(m_inst_state & 0xcf) {
			case 0x00: trapa_imm2(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x58: {
			switch(m_inst_state & 0xff) {
			case 0x00: bt_rel16(); break;
			case 0x10: bf_rel16(); break;
			case 0x20: bhi_rel16(); break;
			case 0x30: bls_rel16(); break;
			case 0x40: bcc_rel16(); break;
			case 0x50: bcs_rel16(); break;
			case 0x60: bne_rel16(); break;
			case 0x70: beq_rel16(); break;
			case 0x80: bvc_rel16(); break;
			case 0x90: bvs_rel16(); break;
			case 0xa0: bpl_rel16(); break;
			case 0xb0: bmi_rel16(); break;
			case 0xc0: bge_rel16(); break;
			case 0xd0: blt_rel16(); break;
			case 0xe0: bgt_rel16(); break;
			case 0xf0: ble_rel16(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x59: {
			switch(m_inst_state & 0x8f) {
			case 0x00: jmp_r32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x5a: {
			jmp_abs24e();
			break;
		}
		case 0x5b: {
			jmp_abs8i();
			break;
		}
		case 0x5c: {
			switch(m_inst_state & 0xff) {
			case 0x00: bsr_rel16(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x5d: {
			switch(m_inst_state & 0x8f) {
			case 0x00: jsr_r32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x5e: {
			jsr_abs24e();
			break;
		}
		case 0x5f: {
			jsr_abs8i();
			break;
		}
		case 0x60: {
			bset_r8h_r8l();
			break;
		}
		case 0x61: {
			bnot_r8h_r8l();
			break;
		}
		case 0x62: {
			bclr_r8h_r8l();
			break;
		}
		case 0x63: {
			btst_r8h_r8l();
			break;
		}
		case 0x64: {
			or_w_r16h_r16l();
			break;
		}
		case 0x65: {
			xor_w_r16h_r16l();
			break;
		}
		case 0x66: {
			and_w_r16h_r16l();
			break;
		}
		case 0x67: {
			switch(m_inst_state & 0x80) {
			case 0x00: bst_imm3_r8l(); break;
			case 0x80: bist_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x68: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_b_r32ih_r8l(); break;
			case 0x80: mov_b_r8l_r32ih(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x69: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_w_r32ih_r16l(); break;
			case 0x80: mov_w_r16l_r32ih(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6a: {
			switch(m_inst_state & 0xf0) {
			case 0x00: mov_b_abs16_r8l(); break;
			case 0x20: mov_b_abs32_r8l(); break;
			case 0x40: movfpe_abs16_r8l(); break;
			case 0x80: mov_b_r8l_abs16(); break;
			case 0xa0: mov_b_r8l_abs32(); break;
			case 0xc0: movtpe_r8l_abs16(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6b: {
			switch(m_inst_state & 0xf0) {
			case 0x00: mov_w_abs16_r16l(); break;
			case 0x20: mov_w_abs32_r16l(); break;
			case 0x80: mov_w_r16l_abs16(); break;
			case 0xa0: mov_w_r16l_abs32(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6c: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_b_r32ph_r8l(); break;
			case 0x80: mov_b_r8l_pr32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6d: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_w_r32ph_r16l(); break;
			case 0x80: mov_w_r16l_pr32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6e: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_b_r32d16h_r8l(); break;
			case 0x80: mov_b_r8l_r32d16h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6f: {
			switch(m_inst_state & 0x80) {
			case 0x00: mov_w_r32d16h_r16l(); break;
			case 0x80: mov_w_r16l_r32d16h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x70: {
			switch(m_inst_state & 0x80) {
			case 0x00: bset_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x71: {
			switch(m_inst_state & 0x80) {
			case 0x00: bnot_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x72: {
			switch(m_inst_state & 0x80) {
			case 0x00: bclr_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x73: {
			switch(m_inst_state & 0x80) {
			case 0x00: btst_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x74: {
			switch(m_inst_state & 0x80) {
			case 0x00: bor_imm3_r8l(); break;
			case 0x80: bior_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x75: {
			switch(m_inst_state & 0x80) {
			case 0x00: bxor_imm3_r8l(); break;
			case 0x80: bixor_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x76: {
			switch(m_inst_state & 0x80) {
			case 0x00: band_imm3_r8l(); break;
			case 0x80: biand_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x77: {
			switch(m_inst_state & 0x80) {
			case 0x00: bld_imm3_r8l(); break;
			case 0x80: bild_imm3_r8l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x78: {
			switch(m_inst_state & 0x8f) {
			case 0x00: dispatch_7800(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x79: {
			switch(m_inst_state & 0xf0) {
			case 0x00: mov_w_imm16_r16l(); break;
			case 0x10: add_w_imm16_r16l(); break;
			case 0x20: cmp_w_imm16_r16l(); break;
			case 0x30: sub_w_imm16_r16l(); break;
			case 0x40: or_w_imm16_r16l(); break;
			case 0x50: xor_w_imm16_r16l(); break;
			case 0x60: and_w_imm16_r16l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x7a: {
			switch(m_inst_state & 0xf8) {
			case 0x00: mov_l_imm32_r32l(); break;
			case 0x10: add_l_imm32_r32l(); break;
			case 0x20: cmp_l_imm32_r32l(); break;
			case 0x30: sub_l_imm32_r32l(); break;
			case 0x40: or_l_imm32_r32l(); break;
			case 0x50: xor_l_imm32_r32l(); break;
			case 0x60: and_l_imm32_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x7b: {
			switch(m_inst_state & 0xff) {
			case 0x5c: dispatch_7b5c(); break;
			case 0xd4: dispatch_7bd4(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x7c: {
			switch(m_inst_state & 0x8f) {
			case 0x00: dispatch_7c00(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x7d: {
			switch(m_inst_state & 0x8f) {
			case 0x00: dispatch_7d00(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x7e: {
			dispatch_7e00();
			break;
		}
		case 0x7f: {
			dispatch_7f00();
			break;
		}
		case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85: case 0x86: case 0x87: case 0x88: case 0x89: case 0x8a: case 0x8b: case 0x8c: case 0x8d: case 0x8e: case 0x8f: {
			add_b_imm8_r8u();
			break;
		}
		case 0x90: case 0x91: case 0x92: case 0x93: case 0x94: case 0x95: case 0x96: case 0x97: case 0x98: case 0x99: case 0x9a: case 0x9b: case 0x9c: case 0x9d: case 0x9e: case 0x9f: {
			addx_b_imm8_r8u();
			break;
		}
		case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: case 0xa5: case 0xa6: case 0xa7: case 0xa8: case 0xa9: case 0xaa: case 0xab: case 0xac: case 0xad: case 0xae: case 0xaf: {
			cmp_b_imm8_r8u();
			break;
		}
		case 0xb0: case 0xb1: case 0xb2: case 0xb3: case 0xb4: case 0xb5: case 0xb6: case 0xb7: case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbc: case 0xbd: case 0xbe: case 0xbf: {
			subx_b_imm8_r8u();
			break;
		}
		case 0xc0: case 0xc1: case 0xc2: case 0xc3: case 0xc4: case 0xc5: case 0xc6: case 0xc7: case 0xc8: case 0xc9: case 0xca: case 0xcb: case 0xcc: case 0xcd: case 0xce: case 0xcf: {
			or_b_imm8_r8u();
			break;
		}
		case 0xd0: case 0xd1: case 0xd2: case 0xd3: case 0xd4: case 0xd5: case 0xd6: case 0xd7: case 0xd8: case 0xd9: case 0xda: case 0xdb: case 0xdc: case 0xdd: case 0xde: case 0xdf: {
			xor_b_imm8_r8u();
			break;
		}
		case 0xe0: case 0xe1: case 0xe2: case 0xe3: case 0xe4: case 0xe5: case 0xe6: case 0xe7: case 0xe8: case 0xe9: case 0xea: case 0xeb: case 0xec: case 0xed: case 0xee: case 0xef: {
			and_b_imm8_r8u();
			break;
		}
		case 0xf0: case 0xf1: case 0xf2: case 0xf3: case 0xf4: case 0xf5: case 0xf6: case 0xf7: case 0xf8: case 0xf9: case 0xfa: case 0xfb: case 0xfc: case 0xfd: case 0xfe: case 0xff: {
			mov_b_imm8_r8u();
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x01: {
		switch(m_inst_state & 0xffff) {
		case 0x01: state_irq(); break;
		}
		break;
	}
	case 0x02: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x69: {
			switch(m_inst_state & 0x88) {
			case 0x00: mov_l_r32ih_r32l(); break;
			case 0x80: mov_l_r32l_r32ih(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6b: {
			switch(m_inst_state & 0xf8) {
			case 0x00: mov_l_abs16_r32l(); break;
			case 0x20: mov_l_abs32_r32l(); break;
			case 0x80: mov_l_r32l_abs16(); break;
			case 0xa0: mov_l_r32l_abs32(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6d: {
			switch(m_inst_state & 0x88) {
			case 0x00: mov_l_r32ph_r32l(); break;
			case 0x80: mov_l_r32l_pr32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6f: {
			switch(m_inst_state & 0x88) {
			case 0x00: mov_l_r32d16h_r32l(); break;
			case 0x80: mov_l_r32l_r32d16h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x78: {
			switch(m_inst_state & 0x0f) {
			case 0x00: dispatch_01007800(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x03: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x6b: {
			switch(m_inst_state & 0xf8) {
			case 0x20: mov_l_r32d32hh_r32l(); break;
			case 0xa0: mov_l_r32l_r32d32hh(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x07: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x69: {
			switch(m_inst_state & 0x8f) {
			case 0x00: ldc_w_r32ih_ccr(); break;
			case 0x80: stc_w_ccr_r32ih(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6b: {
			switch(m_inst_state & 0xff) {
			case 0x00: ldc_w_abs16_ccr(); break;
			case 0x20: ldc_w_abs32_ccr(); break;
			case 0x80: stc_w_ccr_abs16(); break;
			case 0xa0: stc_w_ccr_abs32(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6d: {
			switch(m_inst_state & 0x8f) {
			case 0x00: ldc_w_r32ph_ccr(); break;
			case 0x80: stc_w_ccr_pr32h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6f: {
			switch(m_inst_state & 0x8f) {
			case 0x00: ldc_w_r32d16h_ccr(); break;
			case 0x80: stc_w_ccr_r32d16h(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x78: {
			switch(m_inst_state & 0x0f) {
			case 0x00: dispatch_01407800(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x08: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x6b: {
			switch(m_inst_state & 0xff) {
			case 0x20: ldc_w_r32d32hh_ccr(); break;
			case 0xa0: stc_w_ccr_r32d32hh(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x0d: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x50: {
			mulxs_b_r8h_r16l();
			break;
		}
		case 0x52: {
			switch(m_inst_state & 0x08) {
			case 0x00: mulxs_w_r16h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x0e: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x51: {
			divxs_b_r8h_r16l();
			break;
		}
		case 0x53: {
			switch(m_inst_state & 0x08) {
			case 0x00: divxs_w_r16h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x10: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x64: {
			switch(m_inst_state & 0x88) {
			case 0x00: or_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x65: {
			switch(m_inst_state & 0x88) {
			case 0x00: xor_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x66: {
			switch(m_inst_state & 0x88) {
			case 0x00: and_l_r32h_r32l(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x15: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x6a: {
			switch(m_inst_state & 0xf0) {
			case 0x20: mov_b_r32d32hh_r8l(); break;
			case 0xa0: mov_b_r8l_r32d32hh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x6b: {
			switch(m_inst_state & 0xf0) {
			case 0x20: mov_w_r32d32hh_r16l(); break;
			case 0xa0: mov_w_r16l_r32d32hh(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x16: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x59: {
			switch(m_inst_state & 0xff) {
			case 0x8f: eepmov_b(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x17: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x59: {
			switch(m_inst_state & 0xff) {
			case 0x8f: eepmov_w(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x18: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x63: {
			switch(m_inst_state & 0x0f) {
			case 0x00: btst_r8h_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x73: {
			switch(m_inst_state & 0x8f) {
			case 0x00: btst_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x74: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bor_imm3_r32ihh(); break;
			case 0x80: bior_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x75: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bxor_imm3_r32ihh(); break;
			case 0x80: bixor_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x76: {
			switch(m_inst_state & 0x8f) {
			case 0x00: band_imm3_r32ihh(); break;
			case 0x80: biand_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x77: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bld_imm3_r32ihh(); break;
			case 0x80: bild_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x19: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x60: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bset_r8h_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x61: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bnot_r8h_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x62: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bclr_r8h_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x67: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bst_imm3_r32ihh(); break;
			case 0x80: bist_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x70: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bset_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x71: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bnot_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x72: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bclr_imm3_r32ihh(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x1a: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x63: {
			switch(m_inst_state & 0x0f) {
			case 0x00: btst_r8h_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x73: {
			switch(m_inst_state & 0x8f) {
			case 0x00: btst_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x74: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bor_imm3_abs8(); break;
			case 0x80: bior_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x75: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bxor_imm3_abs8(); break;
			case 0x80: bixor_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x76: {
			switch(m_inst_state & 0x8f) {
			case 0x00: band_imm3_abs8(); break;
			case 0x80: biand_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x77: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bld_imm3_abs8(); break;
			case 0x80: bild_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	case 0x1b: {
		switch((m_inst_state >> 8) & 0xff) {
		case 0x60: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bset_r8h_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x61: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bnot_r8h_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x62: {
			switch(m_inst_state & 0x0f) {
			case 0x00: bclr_r8h_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x67: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bst_imm3_abs8(); break;
			case 0x80: bist_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x70: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bset_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x71: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bnot_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		case 0x72: {
			switch(m_inst_state & 0x8f) {
			case 0x00: bclr_imm3_abs8(); break;
			default: illegal(); break;
			}
			break;
		}
		default: illegal(); break;
		}
		break;
	}
	}
}
