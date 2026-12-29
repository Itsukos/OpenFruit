// license:BSD-3-Clause
// copyright-holders:Juergen Buchmueller, Andrei I. Holub
// Made by tools/import_z80.py from MAME, see third_party/mame. Do not edit.
#define HAS_LDAIR_QUIRK  0


/****************************************************************************
 * The Z80 registers. halt is set to 1 when the CPU is halted, the refresh
 * register is calculated as follows: refresh = (r & 127) | (r2 & 128)
 ****************************************************************************/
#define CF      0x01
#define NF      0x02
#define PF      0x04
#define VF      PF
#define HF      0x10
#define YXF     0x28
#define ZF      0x40
#define SF      0x80

#define INT_IRQ 0x01
#define NMI_IRQ 0x02

#define PRVPC   m_prvpc.w     // previous program counter
#define PC      m_pc.w

#define SP      m_sp.w

#define Q       m_f.q
#define QT      m_f.qtemp
#define I       m_i
#define R       m_r
#define R2      m_r2

#define AF      m_af.w
#define A       m_af.b.h
#define F       m_af.b.l

#define BC      m_bc.w
#define B       m_bc.b.h
#define C       m_bc.b.l

#define DE      m_de.w
#define D       m_de.b.h
#define E       m_de.b.l

#define HL      m_hl.w
#define H       m_hl.b.h
#define L       m_hl.b.l

#define IX      m_ix.w
#define HX      m_ix.b.h
#define LX      m_ix.b.l

#define IY      m_iy.w
#define HY      m_iy.b.h
#define LY      m_iy.b.l

#define WZ      m_wz.w
#define WZ_H    m_wz.b.h
#define WZ_L    m_wz.b.l


#define TDAT    m_shared_data.w   // 16bit input(if use as second parameter) or output in steps.
#define TDAT2   m_shared_data2.w
#define TDAT_H  m_shared_data.b.h
#define TDAT_L  m_shared_data.b.l
#define TDAT8   m_shared_data.b.l // Typically represents values from D0..8 pins. 8bit input or output in steps.

inline void Z80::execute(u32 m_ref)
{
process:
	switch (u8(m_ref >> 16)) // prefix
	{
	case 0x00:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
		}
			return;
		case 0x01:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			BC = TDAT;
		}
			return;
		case 0x02:
		{
			TDAT8 = A;
			data_write(BC, TDAT8); m_icount -= m_mreq_cycles;
			WZ_L = (BC + 1) & 0xFF;
			WZ_H = A;
		}
			return;
		case 0x03:
		{
			m_icount -= 1;
			m_icount -= 1;
			BC++;
		}
			return;
		case 0x04:
		{
			inc(B);
		}
			return;
		case 0x05:
		{
			dec(B);
		}
			return;
		case 0x06:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			B = TDAT8;
		}
			return;
		case 0x07:
		{
			rlca();
		}
			return;
		case 0x08:
		{
			F = get_f();
			swap(m_af, m_af2);
			set_f(F);
		}
			return;
		case 0x09:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL +  BC;
			WZ = HL + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^  BC) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x0a:
		{
			TDAT8 = data_read(BC); m_icount -= m_mreq_cycles;
			A = TDAT8;
			WZ = BC+1;
		}
			return;
		case 0x0b:
		{
			m_icount -= 1;
			m_icount -= 1;
			BC--;
		}
			return;
		case 0x0c:
		{
			inc(C);
		}
			return;
		case 0x0d:
		{
			dec(C);
		}
			return;
		case 0x0e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			C = TDAT8;
		}
			return;
		case 0x0f:
		{
			rrca();
		}
			return;
		case 0x10:
		{
			m_icount -= 1;
			if (--B) {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
			} else {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			}
		}
			return;
		case 0x11:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			DE = TDAT;
		}
			return;
		case 0x12:
		{
			TDAT8 = A;
			data_write(DE, TDAT8); m_icount -= m_mreq_cycles;
			WZ_L = (DE + 1) & 0xFF;
			WZ_H = A;
		}
			return;
		case 0x13:
		{
			m_icount -= 1;
			m_icount -= 1;
			DE++;
		}
			return;
		case 0x14:
		{
			inc(D);
		}
			return;
		case 0x15:
		{
			dec(D);
		}
			return;
		case 0x16:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			D = TDAT8;
		}
			return;
		case 0x17:
		{
			rla();
		}
			return;
		case 0x18:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
		}
			return;
		case 0x19:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL +  DE;
			WZ = HL + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^  DE) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x1a:
		{
			TDAT8 = data_read(DE); m_icount -= m_mreq_cycles;
			A = TDAT8;
			WZ = DE + 1;
		}
			return;
		case 0x1b:
		{
			m_icount -= 1;
			m_icount -= 1;
			DE--;
		}
			return;
		case 0x1c:
		{
			inc(E);
		}
			return;
		case 0x1d:
		{
			dec(E);
		}
			return;
		case 0x1e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			E = TDAT8;
		}
			return;
		case 0x1f:
		{
			rra();
		}
			return;
		case 0x20:
		{
			if (!m_f.z()) {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
			} else {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			}
		}
			return;
		case 0x21:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			HL = TDAT;
		}
			return;
		case 0x22:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = HL;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x23:
		{
			m_icount -= 1;
			m_icount -= 1;
			HL++;
		}
			return;
		case 0x24:
		{
			inc(H);
		}
			return;
		case 0x25:
		{
			dec(H);
		}
			return;
		case 0x26:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			H = TDAT8;
		}
			return;
		case 0x27:
		{
			daa();
		}
			return;
		case 0x28:
		{
			if (m_f.z()) {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
			} else {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			}
		}
			return;
		case 0x29:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL +  HL;
			WZ = HL + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^  HL) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x2a:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			HL = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x2b:
		{
			m_icount -= 1;
			m_icount -= 1;
			HL--;
		}
			return;
		case 0x2c:
		{
			inc(L);
		}
			return;
		case 0x2d:
		{
			dec(L);
		}
			return;
		case 0x2e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			L = TDAT8;
		}
			return;
		case 0x2f:
		{
			A ^= 0xff;
			{
				// keep SZPC
				m_f.yx_val = A;
				m_f.h_val = HF;
				m_f.n = 1;
			}
		}
			return;
		case 0x30:
		{
			if (!m_f.c) {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
			} else {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			}
		}
			return;
		case 0x31:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			SP = TDAT;
		}
			return;
		case 0x32:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
			WZ_L = (m_ea + 1) & 0xFF;
			WZ_H = A;
		}
			return;
		case 0x33:
		{
			m_icount -= 1;
			m_icount -= 1;
			SP++;
		}
			return;
		case 0x34:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			inc(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x35:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			dec(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x36:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x37:
		{
			{
			QT = 0;
			// keep SZP
			m_f.yx_val = (m_f.yx_val & Q) | A;
			m_f.h_val = m_f.n = 0;
			m_f.c = 1;
			}
		}
			return;
		case 0x38:
		{
			if (m_f.c) {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			PC += (s8)TDAT8;
			WZ = PC;
			} else {
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			}
		}
			return;
		case 0x39:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL +  SP;
			WZ = HL + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^  SP) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x3a:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			A = TDAT8;
			WZ = m_ea + 1;
		}
			return;
		case 0x3b:
		{
			m_icount -= 1;
			m_icount -= 1;
			SP--;
		}
			return;
		case 0x3c:
		{
			inc(A);
		}
			return;
		case 0x3d:
		{
			dec(A);
		}
			return;
		case 0x3e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			A = TDAT8;
		}
			return;
		case 0x3f:
		{
			{
			QT = 0;
			// keep SZP
			m_f.yx_val = (m_f.yx_val & Q) | A;
			m_f.h_val = m_f.c << 4;
			m_f.n = 0;
			m_f.c = !m_f.c;
			}
		}
			return;
		case 0x40:
		{
		}
			return;
		case 0x41:
		{
			B = C;
		}
			return;
		case 0x42:
		{
			B = D;
		}
			return;
		case 0x43:
		{
			B = E;
		}
			return;
		case 0x44:
		{
			B = H;
		}
			return;
		case 0x45:
		{
			B = L;
		}
			return;
		case 0x46:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			B = TDAT8;
		}
			return;
		case 0x47:
		{
			B = A;
		}
			return;
		case 0x48:
		{
			C = B;
		}
			return;
		case 0x49:
		{
		}
			return;
		case 0x4a:
		{
			C = D;
		}
			return;
		case 0x4b:
		{
			C = E;
		}
			return;
		case 0x4c:
		{
			C = H;
		}
			return;
		case 0x4d:
		{
			C = L;
		}
			return;
		case 0x4e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			C = TDAT8;
		}
			return;
		case 0x4f:
		{
			C = A;
		}
			return;
		case 0x50:
		{
			D = B;
		}
			return;
		case 0x51:
		{
			D = C;
		}
			return;
		case 0x52:
		{
		}
			return;
		case 0x53:
		{
			D = E;
		}
			return;
		case 0x54:
		{
			D = H;
		}
			return;
		case 0x55:
		{
			D = L;
		}
			return;
		case 0x56:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			D = TDAT8;
		}
			return;
		case 0x57:
		{
			D = A;
		}
			return;
		case 0x58:
		{
			E = B;
		}
			return;
		case 0x59:
		{
			E = C;
		}
			return;
		case 0x5a:
		{
			E = D;
		}
			return;
		case 0x5b:
		{
		}
			return;
		case 0x5c:
		{
			E = H;
		}
			return;
		case 0x5d:
		{
			E = L;
		}
			return;
		case 0x5e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			E = TDAT8;
		}
			return;
		case 0x5f:
		{
			E = A;
		}
			return;
		case 0x60:
		{
			H = B;
		}
			return;
		case 0x61:
		{
			H = C;
		}
			return;
		case 0x62:
		{
			H = D;
		}
			return;
		case 0x63:
		{
			H = E;
		}
			return;
		case 0x64:
		{
		}
			return;
		case 0x65:
		{
			H = L;
		}
			return;
		case 0x66:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			H = TDAT8;
		}
			return;
		case 0x67:
		{
			H = A;
		}
			return;
		case 0x68:
		{
			L = B;
		}
			return;
		case 0x69:
		{
			L = C;
		}
			return;
		case 0x6a:
		{
			L = D;
		}
			return;
		case 0x6b:
		{
			L = E;
		}
			return;
		case 0x6c:
		{
			L = H;
		}
			return;
		case 0x6d:
		{
		}
			return;
		case 0x6e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			L = TDAT8;
		}
			return;
		case 0x6f:
		{
			L = A;
		}
			return;
		case 0x70:
		{
			TDAT = B;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x71:
		{
			TDAT = C;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x72:
		{
			TDAT = D;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x73:
		{
			TDAT = E;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x74:
		{
			TDAT = H;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x75:
		{
			TDAT = L;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x76:
		{
			halt();
		}
			return;
		case 0x77:
		{
			TDAT = A;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x78:
		{
			A = B;
		}
			return;
		case 0x79:
		{
			A = C;
		}
			return;
		case 0x7a:
		{
			A = D;
		}
			return;
		case 0x7b:
		{
			A = E;
		}
			return;
		case 0x7c:
		{
			A = H;
		}
			return;
		case 0x7d:
		{
			A = L;
		}
			return;
		case 0x7e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			A = TDAT8;
		}
			return;
		case 0x7f:
		{
		}
			return;
		case 0x80:
		{
			add_a(B);
		}
			return;
		case 0x81:
		{
			add_a(C);
		}
			return;
		case 0x82:
		{
			add_a(D);
		}
			return;
		case 0x83:
		{
			add_a(E);
		}
			return;
		case 0x84:
		{
			add_a(H);
		}
			return;
		case 0x85:
		{
			add_a(L);
		}
			return;
		case 0x86:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			add_a(TDAT8);
		}
			return;
		case 0x87:
		{
			add_a(A);
		}
			return;
		case 0x88:
		{
			adc_a(B);
		}
			return;
		case 0x89:
		{
			adc_a(C);
		}
			return;
		case 0x8a:
		{
			adc_a(D);
		}
			return;
		case 0x8b:
		{
			adc_a(E);
		}
			return;
		case 0x8c:
		{
			adc_a(H);
		}
			return;
		case 0x8d:
		{
			adc_a(L);
		}
			return;
		case 0x8e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			adc_a(TDAT8);
		}
			return;
		case 0x8f:
		{
			adc_a(A);
		}
			return;
		case 0x90:
		{
			sub_a(B);
		}
			return;
		case 0x91:
		{
			sub_a(C);
		}
			return;
		case 0x92:
		{
			sub_a(D);
		}
			return;
		case 0x93:
		{
			sub_a(E);
		}
			return;
		case 0x94:
		{
			sub_a(H);
		}
			return;
		case 0x95:
		{
			sub_a(L);
		}
			return;
		case 0x96:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			sub_a(TDAT8);
		}
			return;
		case 0x97:
		{
			sub_a(A);
		}
			return;
		case 0x98:
		{
			sbc_a(B);
		}
			return;
		case 0x99:
		{
			sbc_a(C);
		}
			return;
		case 0x9a:
		{
			sbc_a(D);
		}
			return;
		case 0x9b:
		{
			sbc_a(E);
		}
			return;
		case 0x9c:
		{
			sbc_a(H);
		}
			return;
		case 0x9d:
		{
			sbc_a(L);
		}
			return;
		case 0x9e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			sbc_a(TDAT8);
		}
			return;
		case 0x9f:
		{
			sbc_a(A);
		}
			return;
		case 0xa0:
		{
			and_a(B);
		}
			return;
		case 0xa1:
		{
			and_a(C);
		}
			return;
		case 0xa2:
		{
			and_a(D);
		}
			return;
		case 0xa3:
		{
			and_a(E);
		}
			return;
		case 0xa4:
		{
			and_a(H);
		}
			return;
		case 0xa5:
		{
			and_a(L);
		}
			return;
		case 0xa6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			and_a(TDAT8);
		}
			return;
		case 0xa7:
		{
			and_a(A);
		}
			return;
		case 0xa8:
		{
			xor_a(B);
		}
			return;
		case 0xa9:
		{
			xor_a(C);
		}
			return;
		case 0xaa:
		{
			xor_a(D);
		}
			return;
		case 0xab:
		{
			xor_a(E);
		}
			return;
		case 0xac:
		{
			xor_a(H);
		}
			return;
		case 0xad:
		{
			xor_a(L);
		}
			return;
		case 0xae:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			xor_a(TDAT8);
		}
			return;
		case 0xaf:
		{
			xor_a(A);
		}
			return;
		case 0xb0:
		{
			or_a(B);
		}
			return;
		case 0xb1:
		{
			or_a(C);
		}
			return;
		case 0xb2:
		{
			or_a(D);
		}
			return;
		case 0xb3:
		{
			or_a(E);
		}
			return;
		case 0xb4:
		{
			or_a(H);
		}
			return;
		case 0xb5:
		{
			or_a(L);
		}
			return;
		case 0xb6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			or_a(TDAT8);
		}
			return;
		case 0xb7:
		{
			or_a(A);
		}
			return;
		case 0xb8:
		{
			cp(B);
		}
			return;
		case 0xb9:
		{
			cp(C);
		}
			return;
		case 0xba:
		{
			cp(D);
		}
			return;
		case 0xbb:
		{
			cp(E);
		}
			return;
		case 0xbc:
		{
			cp(H);
		}
			return;
		case 0xbd:
		{
			cp(L);
		}
			return;
		case 0xbe:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			cp(TDAT8);
		}
			return;
		case 0xbf:
		{
			cp(A);
		}
			return;
		case 0xc0:
		{
			m_icount -= 1;
			if (!m_f.z()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xc1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			BC = TDAT;
		}
			return;
		case 0xc2:
		{
			if (!m_f.z()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xc3:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
			WZ = PC;
		}
			return;
		case 0xc4:
		{
			if (!m_f.z()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xc5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, BC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, BC); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			add_a(TDAT8);
		}
			return;
		case 0xc7:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x00;
			WZ = PC;
		}
			return;
		case 0xc8:
		{
			m_icount -= 1;
			if (m_f.z()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xc9:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
		}
			return;
		case 0xca:
		{
			if (m_f.z()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xcb:
		{
			TDAT8 = opcode_read(); m_icount -= m_m1_cycles;
			PC++;
			R++;
			Q = QT;
			QT = YXF;
			m_ref = (0xcb << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xcc:
		{
			if (m_f.z()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xcd:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
		}
			return;
		case 0xce:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			adc_a(TDAT8);
		}
			return;
		case 0xcf:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x08;
			WZ = PC;
		}
			return;
		case 0xd0:
		{
			m_icount -= 1;
			if (!m_f.c) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xd1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			DE = TDAT;
		}
			return;
		case 0xd2:
		{
			if (!m_f.c) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xd3:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT2 = TDAT8 | (A << 8);
			TDAT = A;
			m_io.write_interruptible(TDAT2, TDAT8); m_icount -= m_iorq_cycles;
			WZ_L = ((TDAT2 & 0xff) + 1) & 0xff;
			WZ_H = A;
		}
			return;
		case 0xd4:
		{
			if (!m_f.c) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xd5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, DE >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, DE); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			sub_a(TDAT8);
		}
			return;
		case 0xd7:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x10;
			WZ = PC;
		}
			return;
		case 0xd8:
		{
			m_icount -= 1;
			if (m_f.c) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xd9:
		{
			exx();
		}
			return;
		case 0xda:
		{
			if (m_f.c) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xdb:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT2 = TDAT8 | (A << 8);
			TDAT8 = m_io.read_interruptible(TDAT2); m_icount -= m_iorq_cycles;
			A = TDAT8;
			WZ = TDAT2 + 1;
		}
			return;
		case 0xdc:
		{
			if (m_f.c) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xdd:
		{
			TDAT8 = opcode_read(); m_icount -= m_m1_cycles;
			PC++;
			R++;
			Q = QT;
			QT = YXF;
			m_ref = (0xdd << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xde:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			sbc_a(TDAT8);
		}
			return;
		case 0xdf:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x18;
			WZ = PC;
		}
			return;
		case 0xe0:
		{
			m_icount -= 1;
			if (!m_f.pv()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xe1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			HL = TDAT;
		}
			return;
		case 0xe2:
		{
			if (!m_f.pv()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xe3:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			m_icount -= 1;
			SP--;
			stack_write(SP, HL >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, HL); m_icount -= m_mreq_cycles;
			HL = TDAT;
			m_icount -= 1;
			m_icount -= 1;
			WZ = TDAT;
		}
			return;
		case 0xe4:
		{
			if (!m_f.pv()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xe5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, HL >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, HL); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			and_a(TDAT8);
		}
			return;
		case 0xe7:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x20;
			WZ = PC;
		}
			return;
		case 0xe8:
		{
			m_icount -= 1;
			if (m_f.pv()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xe9:
		{
			PC = HL;
		}
			return;
		case 0xea:
		{
			if (m_f.pv()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xeb:
		{
			swap(DE, HL);
		}
			return;
		case 0xec:
		{
			if (m_f.pv()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xed:
		{
			TDAT8 = opcode_read(); m_icount -= m_m1_cycles;
			PC++;
			R++;
			Q = QT;
			QT = YXF;
			m_ref = (0xed << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xee:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			xor_a(TDAT8);
		}
			return;
		case 0xef:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x28;
			WZ = PC;
		}
			return;
		case 0xf0:
		{
			m_icount -= 1;
			if (!m_f.s()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xf1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			A = TDAT_H;
			set_f(TDAT_L);
		}
			return;
		case 0xf2:
		{
			if (!m_f.s()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xf3:
		{
			m_iff1 = m_iff2 = 0;
		}
			return;
		case 0xf4:
		{
			if (!m_f.s()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xf5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, A); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, get_f()); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			or_a(TDAT8);
		}
			return;
		case 0xf7:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x30;
			WZ = PC;
		}
			return;
		case 0xf8:
		{
			m_icount -= 1;
			if (m_f.s()) {
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
				PC = TDAT;
				WZ = PC;
			}
		}
			return;
		case 0xf9:
		{
			m_icount -= 1;
			m_icount -= 1;
			SP = HL;
		}
			return;
		case 0xfa:
		{
			if (m_f.s()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			PC = TDAT;
				WZ = PC;
			} else {
				// implicit do PC += 2
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xfb:
		{
			ei();
		}
			return;
		case 0xfc:
		{
			if (m_f.s()) {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			m_icount -= 1;
			WZ = m_ea;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = m_ea;
			} else {
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			WZ = TDAT;
			}
		}
			return;
		case 0xfd:
		{
			TDAT8 = opcode_read(); m_icount -= m_m1_cycles;
			PC++;
			R++;
			Q = QT;
			QT = YXF;
			m_ref = (0xfd << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xfe:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			cp(TDAT8);
		}
			return;
		case 0xff:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, PC); m_icount -= m_mreq_cycles;
			PC = 0x38;
			WZ = PC;
		}
			return;
		}
		return;
	case 0xcb:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
			B = rlc(B);
		}
			return;
		case 0x01:
		{
			C = rlc(C);
		}
			return;
		case 0x02:
		{
			D = rlc(D);
		}
			return;
		case 0x03:
		{
			E = rlc(E);
		}
			return;
		case 0x04:
		{
			H = rlc(H);
		}
			return;
		case 0x05:
		{
			L = rlc(L);
		}
			return;
		case 0x06:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rlc(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x07:
		{
			A = rlc(A);
		}
			return;
		case 0x08:
		{
			B = rrc(B);
		}
			return;
		case 0x09:
		{
			C = rrc(C);
		}
			return;
		case 0x0a:
		{
			D = rrc(D);
		}
			return;
		case 0x0b:
		{
			E = rrc(E);
		}
			return;
		case 0x0c:
		{
			H = rrc(H);
		}
			return;
		case 0x0d:
		{
			L = rrc(L);
		}
			return;
		case 0x0e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rrc(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0f:
		{
			A = rrc(A);
		}
			return;
		case 0x10:
		{
			B = rl(B);
		}
			return;
		case 0x11:
		{
			C = rl(C);
		}
			return;
		case 0x12:
		{
			D = rl(D);
		}
			return;
		case 0x13:
		{
			E = rl(E);
		}
			return;
		case 0x14:
		{
			H = rl(H);
		}
			return;
		case 0x15:
		{
			L = rl(L);
		}
			return;
		case 0x16:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rl(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x17:
		{
			A = rl(A);
		}
			return;
		case 0x18:
		{
			B = rr(B);
		}
			return;
		case 0x19:
		{
			C = rr(C);
		}
			return;
		case 0x1a:
		{
			D = rr(D);
		}
			return;
		case 0x1b:
		{
			E = rr(E);
		}
			return;
		case 0x1c:
		{
			H = rr(H);
		}
			return;
		case 0x1d:
		{
			L = rr(L);
		}
			return;
		case 0x1e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rr(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1f:
		{
			A = rr(A);
		}
			return;
		case 0x20:
		{
			B = sla(B);
		}
			return;
		case 0x21:
		{
			C = sla(C);
		}
			return;
		case 0x22:
		{
			D = sla(D);
		}
			return;
		case 0x23:
		{
			E = sla(E);
		}
			return;
		case 0x24:
		{
			H = sla(H);
		}
			return;
		case 0x25:
		{
			L = sla(L);
		}
			return;
		case 0x26:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sla(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x27:
		{
			A = sla(A);
		}
			return;
		case 0x28:
		{
			B = sra(B);
		}
			return;
		case 0x29:
		{
			C = sra(C);
		}
			return;
		case 0x2a:
		{
			D = sra(D);
		}
			return;
		case 0x2b:
		{
			E = sra(E);
		}
			return;
		case 0x2c:
		{
			H = sra(H);
		}
			return;
		case 0x2d:
		{
			L = sra(L);
		}
			return;
		case 0x2e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sra(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2f:
		{
			A = sra(A);
		}
			return;
		case 0x30:
		{
			B = sll(B);
		}
			return;
		case 0x31:
		{
			C = sll(C);
		}
			return;
		case 0x32:
		{
			D = sll(D);
		}
			return;
		case 0x33:
		{
			E = sll(E);
		}
			return;
		case 0x34:
		{
			H = sll(H);
		}
			return;
		case 0x35:
		{
			L = sll(L);
		}
			return;
		case 0x36:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sll(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x37:
		{
			A = sll(A);
		}
			return;
		case 0x38:
		{
			B = srl(B);
		}
			return;
		case 0x39:
		{
			C = srl(C);
		}
			return;
		case 0x3a:
		{
			D = srl(D);
		}
			return;
		case 0x3b:
		{
			E = srl(E);
		}
			return;
		case 0x3c:
		{
			H = srl(H);
		}
			return;
		case 0x3d:
		{
			L = srl(L);
		}
			return;
		case 0x3e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = srl(TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3f:
		{
			A = srl(A);
		}
			return;
		case 0x40:
		{
			bit(0, B);
		}
			return;
		case 0x41:
		{
			bit(0, C);
		}
			return;
		case 0x42:
		{
			bit(0, D);
		}
			return;
		case 0x43:
		{
			bit(0, E);
		}
			return;
		case 0x44:
		{
			bit(0, H);
		}
			return;
		case 0x45:
		{
			bit(0, L);
		}
			return;
		case 0x46:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(0, TDAT8);
		}
			return;
		case 0x47:
		{
			bit(0, A);
		}
			return;
		case 0x48:
		{
			bit(1, B);
		}
			return;
		case 0x49:
		{
			bit(1, C);
		}
			return;
		case 0x4a:
		{
			bit(1, D);
		}
			return;
		case 0x4b:
		{
			bit(1, E);
		}
			return;
		case 0x4c:
		{
			bit(1, H);
		}
			return;
		case 0x4d:
		{
			bit(1, L);
		}
			return;
		case 0x4e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(1, TDAT8);
		}
			return;
		case 0x4f:
		{
			bit(1, A);
		}
			return;
		case 0x50:
		{
			bit(2, B);
		}
			return;
		case 0x51:
		{
			bit(2, C);
		}
			return;
		case 0x52:
		{
			bit(2, D);
		}
			return;
		case 0x53:
		{
			bit(2, E);
		}
			return;
		case 0x54:
		{
			bit(2, H);
		}
			return;
		case 0x55:
		{
			bit(2, L);
		}
			return;
		case 0x56:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(2, TDAT8);
		}
			return;
		case 0x57:
		{
			bit(2, A);
		}
			return;
		case 0x58:
		{
			bit(3, B);
		}
			return;
		case 0x59:
		{
			bit(3, C);
		}
			return;
		case 0x5a:
		{
			bit(3, D);
		}
			return;
		case 0x5b:
		{
			bit(3, E);
		}
			return;
		case 0x5c:
		{
			bit(3, H);
		}
			return;
		case 0x5d:
		{
			bit(3, L);
		}
			return;
		case 0x5e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(3, TDAT8);
		}
			return;
		case 0x5f:
		{
			bit(3, A);
		}
			return;
		case 0x60:
		{
			bit(4, B);
		}
			return;
		case 0x61:
		{
			bit(4, C);
		}
			return;
		case 0x62:
		{
			bit(4, D);
		}
			return;
		case 0x63:
		{
			bit(4, E);
		}
			return;
		case 0x64:
		{
			bit(4, H);
		}
			return;
		case 0x65:
		{
			bit(4, L);
		}
			return;
		case 0x66:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(4, TDAT8);
		}
			return;
		case 0x67:
		{
			bit(4, A);
		}
			return;
		case 0x68:
		{
			bit(5, B);
		}
			return;
		case 0x69:
		{
			bit(5, C);
		}
			return;
		case 0x6a:
		{
			bit(5, D);
		}
			return;
		case 0x6b:
		{
			bit(5, E);
		}
			return;
		case 0x6c:
		{
			bit(5, H);
		}
			return;
		case 0x6d:
		{
			bit(5, L);
		}
			return;
		case 0x6e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(5, TDAT8);
		}
			return;
		case 0x6f:
		{
			bit(5, A);
		}
			return;
		case 0x70:
		{
			bit(6, B);
		}
			return;
		case 0x71:
		{
			bit(6, C);
		}
			return;
		case 0x72:
		{
			bit(6, D);
		}
			return;
		case 0x73:
		{
			bit(6, E);
		}
			return;
		case 0x74:
		{
			bit(6, H);
		}
			return;
		case 0x75:
		{
			bit(6, L);
		}
			return;
		case 0x76:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(6, TDAT8);
		}
			return;
		case 0x77:
		{
			bit(6, A);
		}
			return;
		case 0x78:
		{
			bit(7, B);
		}
			return;
		case 0x79:
		{
			bit(7, C);
		}
			return;
		case 0x7a:
		{
			bit(7, D);
		}
			return;
		case 0x7b:
		{
			bit(7, E);
		}
			return;
		case 0x7c:
		{
			bit(7, H);
		}
			return;
		case 0x7d:
		{
			bit(7, L);
		}
			return;
		case 0x7e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_hl(7, TDAT8);
		}
			return;
		case 0x7f:
		{
			bit(7, A);
		}
			return;
		case 0x80:
		{
			B = res(0, B);
		}
			return;
		case 0x81:
		{
			C = res(0, C);
		}
			return;
		case 0x82:
		{
			D = res(0, D);
		}
			return;
		case 0x83:
		{
			E = res(0, E);
		}
			return;
		case 0x84:
		{
			H = res(0, H);
		}
			return;
		case 0x85:
		{
			L = res(0, L);
		}
			return;
		case 0x86:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(0, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x87:
		{
			A = res(0, A);
		}
			return;
		case 0x88:
		{
			B = res(1, B);
		}
			return;
		case 0x89:
		{
			C = res(1, C);
		}
			return;
		case 0x8a:
		{
			D = res(1, D);
		}
			return;
		case 0x8b:
		{
			E = res(1, E);
		}
			return;
		case 0x8c:
		{
			H = res(1, H);
		}
			return;
		case 0x8d:
		{
			L = res(1, L);
		}
			return;
		case 0x8e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(1, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8f:
		{
			A = res(1, A);
		}
			return;
		case 0x90:
		{
			B = res(2, B);
		}
			return;
		case 0x91:
		{
			C = res(2, C);
		}
			return;
		case 0x92:
		{
			D = res(2, D);
		}
			return;
		case 0x93:
		{
			E = res(2, E);
		}
			return;
		case 0x94:
		{
			H = res(2, H);
		}
			return;
		case 0x95:
		{
			L = res(2, L);
		}
			return;
		case 0x96:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(2, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x97:
		{
			A = res(2, A);
		}
			return;
		case 0x98:
		{
			B = res(3, B);
		}
			return;
		case 0x99:
		{
			C = res(3, C);
		}
			return;
		case 0x9a:
		{
			D = res(3, D);
		}
			return;
		case 0x9b:
		{
			E = res(3, E);
		}
			return;
		case 0x9c:
		{
			H = res(3, H);
		}
			return;
		case 0x9d:
		{
			L = res(3, L);
		}
			return;
		case 0x9e:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(3, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9f:
		{
			A = res(3, A);
		}
			return;
		case 0xa0:
		{
			B = res(4, B);
		}
			return;
		case 0xa1:
		{
			C = res(4, C);
		}
			return;
		case 0xa2:
		{
			D = res(4, D);
		}
			return;
		case 0xa3:
		{
			E = res(4, E);
		}
			return;
		case 0xa4:
		{
			H = res(4, H);
		}
			return;
		case 0xa5:
		{
			L = res(4, L);
		}
			return;
		case 0xa6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(4, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa7:
		{
			A = res(4, A);
		}
			return;
		case 0xa8:
		{
			B = res(5, B);
		}
			return;
		case 0xa9:
		{
			C = res(5, C);
		}
			return;
		case 0xaa:
		{
			D = res(5, D);
		}
			return;
		case 0xab:
		{
			E = res(5, E);
		}
			return;
		case 0xac:
		{
			H = res(5, H);
		}
			return;
		case 0xad:
		{
			L = res(5, L);
		}
			return;
		case 0xae:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(5, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xaf:
		{
			A = res(5, A);
		}
			return;
		case 0xb0:
		{
			B = res(6, B);
		}
			return;
		case 0xb1:
		{
			C = res(6, C);
		}
			return;
		case 0xb2:
		{
			D = res(6, D);
		}
			return;
		case 0xb3:
		{
			E = res(6, E);
		}
			return;
		case 0xb4:
		{
			H = res(6, H);
		}
			return;
		case 0xb5:
		{
			L = res(6, L);
		}
			return;
		case 0xb6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(6, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb7:
		{
			A = res(6, A);
		}
			return;
		case 0xb8:
		{
			B = res(7, B);
		}
			return;
		case 0xb9:
		{
			C = res(7, C);
		}
			return;
		case 0xba:
		{
			D = res(7, D);
		}
			return;
		case 0xbb:
		{
			E = res(7, E);
		}
			return;
		case 0xbc:
		{
			H = res(7, H);
		}
			return;
		case 0xbd:
		{
			L = res(7, L);
		}
			return;
		case 0xbe:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(7, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbf:
		{
			A = res(7, A);
		}
			return;
		case 0xc0:
		{
			B = set(0, B);
		}
			return;
		case 0xc1:
		{
			C = set(0, C);
		}
			return;
		case 0xc2:
		{
			D = set(0, D);
		}
			return;
		case 0xc3:
		{
			E = set(0, E);
		}
			return;
		case 0xc4:
		{
			H = set(0, H);
		}
			return;
		case 0xc5:
		{
			L = set(0, L);
		}
			return;
		case 0xc6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(0, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc7:
		{
			A = set(0, A);
		}
			return;
		case 0xc8:
		{
			B = set(1, B);
		}
			return;
		case 0xc9:
		{
			C = set(1, C);
		}
			return;
		case 0xca:
		{
			D = set(1, D);
		}
			return;
		case 0xcb:
		{
			E = set(1, E);
		}
			return;
		case 0xcc:
		{
			H = set(1, H);
		}
			return;
		case 0xcd:
		{
			L = set(1, L);
		}
			return;
		case 0xce:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(1, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xcf:
		{
			A = set(1, A);
		}
			return;
		case 0xd0:
		{
			B = set(2, B);
		}
			return;
		case 0xd1:
		{
			C = set(2, C);
		}
			return;
		case 0xd2:
		{
			D = set(2, D);
		}
			return;
		case 0xd3:
		{
			E = set(2, E);
		}
			return;
		case 0xd4:
		{
			H = set(2, H);
		}
			return;
		case 0xd5:
		{
			L = set(2, L);
		}
			return;
		case 0xd6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(2, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd7:
		{
			A = set(2, A);
		}
			return;
		case 0xd8:
		{
			B = set(3, B);
		}
			return;
		case 0xd9:
		{
			C = set(3, C);
		}
			return;
		case 0xda:
		{
			D = set(3, D);
		}
			return;
		case 0xdb:
		{
			E = set(3, E);
		}
			return;
		case 0xdc:
		{
			H = set(3, H);
		}
			return;
		case 0xdd:
		{
			L = set(3, L);
		}
			return;
		case 0xde:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(3, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xdf:
		{
			A = set(3, A);
		}
			return;
		case 0xe0:
		{
			B = set(4, B);
		}
			return;
		case 0xe1:
		{
			C = set(4, C);
		}
			return;
		case 0xe2:
		{
			D = set(4, D);
		}
			return;
		case 0xe3:
		{
			E = set(4, E);
		}
			return;
		case 0xe4:
		{
			H = set(4, H);
		}
			return;
		case 0xe5:
		{
			L = set(4, L);
		}
			return;
		case 0xe6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(4, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe7:
		{
			A = set(4, A);
		}
			return;
		case 0xe8:
		{
			B = set(5, B);
		}
			return;
		case 0xe9:
		{
			C = set(5, C);
		}
			return;
		case 0xea:
		{
			D = set(5, D);
		}
			return;
		case 0xeb:
		{
			E = set(5, E);
		}
			return;
		case 0xec:
		{
			H = set(5, H);
		}
			return;
		case 0xed:
		{
			L = set(5, L);
		}
			return;
		case 0xee:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(5, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xef:
		{
			A = set(5, A);
		}
			return;
		case 0xf0:
		{
			B = set(6, B);
		}
			return;
		case 0xf1:
		{
			C = set(6, C);
		}
			return;
		case 0xf2:
		{
			D = set(6, D);
		}
			return;
		case 0xf3:
		{
			E = set(6, E);
		}
			return;
		case 0xf4:
		{
			H = set(6, H);
		}
			return;
		case 0xf5:
		{
			L = set(6, L);
		}
			return;
		case 0xf6:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(6, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf7:
		{
			A = set(6, A);
		}
			return;
		case 0xf8:
		{
			B = set(7, B);
		}
			return;
		case 0xf9:
		{
			C = set(7, C);
		}
			return;
		case 0xfa:
		{
			D = set(7, D);
		}
			return;
		case 0xfb:
		{
			E = set(7, E);
		}
			return;
		case 0xfc:
		{
			H = set(7, H);
		}
			return;
		case 0xfd:
		{
			L = set(7, L);
		}
			return;
		case 0xfe:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(7, TDAT8);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xff:
		{
			A = set(7, A);
		}
			return;
		}
		return;
	case 0xdd:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
			illegal_1();
			m_ref = 0x000000;
			goto process;
		}
			return;
		case 0x01:
		{
			illegal_1();
			m_ref = 0x000100;
			goto process;
		}
			return;
		case 0x02:
		{
			illegal_1();
			m_ref = 0x000200;
			goto process;
		}
			return;
		case 0x03:
		{
			illegal_1();
			m_ref = 0x000300;
			goto process;
		}
			return;
		case 0x04:
		{
			illegal_1();
			m_ref = 0x000400;
			goto process;
		}
			return;
		case 0x05:
		{
			illegal_1();
			m_ref = 0x000500;
			goto process;
		}
			return;
		case 0x06:
		{
			illegal_1();
			m_ref = 0x000600;
			goto process;
		}
			return;
		case 0x07:
		{
			illegal_1();
			m_ref = 0x000700;
			goto process;
		}
			return;
		case 0x08:
		{
			illegal_1();
			m_ref = 0x000800;
			goto process;
		}
			return;
		case 0x09:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IX +  BC;
			WZ = IX + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IX ^ res ^  BC) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IX = (u16)res;
			}
		}
			return;
		case 0x0a:
		{
			illegal_1();
			m_ref = 0x000a00;
			goto process;
		}
			return;
		case 0x0b:
		{
			illegal_1();
			m_ref = 0x000b00;
			goto process;
		}
			return;
		case 0x0c:
		{
			illegal_1();
			m_ref = 0x000c00;
			goto process;
		}
			return;
		case 0x0d:
		{
			illegal_1();
			m_ref = 0x000d00;
			goto process;
		}
			return;
		case 0x0e:
		{
			illegal_1();
			m_ref = 0x000e00;
			goto process;
		}
			return;
		case 0x0f:
		{
			illegal_1();
			m_ref = 0x000f00;
			goto process;
		}
			return;
		case 0x10:
		{
			illegal_1();
			m_ref = 0x001000;
			goto process;
		}
			return;
		case 0x11:
		{
			illegal_1();
			m_ref = 0x001100;
			goto process;
		}
			return;
		case 0x12:
		{
			illegal_1();
			m_ref = 0x001200;
			goto process;
		}
			return;
		case 0x13:
		{
			illegal_1();
			m_ref = 0x001300;
			goto process;
		}
			return;
		case 0x14:
		{
			illegal_1();
			m_ref = 0x001400;
			goto process;
		}
			return;
		case 0x15:
		{
			illegal_1();
			m_ref = 0x001500;
			goto process;
		}
			return;
		case 0x16:
		{
			illegal_1();
			m_ref = 0x001600;
			goto process;
		}
			return;
		case 0x17:
		{
			illegal_1();
			m_ref = 0x001700;
			goto process;
		}
			return;
		case 0x18:
		{
			illegal_1();
			m_ref = 0x001800;
			goto process;
		}
			return;
		case 0x19:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IX +  DE;
			WZ = IX + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IX ^ res ^  DE) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IX = (u16)res;
			}
		}
			return;
		case 0x1a:
		{
			illegal_1();
			m_ref = 0x001a00;
			goto process;
		}
			return;
		case 0x1b:
		{
			illegal_1();
			m_ref = 0x001b00;
			goto process;
		}
			return;
		case 0x1c:
		{
			illegal_1();
			m_ref = 0x001c00;
			goto process;
		}
			return;
		case 0x1d:
		{
			illegal_1();
			m_ref = 0x001d00;
			goto process;
		}
			return;
		case 0x1e:
		{
			illegal_1();
			m_ref = 0x001e00;
			goto process;
		}
			return;
		case 0x1f:
		{
			illegal_1();
			m_ref = 0x001f00;
			goto process;
		}
			return;
		case 0x20:
		{
			illegal_1();
			m_ref = 0x002000;
			goto process;
		}
			return;
		case 0x21:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			IX = TDAT;
		}
			return;
		case 0x22:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = IX;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x23:
		{
			m_icount -= 1;
			m_icount -= 1;
			IX++;
		}
			return;
		case 0x24:
		{
			inc(HX);
		}
			return;
		case 0x25:
		{
			dec(HX);
		}
			return;
		case 0x26:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			HX = TDAT8;
		}
			return;
		case 0x27:
		{
			illegal_1();
			m_ref = 0x002700;
			goto process;
		}
			return;
		case 0x28:
		{
			illegal_1();
			m_ref = 0x002800;
			goto process;
		}
			return;
		case 0x29:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IX +  IX;
			WZ = IX + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IX ^ res ^  IX) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IX = (u16)res;
			}
		}
			return;
		case 0x2a:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			IX = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x2b:
		{
			m_icount -= 1;
			m_icount -= 1;
			IX--;
		}
			return;
		case 0x2c:
		{
			inc(LX);
		}
			return;
		case 0x2d:
		{
			dec(LX);
		}
			return;
		case 0x2e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			LX = TDAT8;
		}
			return;
		case 0x2f:
		{
			illegal_1();
			m_ref = 0x002f00;
			goto process;
		}
			return;
		case 0x30:
		{
			illegal_1();
			m_ref = 0x003000;
			goto process;
		}
			return;
		case 0x31:
		{
			illegal_1();
			m_ref = 0x003100;
			goto process;
		}
			return;
		case 0x32:
		{
			illegal_1();
			m_ref = 0x003200;
			goto process;
		}
			return;
		case 0x33:
		{
			illegal_1();
			m_ref = 0x003300;
			goto process;
		}
			return;
		case 0x34:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			inc(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x35:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			dec(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x36:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x37:
		{
			illegal_1();
			m_ref = 0x003700;
			goto process;
		}
			return;
		case 0x38:
		{
			illegal_1();
			m_ref = 0x003800;
			goto process;
		}
			return;
		case 0x39:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IX +  SP;
			WZ = IX + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IX ^ res ^  SP) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IX = (u16)res;
			}
		}
			return;
		case 0x3a:
		{
			illegal_1();
			m_ref = 0x003a00;
			goto process;
		}
			return;
		case 0x3b:
		{
			illegal_1();
			m_ref = 0x003b00;
			goto process;
		}
			return;
		case 0x3c:
		{
			illegal_1();
			m_ref = 0x003c00;
			goto process;
		}
			return;
		case 0x3d:
		{
			illegal_1();
			m_ref = 0x003d00;
			goto process;
		}
			return;
		case 0x3e:
		{
			illegal_1();
			m_ref = 0x003e00;
			goto process;
		}
			return;
		case 0x3f:
		{
			illegal_1();
			m_ref = 0x003f00;
			goto process;
		}
			return;
		case 0x40:
		{
			illegal_1();
			m_ref = 0x004000;
			goto process;
		}
			return;
		case 0x41:
		{
			illegal_1();
			m_ref = 0x004100;
			goto process;
		}
			return;
		case 0x42:
		{
			illegal_1();
			m_ref = 0x004200;
			goto process;
		}
			return;
		case 0x43:
		{
			illegal_1();
			m_ref = 0x004300;
			goto process;
		}
			return;
		case 0x44:
		{
			B = HX;
		}
			return;
		case 0x45:
		{
			B = LX;
		}
			return;
		case 0x46:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			B = TDAT8;
		}
			return;
		case 0x47:
		{
			illegal_1();
			m_ref = 0x004700;
			goto process;
		}
			return;
		case 0x48:
		{
			illegal_1();
			m_ref = 0x004800;
			goto process;
		}
			return;
		case 0x49:
		{
			illegal_1();
			m_ref = 0x004900;
			goto process;
		}
			return;
		case 0x4a:
		{
			illegal_1();
			m_ref = 0x004a00;
			goto process;
		}
			return;
		case 0x4b:
		{
			illegal_1();
			m_ref = 0x004b00;
			goto process;
		}
			return;
		case 0x4c:
		{
			C = HX;
		}
			return;
		case 0x4d:
		{
			C = LX;
		}
			return;
		case 0x4e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			C = TDAT8;
		}
			return;
		case 0x4f:
		{
			illegal_1();
			m_ref = 0x004f00;
			goto process;
		}
			return;
		case 0x50:
		{
			illegal_1();
			m_ref = 0x005000;
			goto process;
		}
			return;
		case 0x51:
		{
			illegal_1();
			m_ref = 0x005100;
			goto process;
		}
			return;
		case 0x52:
		{
			illegal_1();
			m_ref = 0x005200;
			goto process;
		}
			return;
		case 0x53:
		{
			illegal_1();
			m_ref = 0x005300;
			goto process;
		}
			return;
		case 0x54:
		{
			D = HX;
		}
			return;
		case 0x55:
		{
			D = LX;
		}
			return;
		case 0x56:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			D = TDAT8;
		}
			return;
		case 0x57:
		{
			illegal_1();
			m_ref = 0x005700;
			goto process;
		}
			return;
		case 0x58:
		{
			illegal_1();
			m_ref = 0x005800;
			goto process;
		}
			return;
		case 0x59:
		{
			illegal_1();
			m_ref = 0x005900;
			goto process;
		}
			return;
		case 0x5a:
		{
			illegal_1();
			m_ref = 0x005a00;
			goto process;
		}
			return;
		case 0x5b:
		{
			illegal_1();
			m_ref = 0x005b00;
			goto process;
		}
			return;
		case 0x5c:
		{
			E = HX;
		}
			return;
		case 0x5d:
		{
			E = LX;
		}
			return;
		case 0x5e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			E = TDAT8;
		}
			return;
		case 0x5f:
		{
			illegal_1();
			m_ref = 0x005f00;
			goto process;
		}
			return;
		case 0x60:
		{
			HX = B;
		}
			return;
		case 0x61:
		{
			HX = C;
		}
			return;
		case 0x62:
		{
			HX = D;
		}
			return;
		case 0x63:
		{
			HX = E;
		}
			return;
		case 0x64:
		{
		}
			return;
		case 0x65:
		{
			HX = LX;
		}
			return;
		case 0x66:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			H = TDAT8;
		}
			return;
		case 0x67:
		{
			HX = A;
		}
			return;
		case 0x68:
		{
			LX = B;
		}
			return;
		case 0x69:
		{
			LX = C;
		}
			return;
		case 0x6a:
		{
			LX = D;
		}
			return;
		case 0x6b:
		{
			LX = E;
		}
			return;
		case 0x6c:
		{
			LX = HX;
		}
			return;
		case 0x6d:
		{
		}
			return;
		case 0x6e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			L = TDAT8;
		}
			return;
		case 0x6f:
		{
			LX = A;
		}
			return;
		case 0x70:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x71:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x72:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x73:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x74:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x75:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x76:
		{
			illegal_1();
			m_ref = 0x007600;
			goto process;
		}
			return;
		case 0x77:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x78:
		{
			illegal_1();
			m_ref = 0x007800;
			goto process;
		}
			return;
		case 0x79:
		{
			illegal_1();
			m_ref = 0x007900;
			goto process;
		}
			return;
		case 0x7a:
		{
			illegal_1();
			m_ref = 0x007a00;
			goto process;
		}
			return;
		case 0x7b:
		{
			illegal_1();
			m_ref = 0x007b00;
			goto process;
		}
			return;
		case 0x7c:
		{
			A = HX;
		}
			return;
		case 0x7d:
		{
			A = LX;
		}
			return;
		case 0x7e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			A = TDAT8;
		}
			return;
		case 0x7f:
		{
			illegal_1();
			m_ref = 0x007f00;
			goto process;
		}
			return;
		case 0x80:
		{
			illegal_1();
			m_ref = 0x008000;
			goto process;
		}
			return;
		case 0x81:
		{
			illegal_1();
			m_ref = 0x008100;
			goto process;
		}
			return;
		case 0x82:
		{
			illegal_1();
			m_ref = 0x008200;
			goto process;
		}
			return;
		case 0x83:
		{
			illegal_1();
			m_ref = 0x008300;
			goto process;
		}
			return;
		case 0x84:
		{
			add_a(HX);
		}
			return;
		case 0x85:
		{
			add_a(LX);
		}
			return;
		case 0x86:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			add_a(TDAT8);
		}
			return;
		case 0x87:
		{
			illegal_1();
			m_ref = 0x008700;
			goto process;
		}
			return;
		case 0x88:
		{
			illegal_1();
			m_ref = 0x008800;
			goto process;
		}
			return;
		case 0x89:
		{
			illegal_1();
			m_ref = 0x008900;
			goto process;
		}
			return;
		case 0x8a:
		{
			illegal_1();
			m_ref = 0x008a00;
			goto process;
		}
			return;
		case 0x8b:
		{
			illegal_1();
			m_ref = 0x008b00;
			goto process;
		}
			return;
		case 0x8c:
		{
			adc_a(HX);
		}
			return;
		case 0x8d:
		{
			adc_a(LX);
		}
			return;
		case 0x8e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			adc_a(TDAT8);
		}
			return;
		case 0x8f:
		{
			illegal_1();
			m_ref = 0x008f00;
			goto process;
		}
			return;
		case 0x90:
		{
			illegal_1();
			m_ref = 0x009000;
			goto process;
		}
			return;
		case 0x91:
		{
			illegal_1();
			m_ref = 0x009100;
			goto process;
		}
			return;
		case 0x92:
		{
			illegal_1();
			m_ref = 0x009200;
			goto process;
		}
			return;
		case 0x93:
		{
			illegal_1();
			m_ref = 0x009300;
			goto process;
		}
			return;
		case 0x94:
		{
			sub_a(HX);
		}
			return;
		case 0x95:
		{
			sub_a(LX);
		}
			return;
		case 0x96:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			sub_a(TDAT8);
		}
			return;
		case 0x97:
		{
			illegal_1();
			m_ref = 0x009700;
			goto process;
		}
			return;
		case 0x98:
		{
			illegal_1();
			m_ref = 0x009800;
			goto process;
		}
			return;
		case 0x99:
		{
			illegal_1();
			m_ref = 0x009900;
			goto process;
		}
			return;
		case 0x9a:
		{
			illegal_1();
			m_ref = 0x009a00;
			goto process;
		}
			return;
		case 0x9b:
		{
			illegal_1();
			m_ref = 0x009b00;
			goto process;
		}
			return;
		case 0x9c:
		{
			sbc_a(HX);
		}
			return;
		case 0x9d:
		{
			sbc_a(LX);
		}
			return;
		case 0x9e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			sbc_a(TDAT8);
		}
			return;
		case 0x9f:
		{
			illegal_1();
			m_ref = 0x009f00;
			goto process;
		}
			return;
		case 0xa0:
		{
			illegal_1();
			m_ref = 0x00a000;
			goto process;
		}
			return;
		case 0xa1:
		{
			illegal_1();
			m_ref = 0x00a100;
			goto process;
		}
			return;
		case 0xa2:
		{
			illegal_1();
			m_ref = 0x00a200;
			goto process;
		}
			return;
		case 0xa3:
		{
			illegal_1();
			m_ref = 0x00a300;
			goto process;
		}
			return;
		case 0xa4:
		{
			and_a(HX);
		}
			return;
		case 0xa5:
		{
			and_a(LX);
		}
			return;
		case 0xa6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			and_a(TDAT8);
		}
			return;
		case 0xa7:
		{
			illegal_1();
			m_ref = 0x00a700;
			goto process;
		}
			return;
		case 0xa8:
		{
			illegal_1();
			m_ref = 0x00a800;
			goto process;
		}
			return;
		case 0xa9:
		{
			illegal_1();
			m_ref = 0x00a900;
			goto process;
		}
			return;
		case 0xaa:
		{
			illegal_1();
			m_ref = 0x00aa00;
			goto process;
		}
			return;
		case 0xab:
		{
			illegal_1();
			m_ref = 0x00ab00;
			goto process;
		}
			return;
		case 0xac:
		{
			xor_a(HX);
		}
			return;
		case 0xad:
		{
			xor_a(LX);
		}
			return;
		case 0xae:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			xor_a(TDAT8);
		}
			return;
		case 0xaf:
		{
			illegal_1();
			m_ref = 0x00af00;
			goto process;
		}
			return;
		case 0xb0:
		{
			illegal_1();
			m_ref = 0x00b000;
			goto process;
		}
			return;
		case 0xb1:
		{
			illegal_1();
			m_ref = 0x00b100;
			goto process;
		}
			return;
		case 0xb2:
		{
			illegal_1();
			m_ref = 0x00b200;
			goto process;
		}
			return;
		case 0xb3:
		{
			illegal_1();
			m_ref = 0x00b300;
			goto process;
		}
			return;
		case 0xb4:
		{
			or_a(HX);
		}
			return;
		case 0xb5:
		{
			or_a(LX);
		}
			return;
		case 0xb6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			or_a(TDAT8);
		}
			return;
		case 0xb7:
		{
			illegal_1();
			m_ref = 0x00b700;
			goto process;
		}
			return;
		case 0xb8:
		{
			illegal_1();
			m_ref = 0x00b800;
			goto process;
		}
			return;
		case 0xb9:
		{
			illegal_1();
			m_ref = 0x00b900;
			goto process;
		}
			return;
		case 0xba:
		{
			illegal_1();
			m_ref = 0x00ba00;
			goto process;
		}
			return;
		case 0xbb:
		{
			illegal_1();
			m_ref = 0x00bb00;
			goto process;
		}
			return;
		case 0xbc:
		{
			cp(HX);
		}
			return;
		case 0xbd:
		{
			cp(LX);
		}
			return;
		case 0xbe:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			cp(TDAT8);
		}
			return;
		case 0xbf:
		{
			illegal_1();
			m_ref = 0x00bf00;
			goto process;
		}
			return;
		case 0xc0:
		{
			illegal_1();
			m_ref = 0x00c000;
			goto process;
		}
			return;
		case 0xc1:
		{
			illegal_1();
			m_ref = 0x00c100;
			goto process;
		}
			return;
		case 0xc2:
		{
			illegal_1();
			m_ref = 0x00c200;
			goto process;
		}
			return;
		case 0xc3:
		{
			illegal_1();
			m_ref = 0x00c300;
			goto process;
		}
			return;
		case 0xc4:
		{
			illegal_1();
			m_ref = 0x00c400;
			goto process;
		}
			return;
		case 0xc5:
		{
			illegal_1();
			m_ref = 0x00c500;
			goto process;
		}
			return;
		case 0xc6:
		{
			illegal_1();
			m_ref = 0x00c600;
			goto process;
		}
			return;
		case 0xc7:
		{
			illegal_1();
			m_ref = 0x00c700;
			goto process;
		}
			return;
		case 0xc8:
		{
			illegal_1();
			m_ref = 0x00c800;
			goto process;
		}
			return;
		case 0xc9:
		{
			illegal_1();
			m_ref = 0x00c900;
			goto process;
		}
			return;
		case 0xca:
		{
			illegal_1();
			m_ref = 0x00ca00;
			goto process;
		}
			return;
		case 0xcb:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IX + (s8)TDAT8);
			WZ = m_ea;
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_ref = (0xfe << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xcc:
		{
			illegal_1();
			m_ref = 0x00cc00;
			goto process;
		}
			return;
		case 0xcd:
		{
			illegal_1();
			m_ref = 0x00cd00;
			goto process;
		}
			return;
		case 0xce:
		{
			illegal_1();
			m_ref = 0x00ce00;
			goto process;
		}
			return;
		case 0xcf:
		{
			illegal_1();
			m_ref = 0x00cf00;
			goto process;
		}
			return;
		case 0xd0:
		{
			illegal_1();
			m_ref = 0x00d000;
			goto process;
		}
			return;
		case 0xd1:
		{
			illegal_1();
			m_ref = 0x00d100;
			goto process;
		}
			return;
		case 0xd2:
		{
			illegal_1();
			m_ref = 0x00d200;
			goto process;
		}
			return;
		case 0xd3:
		{
			illegal_1();
			m_ref = 0x00d300;
			goto process;
		}
			return;
		case 0xd4:
		{
			illegal_1();
			m_ref = 0x00d400;
			goto process;
		}
			return;
		case 0xd5:
		{
			illegal_1();
			m_ref = 0x00d500;
			goto process;
		}
			return;
		case 0xd6:
		{
			illegal_1();
			m_ref = 0x00d600;
			goto process;
		}
			return;
		case 0xd7:
		{
			illegal_1();
			m_ref = 0x00d700;
			goto process;
		}
			return;
		case 0xd8:
		{
			illegal_1();
			m_ref = 0x00d800;
			goto process;
		}
			return;
		case 0xd9:
		{
			illegal_1();
			m_ref = 0x00d900;
			goto process;
		}
			return;
		case 0xda:
		{
			illegal_1();
			m_ref = 0x00da00;
			goto process;
		}
			return;
		case 0xdb:
		{
			illegal_1();
			m_ref = 0x00db00;
			goto process;
		}
			return;
		case 0xdc:
		{
			illegal_1();
			m_ref = 0x00dc00;
			goto process;
		}
			return;
		case 0xdd:
		{
			illegal_1();
			m_ref = 0x00dd00;
			goto process;
		}
			return;
		case 0xde:
		{
			illegal_1();
			m_ref = 0x00de00;
			goto process;
		}
			return;
		case 0xdf:
		{
			illegal_1();
			m_ref = 0x00df00;
			goto process;
		}
			return;
		case 0xe0:
		{
			illegal_1();
			m_ref = 0x00e000;
			goto process;
		}
			return;
		case 0xe1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			IX = TDAT;
		}
			return;
		case 0xe2:
		{
			illegal_1();
			m_ref = 0x00e200;
			goto process;
		}
			return;
		case 0xe3:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			m_icount -= 1;
			SP--;
			stack_write(SP, IX >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, IX); m_icount -= m_mreq_cycles;
			IX = TDAT;
			m_icount -= 1;
			m_icount -= 1;
			WZ = TDAT;
		}
			return;
		case 0xe4:
		{
			illegal_1();
			m_ref = 0x00e400;
			goto process;
		}
			return;
		case 0xe5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, IX >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, IX); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe6:
		{
			illegal_1();
			m_ref = 0x00e600;
			goto process;
		}
			return;
		case 0xe7:
		{
			illegal_1();
			m_ref = 0x00e700;
			goto process;
		}
			return;
		case 0xe8:
		{
			illegal_1();
			m_ref = 0x00e800;
			goto process;
		}
			return;
		case 0xe9:
		{
			PC = IX;
		}
			return;
		case 0xea:
		{
			illegal_1();
			m_ref = 0x00ea00;
			goto process;
		}
			return;
		case 0xeb:
		{
			illegal_1();
			m_ref = 0x00eb00;
			goto process;
		}
			return;
		case 0xec:
		{
			illegal_1();
			m_ref = 0x00ec00;
			goto process;
		}
			return;
		case 0xed:
		{
			illegal_1();
			m_ref = 0x00ed00;
			goto process;
		}
			return;
		case 0xee:
		{
			illegal_1();
			m_ref = 0x00ee00;
			goto process;
		}
			return;
		case 0xef:
		{
			illegal_1();
			m_ref = 0x00ef00;
			goto process;
		}
			return;
		case 0xf0:
		{
			illegal_1();
			m_ref = 0x00f000;
			goto process;
		}
			return;
		case 0xf1:
		{
			illegal_1();
			m_ref = 0x00f100;
			goto process;
		}
			return;
		case 0xf2:
		{
			illegal_1();
			m_ref = 0x00f200;
			goto process;
		}
			return;
		case 0xf3:
		{
			illegal_1();
			m_ref = 0x00f300;
			goto process;
		}
			return;
		case 0xf4:
		{
			illegal_1();
			m_ref = 0x00f400;
			goto process;
		}
			return;
		case 0xf5:
		{
			illegal_1();
			m_ref = 0x00f500;
			goto process;
		}
			return;
		case 0xf6:
		{
			illegal_1();
			m_ref = 0x00f600;
			goto process;
		}
			return;
		case 0xf7:
		{
			illegal_1();
			m_ref = 0x00f700;
			goto process;
		}
			return;
		case 0xf8:
		{
			illegal_1();
			m_ref = 0x00f800;
			goto process;
		}
			return;
		case 0xf9:
		{
			m_icount -= 1;
			m_icount -= 1;
			SP = IX;
		}
			return;
		case 0xfa:
		{
			illegal_1();
			m_ref = 0x00fa00;
			goto process;
		}
			return;
		case 0xfb:
		{
			illegal_1();
			m_ref = 0x00fb00;
			goto process;
		}
			return;
		case 0xfc:
		{
			illegal_1();
			m_ref = 0x00fc00;
			goto process;
		}
			return;
		case 0xfd:
		{
			illegal_1();
			m_ref = 0x00fd00;
			goto process;
		}
			return;
		case 0xfe:
		{
			illegal_1();
			m_ref = 0x00fe00;
			goto process;
		}
			return;
		case 0xff:
		{
			illegal_1();
			m_ref = 0x00ff00;
			goto process;
		}
			return;
		}
		return;
	case 0xed:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
			illegal_2();
		}
			return;
		case 0x01:
		{
			illegal_2();
		}
			return;
		case 0x02:
		{
			illegal_2();
		}
			return;
		case 0x03:
		{
			illegal_2();
		}
			return;
		case 0x04:
		{
			illegal_2();
		}
			return;
		case 0x05:
		{
			illegal_2();
		}
			return;
		case 0x06:
		{
			illegal_2();
		}
			return;
		case 0x07:
		{
			illegal_2();
		}
			return;
		case 0x08:
		{
			illegal_2();
		}
			return;
		case 0x09:
		{
			illegal_2();
		}
			return;
		case 0x0a:
		{
			illegal_2();
		}
			return;
		case 0x0b:
		{
			illegal_2();
		}
			return;
		case 0x0c:
		{
			illegal_2();
		}
			return;
		case 0x0d:
		{
			illegal_2();
		}
			return;
		case 0x0e:
		{
			illegal_2();
		}
			return;
		case 0x0f:
		{
			illegal_2();
		}
			return;
		case 0x10:
		{
			illegal_2();
		}
			return;
		case 0x11:
		{
			illegal_2();
		}
			return;
		case 0x12:
		{
			illegal_2();
		}
			return;
		case 0x13:
		{
			illegal_2();
		}
			return;
		case 0x14:
		{
			illegal_2();
		}
			return;
		case 0x15:
		{
			illegal_2();
		}
			return;
		case 0x16:
		{
			illegal_2();
		}
			return;
		case 0x17:
		{
			illegal_2();
		}
			return;
		case 0x18:
		{
			illegal_2();
		}
			return;
		case 0x19:
		{
			illegal_2();
		}
			return;
		case 0x1a:
		{
			illegal_2();
		}
			return;
		case 0x1b:
		{
			illegal_2();
		}
			return;
		case 0x1c:
		{
			illegal_2();
		}
			return;
		case 0x1d:
		{
			illegal_2();
		}
			return;
		case 0x1e:
		{
			illegal_2();
		}
			return;
		case 0x1f:
		{
			illegal_2();
		}
			return;
		case 0x20:
		{
			illegal_2();
		}
			return;
		case 0x21:
		{
			illegal_2();
		}
			return;
		case 0x22:
		{
			illegal_2();
		}
			return;
		case 0x23:
		{
			illegal_2();
		}
			return;
		case 0x24:
		{
			illegal_2();
		}
			return;
		case 0x25:
		{
			illegal_2();
		}
			return;
		case 0x26:
		{
			illegal_2();
		}
			return;
		case 0x27:
		{
			illegal_2();
		}
			return;
		case 0x28:
		{
			illegal_2();
		}
			return;
		case 0x29:
		{
			illegal_2();
		}
			return;
		case 0x2a:
		{
			illegal_2();
		}
			return;
		case 0x2b:
		{
			illegal_2();
		}
			return;
		case 0x2c:
		{
			illegal_2();
		}
			return;
		case 0x2d:
		{
			illegal_2();
		}
			return;
		case 0x2e:
		{
			illegal_2();
		}
			return;
		case 0x2f:
		{
			illegal_2();
		}
			return;
		case 0x30:
		{
			illegal_2();
		}
			return;
		case 0x31:
		{
			illegal_2();
		}
			return;
		case 0x32:
		{
			illegal_2();
		}
			return;
		case 0x33:
		{
			illegal_2();
		}
			return;
		case 0x34:
		{
			illegal_2();
		}
			return;
		case 0x35:
		{
			illegal_2();
		}
			return;
		case 0x36:
		{
			illegal_2();
		}
			return;
		case 0x37:
		{
			illegal_2();
		}
			return;
		case 0x38:
		{
			illegal_2();
		}
			return;
		case 0x39:
		{
			illegal_2();
		}
			return;
		case 0x3a:
		{
			illegal_2();
		}
			return;
		case 0x3b:
		{
			illegal_2();
		}
			return;
		case 0x3c:
		{
			illegal_2();
		}
			return;
		case 0x3d:
		{
			illegal_2();
		}
			return;
		case 0x3e:
		{
			illegal_2();
		}
			return;
		case 0x3f:
		{
			illegal_2();
		}
			return;
		case 0x40:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			B = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x41:
		{
			TDAT8 = B;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x42:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			u32 res = HL - BC - m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ BC) >> 8;
				m_f.pv_val = !((BC ^ HL) & (HL ^ res) & 0x8000);
				m_f.n = 1;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x43:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = BC;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x44:
		{
			neg();
		}
			return;
		case 0x45:
		{
			m_host->retn(m_to);
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
		}
			return;
		case 0x46:
		{
			m_im = 0;
		}
			return;
		case 0x47:
		{
			m_icount -= 1;
			m_i = A;
		}
			return;
		case 0x48:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			C = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x49:
		{
			TDAT8 = C;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x4a:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL + BC + m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ BC) >> 8;
				m_f.pv_val = !((BC ^ HL ^ 0x8000) & (BC ^ res) & 0x8000);
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x4b:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			BC = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x4c:
		{
			neg();
		}
			return;
		case 0x4d:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
			daisy_call_reti_device();
		}
			return;
		case 0x4e:
		{
			m_im = 0;
		}
			return;
		case 0x4f:
		{
			m_icount -= 1;
			m_r = A;
			m_r2 = A & 0x80; // keep bit 7 of r
		}
			return;
		case 0x50:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			D = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x51:
		{
			TDAT8 = D;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x52:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			u32 res = HL - DE - m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ DE) >> 8;
				m_f.pv_val = !((DE ^ HL) & (HL ^ res) & 0x8000);
				m_f.n = 1;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x53:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = DE;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x54:
		{
			neg();
		}
			return;
		case 0x55:
		{
			m_host->retn(m_to);
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
		}
			return;
		case 0x56:
		{
			m_im = 1;
		}
			return;
		case 0x57:
		{
			m_icount -= 1;
			A = m_i;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = A;
				m_f.yx_val = A;
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !m_iff2;
			}
			if (HAS_LDAIR_QUIRK)
				set_service_attention<SA_AFTER_LDAIR, 1>();
		}
			return;
		case 0x58:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			E = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x59:
		{
			TDAT8 = E;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x5a:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL + DE + m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ DE) >> 8;
				m_f.pv_val = !((DE ^ HL ^ 0x8000) & (DE ^ res) & 0x8000);
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x5b:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			DE = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x5c:
		{
			neg();
		}
			return;
		case 0x5d:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
			daisy_call_reti_device();
		}
			return;
		case 0x5e:
		{
			m_im = 2;
		}
			return;
		case 0x5f:
		{
			m_icount -= 1;
			A = (m_r & 0x7f) | m_r2;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = A;
				m_f.yx_val = A;
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !m_iff2;
			}
			if (HAS_LDAIR_QUIRK)
				set_service_attention<SA_AFTER_LDAIR, 1>();
		}
			return;
		case 0x60:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			H = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x61:
		{
			TDAT8 = H;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x62:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			u32 res = HL - HL - m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ HL) >> 8;
				m_f.pv_val = !((HL ^ HL) & (HL ^ res) & 0x8000);
				m_f.n = 1;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x63:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = HL;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x64:
		{
			neg();
		}
			return;
		case 0x65:
		{
			m_host->retn(m_to);
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
		}
			return;
		case 0x66:
		{
			m_im = 0;
		}
			return;
		case 0x67:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			WZ = HL+1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT_H = TDAT8;
			TDAT8 = (TDAT8 >> 4) | (A << 4);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			A = (A & 0xf0) | (TDAT_H & 0x0f);
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = A;
				m_f.yx_val = A;
				m_f.h_val = m_f.n = 0;
			}
		}
			return;
		case 0x68:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			L = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x69:
		{
			TDAT8 = L;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x6a:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL + HL + m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ HL) >> 8;
				m_f.pv_val = !((HL ^ HL ^ 0x8000) & (HL ^ res) & 0x8000);
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x6b:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			HL = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x6c:
		{
			neg();
		}
			return;
		case 0x6d:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
			daisy_call_reti_device();
		}
			return;
		case 0x6e:
		{
			m_im = 0;
		}
			return;
		case 0x6f:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			WZ = HL+1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT_H = TDAT8;
			TDAT8 = (TDAT8 << 4) | (A & 0x0f);
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			A = (A & 0xf0) | (TDAT_H >> 4);
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = A;
				m_f.yx_val = A;
				m_f.h_val = m_f.n = 0;
			}
		}
			return;
		case 0x70:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			WZ = BC + 1;
		}
			return;
		case 0x71:
		{
			TDAT8 = 0;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x72:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			u32 res = HL - SP - m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ SP) >> 8;
				m_f.pv_val = !((SP ^ HL) & (HL ^ res) & 0x8000);
				m_f.n = 1;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x73:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = SP;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x74:
		{
			neg();
		}
			return;
		case 0x75:
		{
			m_host->retn(m_to);
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
		}
			return;
		case 0x76:
		{
			m_im = 1;
		}
			return;
		case 0x77:
		{
			illegal_2();
		}
			return;
		case 0x78:
		{
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = m_f.pv_val = TDAT8;
				m_f.yx_val = TDAT8;
				m_f.h_val = m_f.n = 0;
			}
			A = TDAT8;
			WZ = BC + 1;
		}
			return;
		case 0x79:
		{
			TDAT8 = A;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
		}
			return;
		case 0x7a:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = HL + SP + m_f.c;
			WZ = HL + 1;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = ((res & 0x8000) >> 8) | (u16(res) != 0);
				m_f.yx_val = res >> 8;
				m_f.h_val = (HL ^ res ^ SP) >> 8;
				m_f.pv_val = !((SP ^ HL ^ 0x8000) & (SP ^ res) & 0x8000);
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			HL = (u16)res;
			}
		}
			return;
		case 0x7b:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			SP = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x7c:
		{
			neg();
		}
			return;
		case 0x7d:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			PC = TDAT;
			WZ = PC;
			m_iff1 = m_iff2;
			daisy_call_reti_device();
		}
			return;
		case 0x7e:
		{
			m_im = 2;
		}
			return;
		case 0x7f:
		{
			illegal_2();
		}
			return;
		case 0x80:
		{
			illegal_2();
		}
			return;
		case 0x81:
		{
			illegal_2();
		}
			return;
		case 0x82:
		{
			illegal_2();
		}
			return;
		case 0x83:
		{
			illegal_2();
		}
			return;
		case 0x84:
		{
			illegal_2();
		}
			return;
		case 0x85:
		{
			illegal_2();
		}
			return;
		case 0x86:
		{
			illegal_2();
		}
			return;
		case 0x87:
		{
			illegal_2();
		}
			return;
		case 0x88:
		{
			illegal_2();
		}
			return;
		case 0x89:
		{
			illegal_2();
		}
			return;
		case 0x8a:
		{
			illegal_2();
		}
			return;
		case 0x8b:
		{
			illegal_2();
		}
			return;
		case 0x8c:
		{
			illegal_2();
		}
			return;
		case 0x8d:
		{
			illegal_2();
		}
			return;
		case 0x8e:
		{
			illegal_2();
		}
			return;
		case 0x8f:
		{
			illegal_2();
		}
			return;
		case 0x90:
		{
			illegal_2();
		}
			return;
		case 0x91:
		{
			illegal_2();
		}
			return;
		case 0x92:
		{
			illegal_2();
		}
			return;
		case 0x93:
		{
			illegal_2();
		}
			return;
		case 0x94:
		{
			illegal_2();
		}
			return;
		case 0x95:
		{
			illegal_2();
		}
			return;
		case 0x96:
		{
			illegal_2();
		}
			return;
		case 0x97:
		{
			illegal_2();
		}
			return;
		case 0x98:
		{
			illegal_2();
		}
			return;
		case 0x99:
		{
			illegal_2();
		}
			return;
		case 0x9a:
		{
			illegal_2();
		}
			return;
		case 0x9b:
		{
			illegal_2();
		}
			return;
		case 0x9c:
		{
			illegal_2();
		}
			return;
		case 0x9d:
		{
			illegal_2();
		}
			return;
		case 0x9e:
		{
			illegal_2();
		}
			return;
		case 0x9f:
		{
			illegal_2();
		}
			return;
		case 0xa0:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			data_write(DE, TDAT8); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			HL++;
			DE++;
			BC--;
			{
				QT = 0;
				// keep SZC
				m_f.yx_val = ((A + TDAT8) << 4) | ((A + TDAT8) & 0x0f);
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !BC;
			}
		}
			return;
		case 0xa1:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			WZ++;
			HL++;
			BC--;
			u8 res = A - TDAT8;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = res;
				m_f.h_val = A ^ TDAT8 ^ res;
				if (m_f.h())
					res -= 1;
				m_f.yx_val = (res << 4) | (res & 0x0f);
				m_f.pv_val = !BC;
				m_f.n = 1;
			}
			}
		}
			return;
		case 0xa2:
		{
			{
			m_icount -= 1;
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
			B--;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			HL++;
			const u16 t = ((C + 1) & 0xff) + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
		}
			return;
		case 0xa3:
		{
			{
			m_icount -= 1;
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			B--;
			WZ = BC + 1;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			HL++;
			const u16 t = L + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
		}
			return;
		case 0xa4:
		{
			illegal_2();
		}
			return;
		case 0xa5:
		{
			illegal_2();
		}
			return;
		case 0xa6:
		{
			illegal_2();
		}
			return;
		case 0xa7:
		{
			illegal_2();
		}
			return;
		case 0xa8:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			data_write(DE, TDAT8); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			HL--;
			DE--;
			BC--;
			{
				QT = 0;
				// keep SZC
				m_f.yx_val = ((A + TDAT8) << 4) | ((A + TDAT8) & 0x0f);
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !BC;
			}
			}
		}
			return;
		case 0xa9:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			WZ--;
			HL--;
			BC--;
			u8 res = A - TDAT8;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = res;
				m_f.h_val = A ^ TDAT8 ^ res;
				if (m_f.h())
					res -= 1;
				m_f.yx_val = (res << 4) | (res & 0x0f);
				m_f.pv_val = !BC;
				m_f.n = 1;
			}
			}
		}
			return;
		case 0xaa:
		{
			{
			m_icount -= 1;
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			WZ = BC - 1;
			B--;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			HL--;
			const u16 t = ((C - 1) & 0xff) + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
		}
			return;
		case 0xab:
		{
			{
			m_icount -= 1;
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			B--;
			WZ = BC - 1;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			HL--;
			const u16 t = L + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
		}
			return;
		case 0xac:
		{
			illegal_2();
		}
			return;
		case 0xad:
		{
			illegal_2();
		}
			return;
		case 0xae:
		{
			illegal_2();
		}
			return;
		case 0xaf:
		{
			illegal_2();
		}
			return;
		case 0xb0:
		{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			data_write(DE, TDAT8); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			HL++;
			DE++;
			BC--;
			{
				QT = 0;
				// keep SZC
				m_f.yx_val = ((A + TDAT8) << 4) | ((A + TDAT8) & 0x0f);
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !BC;
			}
			if (BC != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				WZ = PC + 1;
				m_f.yx_val = PC >> 8;
			}
		}
			return;
		case 0xb1:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			WZ++;
			HL++;
			BC--;
			u8 res = A - TDAT8;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = res;
				m_f.h_val = A ^ TDAT8 ^ res;
				if (m_f.h())
					res -= 1;
				m_f.yx_val = (res << 4) | (res & 0x0f);
				m_f.pv_val = !BC;
				m_f.n = 1;
			}
			}
			if (BC != 0 && !m_f.z()) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				WZ = PC + 1;
				m_f.yx_val = PC >> 8;
			}
		}
			return;
		case 0xb2:
		{
			{
			m_icount -= 1;
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			WZ = BC + 1;
			B--;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			HL++;
			const u16 t = ((C + 1) & 0xff) + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
			if (B != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				block_io_interrupted_flags();
			}
		}
			return;
		case 0xb3:
		{
			{
			m_icount -= 1;
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			B--;
			WZ = BC + 1;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			HL++;
			const u16 t = L + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
			if (B != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				block_io_interrupted_flags();
			}
		}
			return;
		case 0xb4:
		{
			illegal_2();
		}
			return;
		case 0xb5:
		{
			illegal_2();
		}
			return;
		case 0xb6:
		{
			illegal_2();
		}
			return;
		case 0xb7:
		{
			illegal_2();
		}
			return;
		case 0xb8:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			data_write(DE, TDAT8); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			HL--;
			DE--;
			BC--;
			{
				QT = 0;
				// keep SZC
				m_f.yx_val = ((A + TDAT8) << 4) | ((A + TDAT8) & 0x0f);
				m_f.h_val = m_f.n = 0;
				m_f.pv_val = !BC;
			}
			}
			if (BC != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				WZ = PC + 1;
				m_f.yx_val = PC >> 8;
			}
		}
			return;
		case 0xb9:
		{
			{
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			WZ--;
			HL--;
			BC--;
			u8 res = A - TDAT8;
			{
				QT = 0;
				// keep C
				m_f.s_val = m_f.z_val = res;
				m_f.h_val = A ^ TDAT8 ^ res;
				if (m_f.h())
					res -= 1;
				m_f.yx_val = (res << 4) | (res & 0x0f);
				m_f.pv_val = !BC;
				m_f.n = 1;
			}
			}
			if (BC != 0 && !m_f.z()) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				WZ = PC + 1;
				m_f.yx_val = PC >> 8;
			}
		}
			return;
		case 0xba:
		{
			{
			m_icount -= 1;
			TDAT8 = m_io.read_interruptible(BC); m_icount -= m_iorq_cycles;
			WZ = BC - 1;
			B--;
			data_write(HL, TDAT8); m_icount -= m_mreq_cycles;
			HL--;
			const u16 t = ((C - 1) & 0xff) + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
			if (B != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				block_io_interrupted_flags();
			}
		}
			return;
		case 0xbb:
		{
			{
			m_icount -= 1;
			TDAT8 = data_read(HL); m_icount -= m_mreq_cycles;
			B--;
			WZ = BC - 1;
			m_io.write_interruptible(BC, TDAT8); m_icount -= m_iorq_cycles;
			HL--;
			const u16 t = L + TDAT8;
			{
				QT = 0;
				m_f.s_val = m_f.z_val = B;
				m_f.yx_val = B;
				m_f.h_val = t >> 4;
				m_f.pv_val = (t & 0x07) ^ B;
				m_f.n = TDAT8 & SF;
				m_f.c = t & 0x100;
			}
			}
			if (B != 0) {
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
				PC -= 2;
				block_io_interrupted_flags();
			}
		}
			return;
		case 0xbc:
		{
			illegal_2();
		}
			return;
		case 0xbd:
		{
			illegal_2();
		}
			return;
		case 0xbe:
		{
			illegal_2();
		}
			return;
		case 0xbf:
		{
			illegal_2();
		}
			return;
		case 0xc0:
		{
			illegal_2();
		}
			return;
		case 0xc1:
		{
			illegal_2();
		}
			return;
		case 0xc2:
		{
			illegal_2();
		}
			return;
		case 0xc3:
		{
			illegal_2();
		}
			return;
		case 0xc4:
		{
			illegal_2();
		}
			return;
		case 0xc5:
		{
			illegal_2();
		}
			return;
		case 0xc6:
		{
			illegal_2();
		}
			return;
		case 0xc7:
		{
			illegal_2();
		}
			return;
		case 0xc8:
		{
			illegal_2();
		}
			return;
		case 0xc9:
		{
			illegal_2();
		}
			return;
		case 0xca:
		{
			illegal_2();
		}
			return;
		case 0xcb:
		{
			illegal_2();
		}
			return;
		case 0xcc:
		{
			illegal_2();
		}
			return;
		case 0xcd:
		{
			illegal_2();
		}
			return;
		case 0xce:
		{
			illegal_2();
		}
			return;
		case 0xcf:
		{
			illegal_2();
		}
			return;
		case 0xd0:
		{
			illegal_2();
		}
			return;
		case 0xd1:
		{
			illegal_2();
		}
			return;
		case 0xd2:
		{
			illegal_2();
		}
			return;
		case 0xd3:
		{
			illegal_2();
		}
			return;
		case 0xd4:
		{
			illegal_2();
		}
			return;
		case 0xd5:
		{
			illegal_2();
		}
			return;
		case 0xd6:
		{
			illegal_2();
		}
			return;
		case 0xd7:
		{
			illegal_2();
		}
			return;
		case 0xd8:
		{
			illegal_2();
		}
			return;
		case 0xd9:
		{
			illegal_2();
		}
			return;
		case 0xda:
		{
			illegal_2();
		}
			return;
		case 0xdb:
		{
			illegal_2();
		}
			return;
		case 0xdc:
		{
			illegal_2();
		}
			return;
		case 0xdd:
		{
			illegal_2();
		}
			return;
		case 0xde:
		{
			illegal_2();
		}
			return;
		case 0xdf:
		{
			illegal_2();
		}
			return;
		case 0xe0:
		{
			illegal_2();
		}
			return;
		case 0xe1:
		{
			illegal_2();
		}
			return;
		case 0xe2:
		{
			illegal_2();
		}
			return;
		case 0xe3:
		{
			illegal_2();
		}
			return;
		case 0xe4:
		{
			illegal_2();
		}
			return;
		case 0xe5:
		{
			illegal_2();
		}
			return;
		case 0xe6:
		{
			illegal_2();
		}
			return;
		case 0xe7:
		{
			illegal_2();
		}
			return;
		case 0xe8:
		{
			illegal_2();
		}
			return;
		case 0xe9:
		{
			illegal_2();
		}
			return;
		case 0xea:
		{
			illegal_2();
		}
			return;
		case 0xeb:
		{
			illegal_2();
		}
			return;
		case 0xec:
		{
			illegal_2();
		}
			return;
		case 0xed:
		{
			illegal_2();
		}
			return;
		case 0xee:
		{
			illegal_2();
		}
			return;
		case 0xef:
		{
			illegal_2();
		}
			return;
		case 0xf0:
		{
			illegal_2();
		}
			return;
		case 0xf1:
		{
			illegal_2();
		}
			return;
		case 0xf2:
		{
			illegal_2();
		}
			return;
		case 0xf3:
		{
			illegal_2();
		}
			return;
		case 0xf4:
		{
			illegal_2();
		}
			return;
		case 0xf5:
		{
			illegal_2();
		}
			return;
		case 0xf6:
		{
			illegal_2();
		}
			return;
		case 0xf7:
		{
			illegal_2();
		}
			return;
		case 0xf8:
		{
			illegal_2();
		}
			return;
		case 0xf9:
		{
			illegal_2();
		}
			return;
		case 0xfa:
		{
			illegal_2();
		}
			return;
		case 0xfb:
		{
			illegal_2();
		}
			return;
		case 0xfc:
		{
			illegal_2();
		}
			return;
		case 0xfd:
		{
			illegal_2();
		}
			return;
		case 0xfe:
		{
			illegal_2();
		}
			return;
		case 0xff:
		{
			illegal_2();
		}
			return;
		}
		return;
	case 0xfd:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
			illegal_1();
			m_ref = 0x000000;
			goto process;
		}
			return;
		case 0x01:
		{
			illegal_1();
			m_ref = 0x000100;
			goto process;
		}
			return;
		case 0x02:
		{
			illegal_1();
			m_ref = 0x000200;
			goto process;
		}
			return;
		case 0x03:
		{
			illegal_1();
			m_ref = 0x000300;
			goto process;
		}
			return;
		case 0x04:
		{
			illegal_1();
			m_ref = 0x000400;
			goto process;
		}
			return;
		case 0x05:
		{
			illegal_1();
			m_ref = 0x000500;
			goto process;
		}
			return;
		case 0x06:
		{
			illegal_1();
			m_ref = 0x000600;
			goto process;
		}
			return;
		case 0x07:
		{
			illegal_1();
			m_ref = 0x000700;
			goto process;
		}
			return;
		case 0x08:
		{
			illegal_1();
			m_ref = 0x000800;
			goto process;
		}
			return;
		case 0x09:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IY +  BC;
			WZ = IY + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IY ^ res ^  BC) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IY = (u16)res;
			}
		}
			return;
		case 0x0a:
		{
			illegal_1();
			m_ref = 0x000a00;
			goto process;
		}
			return;
		case 0x0b:
		{
			illegal_1();
			m_ref = 0x000b00;
			goto process;
		}
			return;
		case 0x0c:
		{
			illegal_1();
			m_ref = 0x000c00;
			goto process;
		}
			return;
		case 0x0d:
		{
			illegal_1();
			m_ref = 0x000d00;
			goto process;
		}
			return;
		case 0x0e:
		{
			illegal_1();
			m_ref = 0x000e00;
			goto process;
		}
			return;
		case 0x0f:
		{
			illegal_1();
			m_ref = 0x000f00;
			goto process;
		}
			return;
		case 0x10:
		{
			illegal_1();
			m_ref = 0x001000;
			goto process;
		}
			return;
		case 0x11:
		{
			illegal_1();
			m_ref = 0x001100;
			goto process;
		}
			return;
		case 0x12:
		{
			illegal_1();
			m_ref = 0x001200;
			goto process;
		}
			return;
		case 0x13:
		{
			illegal_1();
			m_ref = 0x001300;
			goto process;
		}
			return;
		case 0x14:
		{
			illegal_1();
			m_ref = 0x001400;
			goto process;
		}
			return;
		case 0x15:
		{
			illegal_1();
			m_ref = 0x001500;
			goto process;
		}
			return;
		case 0x16:
		{
			illegal_1();
			m_ref = 0x001600;
			goto process;
		}
			return;
		case 0x17:
		{
			illegal_1();
			m_ref = 0x001700;
			goto process;
		}
			return;
		case 0x18:
		{
			illegal_1();
			m_ref = 0x001800;
			goto process;
		}
			return;
		case 0x19:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IY +  DE;
			WZ = IY + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IY ^ res ^  DE) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IY = (u16)res;
			}
		}
			return;
		case 0x1a:
		{
			illegal_1();
			m_ref = 0x001a00;
			goto process;
		}
			return;
		case 0x1b:
		{
			illegal_1();
			m_ref = 0x001b00;
			goto process;
		}
			return;
		case 0x1c:
		{
			illegal_1();
			m_ref = 0x001c00;
			goto process;
		}
			return;
		case 0x1d:
		{
			illegal_1();
			m_ref = 0x001d00;
			goto process;
		}
			return;
		case 0x1e:
		{
			illegal_1();
			m_ref = 0x001e00;
			goto process;
		}
			return;
		case 0x1f:
		{
			illegal_1();
			m_ref = 0x001f00;
			goto process;
		}
			return;
		case 0x20:
		{
			illegal_1();
			m_ref = 0x002000;
			goto process;
		}
			return;
		case 0x21:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			IY = TDAT;
		}
			return;
		case 0x22:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT = IY;
			data_write(m_ea, TDAT_L); m_icount -= m_mreq_cycles;
			data_write(m_ea+1, TDAT_H); m_icount -= m_mreq_cycles;
			WZ = m_ea + 1;
		}
			return;
		case 0x23:
		{
			m_icount -= 1;
			m_icount -= 1;
			IY++;
		}
			return;
		case 0x24:
		{
			inc(HY);
		}
			return;
		case 0x25:
		{
			dec(HY);
		}
			return;
		case 0x26:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			HY = TDAT8;
		}
			return;
		case 0x27:
		{
			illegal_1();
			m_ref = 0x002700;
			goto process;
		}
			return;
		case 0x28:
		{
			illegal_1();
			m_ref = 0x002800;
			goto process;
		}
			return;
		case 0x29:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IY +  IY;
			WZ = IY + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IY ^ res ^  IY) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IY = (u16)res;
			}
		}
			return;
		case 0x2a:
		{
			TDAT_L = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			TDAT_H = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = TDAT;
			TDAT_L = data_read(m_ea); m_icount -= m_mreq_cycles;
			TDAT_H = data_read(m_ea+1); m_icount -= m_mreq_cycles;
			IY = TDAT;
			WZ = m_ea + 1;
		}
			return;
		case 0x2b:
		{
			m_icount -= 1;
			m_icount -= 1;
			IY--;
		}
			return;
		case 0x2c:
		{
			inc(LY);
		}
			return;
		case 0x2d:
		{
			dec(LY);
		}
			return;
		case 0x2e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			LY = TDAT8;
		}
			return;
		case 0x2f:
		{
			illegal_1();
			m_ref = 0x002f00;
			goto process;
		}
			return;
		case 0x30:
		{
			illegal_1();
			m_ref = 0x003000;
			goto process;
		}
			return;
		case 0x31:
		{
			illegal_1();
			m_ref = 0x003100;
			goto process;
		}
			return;
		case 0x32:
		{
			illegal_1();
			m_ref = 0x003200;
			goto process;
		}
			return;
		case 0x33:
		{
			illegal_1();
			m_ref = 0x003300;
			goto process;
		}
			return;
		case 0x34:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			inc(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x35:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			dec(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x36:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x37:
		{
			illegal_1();
			m_ref = 0x003700;
			goto process;
		}
			return;
		case 0x38:
		{
			illegal_1();
			m_ref = 0x003800;
			goto process;
		}
			return;
		case 0x39:
		{
			{
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			const u32 res = IY +  SP;
			WZ = IY + 1;
			{
				QT = 0;
				// keep szv
				m_f.yx_val = res >> 8;
				m_f.h_val = (IY ^ res ^  SP) >> 8;
				m_f.n = 0;
				m_f.c = res & 0x10000;
			}
			IY = (u16)res;
			}
		}
			return;
		case 0x3a:
		{
			illegal_1();
			m_ref = 0x003a00;
			goto process;
		}
			return;
		case 0x3b:
		{
			illegal_1();
			m_ref = 0x003b00;
			goto process;
		}
			return;
		case 0x3c:
		{
			illegal_1();
			m_ref = 0x003c00;
			goto process;
		}
			return;
		case 0x3d:
		{
			illegal_1();
			m_ref = 0x003d00;
			goto process;
		}
			return;
		case 0x3e:
		{
			illegal_1();
			m_ref = 0x003e00;
			goto process;
		}
			return;
		case 0x3f:
		{
			illegal_1();
			m_ref = 0x003f00;
			goto process;
		}
			return;
		case 0x40:
		{
			illegal_1();
			m_ref = 0x004000;
			goto process;
		}
			return;
		case 0x41:
		{
			illegal_1();
			m_ref = 0x004100;
			goto process;
		}
			return;
		case 0x42:
		{
			illegal_1();
			m_ref = 0x004200;
			goto process;
		}
			return;
		case 0x43:
		{
			illegal_1();
			m_ref = 0x004300;
			goto process;
		}
			return;
		case 0x44:
		{
			B = HY;
		}
			return;
		case 0x45:
		{
			B = LY;
		}
			return;
		case 0x46:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			B = TDAT8;
		}
			return;
		case 0x47:
		{
			illegal_1();
			m_ref = 0x004700;
			goto process;
		}
			return;
		case 0x48:
		{
			illegal_1();
			m_ref = 0x004800;
			goto process;
		}
			return;
		case 0x49:
		{
			illegal_1();
			m_ref = 0x004900;
			goto process;
		}
			return;
		case 0x4a:
		{
			illegal_1();
			m_ref = 0x004a00;
			goto process;
		}
			return;
		case 0x4b:
		{
			illegal_1();
			m_ref = 0x004b00;
			goto process;
		}
			return;
		case 0x4c:
		{
			C = HY;
		}
			return;
		case 0x4d:
		{
			C = LY;
		}
			return;
		case 0x4e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			C = TDAT8;
		}
			return;
		case 0x4f:
		{
			illegal_1();
			m_ref = 0x004f00;
			goto process;
		}
			return;
		case 0x50:
		{
			illegal_1();
			m_ref = 0x005000;
			goto process;
		}
			return;
		case 0x51:
		{
			illegal_1();
			m_ref = 0x005100;
			goto process;
		}
			return;
		case 0x52:
		{
			illegal_1();
			m_ref = 0x005200;
			goto process;
		}
			return;
		case 0x53:
		{
			illegal_1();
			m_ref = 0x005300;
			goto process;
		}
			return;
		case 0x54:
		{
			D = HY;
		}
			return;
		case 0x55:
		{
			D = LY;
		}
			return;
		case 0x56:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			D = TDAT8;
		}
			return;
		case 0x57:
		{
			illegal_1();
			m_ref = 0x005700;
			goto process;
		}
			return;
		case 0x58:
		{
			illegal_1();
			m_ref = 0x005800;
			goto process;
		}
			return;
		case 0x59:
		{
			illegal_1();
			m_ref = 0x005900;
			goto process;
		}
			return;
		case 0x5a:
		{
			illegal_1();
			m_ref = 0x005a00;
			goto process;
		}
			return;
		case 0x5b:
		{
			illegal_1();
			m_ref = 0x005b00;
			goto process;
		}
			return;
		case 0x5c:
		{
			E = HY;
		}
			return;
		case 0x5d:
		{
			E = LY;
		}
			return;
		case 0x5e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			E = TDAT8;
		}
			return;
		case 0x5f:
		{
			illegal_1();
			m_ref = 0x005f00;
			goto process;
		}
			return;
		case 0x60:
		{
			HY = B;
		}
			return;
		case 0x61:
		{
			HY = C;
		}
			return;
		case 0x62:
		{
			HY = D;
		}
			return;
		case 0x63:
		{
			HY = E;
		}
			return;
		case 0x64:
		{
		}
			return;
		case 0x65:
		{
			HY = LY;
		}
			return;
		case 0x66:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			H = TDAT8;
		}
			return;
		case 0x67:
		{
			HY = A;
		}
			return;
		case 0x68:
		{
			LY = B;
		}
			return;
		case 0x69:
		{
			LY = C;
		}
			return;
		case 0x6a:
		{
			LY = D;
		}
			return;
		case 0x6b:
		{
			LY = E;
		}
			return;
		case 0x6c:
		{
			LY = HY;
		}
			return;
		case 0x6d:
		{
		}
			return;
		case 0x6e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			L = TDAT8;
		}
			return;
		case 0x6f:
		{
			LY = A;
		}
			return;
		case 0x70:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x71:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x72:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x73:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x74:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x75:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x76:
		{
			illegal_1();
			m_ref = 0x007600;
			goto process;
		}
			return;
		case 0x77:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x78:
		{
			illegal_1();
			m_ref = 0x007800;
			goto process;
		}
			return;
		case 0x79:
		{
			illegal_1();
			m_ref = 0x007900;
			goto process;
		}
			return;
		case 0x7a:
		{
			illegal_1();
			m_ref = 0x007a00;
			goto process;
		}
			return;
		case 0x7b:
		{
			illegal_1();
			m_ref = 0x007b00;
			goto process;
		}
			return;
		case 0x7c:
		{
			A = HY;
		}
			return;
		case 0x7d:
		{
			A = LY;
		}
			return;
		case 0x7e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			A = TDAT8;
		}
			return;
		case 0x7f:
		{
			illegal_1();
			m_ref = 0x007f00;
			goto process;
		}
			return;
		case 0x80:
		{
			illegal_1();
			m_ref = 0x008000;
			goto process;
		}
			return;
		case 0x81:
		{
			illegal_1();
			m_ref = 0x008100;
			goto process;
		}
			return;
		case 0x82:
		{
			illegal_1();
			m_ref = 0x008200;
			goto process;
		}
			return;
		case 0x83:
		{
			illegal_1();
			m_ref = 0x008300;
			goto process;
		}
			return;
		case 0x84:
		{
			add_a(HY);
		}
			return;
		case 0x85:
		{
			add_a(LY);
		}
			return;
		case 0x86:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			add_a(TDAT8);
		}
			return;
		case 0x87:
		{
			illegal_1();
			m_ref = 0x008700;
			goto process;
		}
			return;
		case 0x88:
		{
			illegal_1();
			m_ref = 0x008800;
			goto process;
		}
			return;
		case 0x89:
		{
			illegal_1();
			m_ref = 0x008900;
			goto process;
		}
			return;
		case 0x8a:
		{
			illegal_1();
			m_ref = 0x008a00;
			goto process;
		}
			return;
		case 0x8b:
		{
			illegal_1();
			m_ref = 0x008b00;
			goto process;
		}
			return;
		case 0x8c:
		{
			adc_a(HY);
		}
			return;
		case 0x8d:
		{
			adc_a(LY);
		}
			return;
		case 0x8e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			adc_a(TDAT8);
		}
			return;
		case 0x8f:
		{
			illegal_1();
			m_ref = 0x008f00;
			goto process;
		}
			return;
		case 0x90:
		{
			illegal_1();
			m_ref = 0x009000;
			goto process;
		}
			return;
		case 0x91:
		{
			illegal_1();
			m_ref = 0x009100;
			goto process;
		}
			return;
		case 0x92:
		{
			illegal_1();
			m_ref = 0x009200;
			goto process;
		}
			return;
		case 0x93:
		{
			illegal_1();
			m_ref = 0x009300;
			goto process;
		}
			return;
		case 0x94:
		{
			sub_a(HY);
		}
			return;
		case 0x95:
		{
			sub_a(LY);
		}
			return;
		case 0x96:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			sub_a(TDAT8);
		}
			return;
		case 0x97:
		{
			illegal_1();
			m_ref = 0x009700;
			goto process;
		}
			return;
		case 0x98:
		{
			illegal_1();
			m_ref = 0x009800;
			goto process;
		}
			return;
		case 0x99:
		{
			illegal_1();
			m_ref = 0x009900;
			goto process;
		}
			return;
		case 0x9a:
		{
			illegal_1();
			m_ref = 0x009a00;
			goto process;
		}
			return;
		case 0x9b:
		{
			illegal_1();
			m_ref = 0x009b00;
			goto process;
		}
			return;
		case 0x9c:
		{
			sbc_a(HY);
		}
			return;
		case 0x9d:
		{
			sbc_a(LY);
		}
			return;
		case 0x9e:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			sbc_a(TDAT8);
		}
			return;
		case 0x9f:
		{
			illegal_1();
			m_ref = 0x009f00;
			goto process;
		}
			return;
		case 0xa0:
		{
			illegal_1();
			m_ref = 0x00a000;
			goto process;
		}
			return;
		case 0xa1:
		{
			illegal_1();
			m_ref = 0x00a100;
			goto process;
		}
			return;
		case 0xa2:
		{
			illegal_1();
			m_ref = 0x00a200;
			goto process;
		}
			return;
		case 0xa3:
		{
			illegal_1();
			m_ref = 0x00a300;
			goto process;
		}
			return;
		case 0xa4:
		{
			and_a(HY);
		}
			return;
		case 0xa5:
		{
			and_a(LY);
		}
			return;
		case 0xa6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			and_a(TDAT8);
		}
			return;
		case 0xa7:
		{
			illegal_1();
			m_ref = 0x00a700;
			goto process;
		}
			return;
		case 0xa8:
		{
			illegal_1();
			m_ref = 0x00a800;
			goto process;
		}
			return;
		case 0xa9:
		{
			illegal_1();
			m_ref = 0x00a900;
			goto process;
		}
			return;
		case 0xaa:
		{
			illegal_1();
			m_ref = 0x00aa00;
			goto process;
		}
			return;
		case 0xab:
		{
			illegal_1();
			m_ref = 0x00ab00;
			goto process;
		}
			return;
		case 0xac:
		{
			xor_a(HY);
		}
			return;
		case 0xad:
		{
			xor_a(LY);
		}
			return;
		case 0xae:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			xor_a(TDAT8);
		}
			return;
		case 0xaf:
		{
			illegal_1();
			m_ref = 0x00af00;
			goto process;
		}
			return;
		case 0xb0:
		{
			illegal_1();
			m_ref = 0x00b000;
			goto process;
		}
			return;
		case 0xb1:
		{
			illegal_1();
			m_ref = 0x00b100;
			goto process;
		}
			return;
		case 0xb2:
		{
			illegal_1();
			m_ref = 0x00b200;
			goto process;
		}
			return;
		case 0xb3:
		{
			illegal_1();
			m_ref = 0x00b300;
			goto process;
		}
			return;
		case 0xb4:
		{
			or_a(HY);
		}
			return;
		case 0xb5:
		{
			or_a(LY);
		}
			return;
		case 0xb6:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			or_a(TDAT8);
		}
			return;
		case 0xb7:
		{
			illegal_1();
			m_ref = 0x00b700;
			goto process;
		}
			return;
		case 0xb8:
		{
			illegal_1();
			m_ref = 0x00b800;
			goto process;
		}
			return;
		case 0xb9:
		{
			illegal_1();
			m_ref = 0x00b900;
			goto process;
		}
			return;
		case 0xba:
		{
			illegal_1();
			m_ref = 0x00ba00;
			goto process;
		}
			return;
		case 0xbb:
		{
			illegal_1();
			m_ref = 0x00bb00;
			goto process;
		}
			return;
		case 0xbc:
		{
			cp(HY);
		}
			return;
		case 0xbd:
		{
			cp(LY);
		}
			return;
		case 0xbe:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			m_icount -= 1;
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			cp(TDAT8);
		}
			return;
		case 0xbf:
		{
			illegal_1();
			m_ref = 0x00bf00;
			goto process;
		}
			return;
		case 0xc0:
		{
			illegal_1();
			m_ref = 0x00c000;
			goto process;
		}
			return;
		case 0xc1:
		{
			illegal_1();
			m_ref = 0x00c100;
			goto process;
		}
			return;
		case 0xc2:
		{
			illegal_1();
			m_ref = 0x00c200;
			goto process;
		}
			return;
		case 0xc3:
		{
			illegal_1();
			m_ref = 0x00c300;
			goto process;
		}
			return;
		case 0xc4:
		{
			illegal_1();
			m_ref = 0x00c400;
			goto process;
		}
			return;
		case 0xc5:
		{
			illegal_1();
			m_ref = 0x00c500;
			goto process;
		}
			return;
		case 0xc6:
		{
			illegal_1();
			m_ref = 0x00c600;
			goto process;
		}
			return;
		case 0xc7:
		{
			illegal_1();
			m_ref = 0x00c700;
			goto process;
		}
			return;
		case 0xc8:
		{
			illegal_1();
			m_ref = 0x00c800;
			goto process;
		}
			return;
		case 0xc9:
		{
			illegal_1();
			m_ref = 0x00c900;
			goto process;
		}
			return;
		case 0xca:
		{
			illegal_1();
			m_ref = 0x00ca00;
			goto process;
		}
			return;
		case 0xcb:
		{
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_ea = (u16)(IY + (s8)TDAT8);
			WZ = m_ea;
			TDAT8 = arg_read(); m_icount -= m_mreq_cycles;
			PC++;
			m_icount -= 1;
			m_icount -= 1;
			m_ref = (0xfe << 16) | (TDAT8 << 8);
			goto process;
		}
			return;
		case 0xcc:
		{
			illegal_1();
			m_ref = 0x00cc00;
			goto process;
		}
			return;
		case 0xcd:
		{
			illegal_1();
			m_ref = 0x00cd00;
			goto process;
		}
			return;
		case 0xce:
		{
			illegal_1();
			m_ref = 0x00ce00;
			goto process;
		}
			return;
		case 0xcf:
		{
			illegal_1();
			m_ref = 0x00cf00;
			goto process;
		}
			return;
		case 0xd0:
		{
			illegal_1();
			m_ref = 0x00d000;
			goto process;
		}
			return;
		case 0xd1:
		{
			illegal_1();
			m_ref = 0x00d100;
			goto process;
		}
			return;
		case 0xd2:
		{
			illegal_1();
			m_ref = 0x00d200;
			goto process;
		}
			return;
		case 0xd3:
		{
			illegal_1();
			m_ref = 0x00d300;
			goto process;
		}
			return;
		case 0xd4:
		{
			illegal_1();
			m_ref = 0x00d400;
			goto process;
		}
			return;
		case 0xd5:
		{
			illegal_1();
			m_ref = 0x00d500;
			goto process;
		}
			return;
		case 0xd6:
		{
			illegal_1();
			m_ref = 0x00d600;
			goto process;
		}
			return;
		case 0xd7:
		{
			illegal_1();
			m_ref = 0x00d700;
			goto process;
		}
			return;
		case 0xd8:
		{
			illegal_1();
			m_ref = 0x00d800;
			goto process;
		}
			return;
		case 0xd9:
		{
			illegal_1();
			m_ref = 0x00d900;
			goto process;
		}
			return;
		case 0xda:
		{
			illegal_1();
			m_ref = 0x00da00;
			goto process;
		}
			return;
		case 0xdb:
		{
			illegal_1();
			m_ref = 0x00db00;
			goto process;
		}
			return;
		case 0xdc:
		{
			illegal_1();
			m_ref = 0x00dc00;
			goto process;
		}
			return;
		case 0xdd:
		{
			illegal_1();
			m_ref = 0x00dd00;
			goto process;
		}
			return;
		case 0xde:
		{
			illegal_1();
			m_ref = 0x00de00;
			goto process;
		}
			return;
		case 0xdf:
		{
			illegal_1();
			m_ref = 0x00df00;
			goto process;
		}
			return;
		case 0xe0:
		{
			illegal_1();
			m_ref = 0x00e000;
			goto process;
		}
			return;
		case 0xe1:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			IY = TDAT;
		}
			return;
		case 0xe2:
		{
			illegal_1();
			m_ref = 0x00e200;
			goto process;
		}
			return;
		case 0xe3:
		{
			TDAT_L = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			TDAT_H = stack_read(SP); m_icount -= m_mreq_cycles;
			SP++;
			m_icount -= 1;
			SP--;
			stack_write(SP, IY >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, IY); m_icount -= m_mreq_cycles;
			IY = TDAT;
			m_icount -= 1;
			m_icount -= 1;
			WZ = TDAT;
		}
			return;
		case 0xe4:
		{
			illegal_1();
			m_ref = 0x00e400;
			goto process;
		}
			return;
		case 0xe5:
		{
			m_icount -= 1;
			SP--;
			stack_write(SP, IY >> 8); m_icount -= m_mreq_cycles;
			SP--;
			stack_write(SP, IY); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe6:
		{
			illegal_1();
			m_ref = 0x00e600;
			goto process;
		}
			return;
		case 0xe7:
		{
			illegal_1();
			m_ref = 0x00e700;
			goto process;
		}
			return;
		case 0xe8:
		{
			illegal_1();
			m_ref = 0x00e800;
			goto process;
		}
			return;
		case 0xe9:
		{
			PC = IY;
		}
			return;
		case 0xea:
		{
			illegal_1();
			m_ref = 0x00ea00;
			goto process;
		}
			return;
		case 0xeb:
		{
			illegal_1();
			m_ref = 0x00eb00;
			goto process;
		}
			return;
		case 0xec:
		{
			illegal_1();
			m_ref = 0x00ec00;
			goto process;
		}
			return;
		case 0xed:
		{
			illegal_1();
			m_ref = 0x00ed00;
			goto process;
		}
			return;
		case 0xee:
		{
			illegal_1();
			m_ref = 0x00ee00;
			goto process;
		}
			return;
		case 0xef:
		{
			illegal_1();
			m_ref = 0x00ef00;
			goto process;
		}
			return;
		case 0xf0:
		{
			illegal_1();
			m_ref = 0x00f000;
			goto process;
		}
			return;
		case 0xf1:
		{
			illegal_1();
			m_ref = 0x00f100;
			goto process;
		}
			return;
		case 0xf2:
		{
			illegal_1();
			m_ref = 0x00f200;
			goto process;
		}
			return;
		case 0xf3:
		{
			illegal_1();
			m_ref = 0x00f300;
			goto process;
		}
			return;
		case 0xf4:
		{
			illegal_1();
			m_ref = 0x00f400;
			goto process;
		}
			return;
		case 0xf5:
		{
			illegal_1();
			m_ref = 0x00f500;
			goto process;
		}
			return;
		case 0xf6:
		{
			illegal_1();
			m_ref = 0x00f600;
			goto process;
		}
			return;
		case 0xf7:
		{
			illegal_1();
			m_ref = 0x00f700;
			goto process;
		}
			return;
		case 0xf8:
		{
			illegal_1();
			m_ref = 0x00f800;
			goto process;
		}
			return;
		case 0xf9:
		{
			m_icount -= 1;
			m_icount -= 1;
			SP = IY;
		}
			return;
		case 0xfa:
		{
			illegal_1();
			m_ref = 0x00fa00;
			goto process;
		}
			return;
		case 0xfb:
		{
			illegal_1();
			m_ref = 0x00fb00;
			goto process;
		}
			return;
		case 0xfc:
		{
			illegal_1();
			m_ref = 0x00fc00;
			goto process;
		}
			return;
		case 0xfd:
		{
			illegal_1();
			m_ref = 0x00fd00;
			goto process;
		}
			return;
		case 0xfe:
		{
			illegal_1();
			m_ref = 0x00fe00;
			goto process;
		}
			return;
		case 0xff:
		{
			illegal_1();
			m_ref = 0x00ff00;
			goto process;
		}
			return;
		}
		return;
	case 0xfe:
		switch (u8(m_ref >> 8))
		{
		case 0x00:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = rlc(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x01:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = rlc(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x02:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = rlc(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x03:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = rlc(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x04:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = rlc(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x05:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = rlc(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x06:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rlc(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x07:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = rlc(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x08:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = rrc(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x09:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = rrc(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = rrc(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = rrc(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = rrc(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = rrc(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rrc(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x0f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = rrc(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x10:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = rl(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x11:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = rl(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x12:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = rl(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x13:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = rl(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x14:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = rl(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x15:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = rl(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x16:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rl(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x17:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = rl(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x18:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = rr(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x19:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = rr(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = rr(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = rr(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = rr(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = rr(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = rr(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x1f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = rr(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x20:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = sla(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x21:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = sla(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x22:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = sla(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x23:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = sla(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x24:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = sla(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x25:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = sla(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x26:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sla(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x27:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = sla(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x28:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = sra(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x29:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = sra(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = sra(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = sra(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = sra(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = sra(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sra(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x2f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = sra(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x30:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = sll(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x31:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = sll(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x32:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = sll(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x33:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = sll(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x34:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = sll(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x35:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = sll(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x36:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = sll(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x37:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = sll(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x38:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = srl(TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x39:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = srl(TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = srl(TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = srl(TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = srl(TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = srl(TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = srl(TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x3f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = srl(TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x40:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x41:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x42:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x43:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x44:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x45:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x46:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(0, TDAT8);
		}
			return;
		case 0x47:
		{
			m_ref = 0xfe4600;
			goto process;
		}
			return;
		case 0x48:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x49:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x4a:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x4b:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x4c:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x4d:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x4e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(1, TDAT8);
		}
			return;
		case 0x4f:
		{
			m_ref = 0xfe4e00;
			goto process;
		}
			return;
		case 0x50:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x51:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x52:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x53:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x54:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x55:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x56:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(2, TDAT8);
		}
			return;
		case 0x57:
		{
			m_ref = 0xfe5600;
			goto process;
		}
			return;
		case 0x58:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x59:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x5a:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x5b:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x5c:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x5d:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x5e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(3, TDAT8);
		}
			return;
		case 0x5f:
		{
			m_ref = 0xfe5e00;
			goto process;
		}
			return;
		case 0x60:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x61:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x62:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x63:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x64:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x65:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x66:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(4, TDAT8);
		}
			return;
		case 0x67:
		{
			m_ref = 0xfe6600;
			goto process;
		}
			return;
		case 0x68:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x69:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x6a:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x6b:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x6c:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x6d:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x6e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(5, TDAT8);
		}
			return;
		case 0x6f:
		{
			m_ref = 0xfe6e00;
			goto process;
		}
			return;
		case 0x70:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x71:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x72:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x73:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x74:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x75:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x76:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(6, TDAT8);
		}
			return;
		case 0x77:
		{
			m_ref = 0xfe7600;
			goto process;
		}
			return;
		case 0x78:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x79:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x7a:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x7b:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x7c:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x7d:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x7e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			bit_xy(7, TDAT8);
		}
			return;
		case 0x7f:
		{
			m_ref = 0xfe7e00;
			goto process;
		}
			return;
		case 0x80:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(0, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x81:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(0, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x82:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(0, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x83:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(0, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x84:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(0, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x85:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(0, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x86:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(0, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x87:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(0, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x88:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(1, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x89:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(1, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(1, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(1, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(1, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(1, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(1, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x8f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(1, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x90:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(2, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x91:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(2, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x92:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(2, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x93:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(2, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x94:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(2, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x95:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(2, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x96:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(2, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x97:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(2, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x98:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(3, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x99:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(3, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9a:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(3, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9b:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(3, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9c:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(3, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9d:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(3, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9e:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(3, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0x9f:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(3, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(4, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(4, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(4, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(4, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(4, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(4, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(4, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(4, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(5, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xa9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(5, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xaa:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(5, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xab:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(5, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xac:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(5, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xad:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(5, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xae:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(5, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xaf:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(5, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(6, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(6, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(6, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(6, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(6, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(6, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(6, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(6, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = res(7, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xb9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = res(7, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xba:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = res(7, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbb:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = res(7, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbc:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = res(7, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbd:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = res(7, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbe:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = res(7, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xbf:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = res(7, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(0, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(0, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(0, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(0, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(0, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(0, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(0, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(0, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(1, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xc9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(1, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xca:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(1, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xcb:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(1, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xcc:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(1, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xcd:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(1, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xce:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(1, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xcf:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(1, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(2, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(2, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(2, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(2, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(2, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(2, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(2, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(2, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(3, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xd9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(3, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xda:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(3, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xdb:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(3, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xdc:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(3, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xdd:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(3, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xde:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(3, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xdf:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(3, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(4, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(4, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(4, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(4, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(4, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(4, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(4, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(4, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(5, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xe9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(5, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xea:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(5, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xeb:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(5, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xec:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(5, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xed:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(5, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xee:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(5, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xef:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(5, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf0:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(6, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf1:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(6, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf2:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(6, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf3:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(6, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf4:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(6, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf5:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(6, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf6:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(6, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf7:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(6, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf8:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			B = set(7, TDAT8);
			TDAT8 = B;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xf9:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			C = set(7, TDAT8);
			TDAT8 = C;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xfa:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			D = set(7, TDAT8);
			TDAT8 = D;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xfb:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			E = set(7, TDAT8);
			TDAT8 = E;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xfc:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			H = set(7, TDAT8);
			TDAT8 = H;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xfd:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			L = set(7, TDAT8);
			TDAT8 = L;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xfe:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			TDAT8 = set(7, TDAT8);
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		case 0xff:
		{
			TDAT8 = data_read(m_ea); m_icount -= m_mreq_cycles;
			m_icount -= 1;
			A = set(7, TDAT8);
			TDAT8 = A;
			data_write(m_ea, TDAT8); m_icount -= m_mreq_cycles;
		}
			return;
		}
		return;
	}
}

inline void Z80::take_nmi()
{
	// Check if processor was halted
	leave_halt();
	if (HAS_LDAIR_QUIRK)
		// reset parity flag after LD A,I or LD A,R
		if (get_service_attention<SA_AFTER_LDAIR>()) m_f.pv_val = !0;
	m_iff1 = 0;
	m_r++;
	m_icount -= 5;
	SP--;
	stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
	SP--;
	stack_write(SP, PC); m_icount -= m_mreq_cycles;
	PC = 0x0066;
	WZ = PC;
	set_service_attention<SA_NMI_PENDING, 0>();
}

inline void Z80::take_interrupt()
{
	// check if processor was halted
	leave_halt();
	// clear both interrupt flip flops
	m_iff1 = m_iff2 = 0;
	// say hi
	// Not precise in all cases. z80 must finish current instruction (NOP) to reach this state - in such case frame timings are shifter from cb event if calculated based on it.
	m_r++;
	;
	// 'interrupt latency' cycles
	m_icount -= 2;
	// Interrupt mode 2. Call [i:databyte]
	if (m_im == 2) {
		// Zilog's datasheet claims that "the least-significant bit must be a zero."
		// However, experiments have confirmed that IM 2 vectors do not have to be
		// even, and all 8 bits will be used; even $FF is handled normally.
		// CALL opcode timing
		m_icount -= 5;
	SP--;
	stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
	SP--;
	stack_write(SP, PC); m_icount -= m_mreq_cycles;
		m_tmp_irq_vector = (m_tmp_irq_vector & 0xff) | (m_i << 8);
	TDAT_L = data_read(m_tmp_irq_vector); m_icount -= m_mreq_cycles;
	TDAT_H = data_read(m_tmp_irq_vector+1); m_icount -= m_mreq_cycles;
		PC = TDAT;
	} else if (m_im == 1) {
		// Interrupt mode 1. RST 38h
		// RST $38
		m_icount -= 5;
	SP--;
	stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
	SP--;
	stack_write(SP, PC); m_icount -= m_mreq_cycles;
		PC = 0x0038;
	} else {
		/* Interrupt mode 0. We check for CALL and JP instructions,
		   if neither of these were found we assume a 1 byte opcode
		   was placed on the databus */
		// check for nop
		if (m_tmp_irq_vector != 0x00) {
			if ((m_tmp_irq_vector & 0xff0000) == 0xcd0000) {
				// CALL $xxxx cycles
				m_icount -= 11;
	SP--;
	stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
	SP--;
	stack_write(SP, PC); m_icount -= m_mreq_cycles;
				PC = m_tmp_irq_vector & 0xffff;
			} else if ((m_tmp_irq_vector & 0xff0000) == 0xc30000) {
				// JP $xxxx cycles
				m_icount -= 10;
				PC = m_tmp_irq_vector & 0xffff;
			} else if ((m_tmp_irq_vector & 0xc7) == 0xc7) {
				// RST $xx cycles
				m_icount -= 5;
	SP--;
	stack_write(SP, PC >> 8); m_icount -= m_mreq_cycles;
	SP--;
	stack_write(SP, PC); m_icount -= m_mreq_cycles;
				PC = m_tmp_irq_vector & 0x0038;
			} else if (m_tmp_irq_vector == 0xfb) {
				// EI cycles
				m_icount -= 4;
				ei();
			} else {
			}
		}
	}
	WZ = PC;
	if (HAS_LDAIR_QUIRK)
		// reset parity flag after LD A,I or LD A,R
		if (get_service_attention<SA_AFTER_LDAIR>()) m_f.pv_val = !0;
}
