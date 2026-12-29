// license:BSD-3-Clause
// copyright-holders:Nathan Woods, Olivier Galibert
// Made by tools/import_m6809.py from MAME, see third_party/mame. Do not edit.
case 0:	goto MAIN;
	case 1:	goto INTERRUPT_VECTOR;
	case 3:	goto NEG8;
	case 4:	goto XNC8;
	case 5:	goto COM8;
	case 6:	goto LSR8;
	case 7:	goto ROR8;
	case 8:	goto ASR8;
	case 9:	goto ASL8;
	case 10:	goto ROL8;
	case 11:	goto DEC8;
	case 12:	goto XDEC8;
	case 13:	goto INC8;
	case 14:	goto TST8;
	case 15:	goto JMP;
	case 16:	goto CLR8;
	case 17:	goto LEA_xy;
	case 18:	goto LEA_us;
	case 19:	goto SUB8;
	case 20:	goto CMP8;
	case 21:	goto SBC8;
	case 22:	goto SUB16;
	case 23:	goto AND8;
	case 24:	goto BIT8;
	case 25:	goto LD8;
	case 26:	goto ST8;
	case 27:	goto EOR8;
	case 28:	goto ADC8;
	case 29:	goto OR8;
	case 30:	goto ADD8;
	case 31:	goto CMP16;
	case 32:	goto JSR;
	case 33:	goto LD16;
	case 34:	goto ST16;
	case 35:	goto ADD16;
	case 37:	goto XADD16;
	case 42:	goto state_42;
	case 46:	goto state_46;
	case 50:	goto state_50;
	case 147:	goto state_147;
	case 161:	goto state_161;
	case 164:	goto state_164;
	case 233:	goto state_233;
	case 241:	goto state_241;
	case 247:	goto state_247;
	default:

		break;

// license:BSD-3-Clause
// copyright-holders:Nathan Woods
MAIN:
	// check interrupt lines
	switch(get_pending_interrupt())
	{
		case VECTOR_NMI:    goto NMI;
		case VECTOR_FIRQ:   goto FIRQ;
		case VECTOR_IRQ:    goto IRQ;
	}

	// debugger hook
	m_ppc = m_pc;

DISPATCH01:
	// opcode fetch
	m_opcode = read_opcode();


EXECUTE01:
	// dispatch opcode
	switch(m_opcode)
	{
		case 0x00:  case 0x01:
			push_state(3);	// NEG8
			goto DIRECT;
		case 0x02:
			push_state(4);	// XNC8
			goto DIRECT;
		case 0x03:
			push_state(5);	// COM8
			goto DIRECT;
		case 0x04:  case 0x05:
			push_state(6);	// LSR8
			goto DIRECT;
		case 0x06:
			push_state(7);	// ROR8
			goto DIRECT;
		case 0x07:
			push_state(8);	// ASR8
			goto DIRECT;
		case 0x08:
			push_state(9);	// ASL8
			goto DIRECT;
		case 0x09:
			push_state(10);	// ROL8
			goto DIRECT;
		case 0x0A:
			push_state(11);	// DEC8
			goto DIRECT;
		case 0x0B:
			push_state(12);	// XDEC8
			goto DIRECT;
		case 0x0C:
			push_state(13);	// INC8
			goto DIRECT;
		case 0x0D:
			push_state(14);	// TST8
			goto DIRECT;
		case 0x0E:
			push_state(15);	// JMP
			goto DIRECT;
		case 0x0F:
			push_state(16);	// CLR8
			goto DIRECT;

		case 0x10:
			goto DISPATCH10;
		case 0x11:
			goto DISPATCH11;
		case 0x12:
			goto NOP;
		case 0x13:
			goto SYNC;
		case 0x14:  case 0x15:
			goto FREERUN;
		case 0x16:              set_cond(true);                     goto LBRANCH;
		case 0x17:
			goto LBSR;
		case 0x18:
			goto X18;
		case 0x19:
			goto DAA;
		case 0x1A:                                      set_imm();  goto ORCC;
		case 0x1B:
			goto NOP;
		case 0x1C:                                      set_imm();  goto ANDCC;
		case 0x1D:
			goto SEX;
		case 0x1E:
			goto EXG;
		case 0x1F:
			goto TFR;

		case 0x20:              set_cond(true);                     goto BRANCH;
		case 0x21:              set_cond(false);                    goto BRANCH;
		case 0x22:              set_cond(cond_hi());                goto BRANCH;
		case 0x23:              set_cond(!cond_hi());               goto BRANCH;
		case 0x24:              set_cond(cond_cc());                goto BRANCH;
		case 0x25:              set_cond(!cond_cc());               goto BRANCH;
		case 0x26:              set_cond(cond_ne());                goto BRANCH;
		case 0x27:              set_cond(!cond_ne());               goto BRANCH;
		case 0x28:              set_cond(cond_vc());                goto BRANCH;
		case 0x29:              set_cond(!cond_vc());               goto BRANCH;
		case 0x2A:              set_cond(cond_pl());                goto BRANCH;
		case 0x2B:              set_cond(!cond_pl());               goto BRANCH;
		case 0x2C:              set_cond(cond_ge());                goto BRANCH;
		case 0x2D:              set_cond(!cond_ge());               goto BRANCH;
		case 0x2E:              set_cond(cond_gt());                goto BRANCH;
		case 0x2F:              set_cond(!cond_gt());               goto BRANCH;

		case 0x30:              set_regop16(m_x);       push_state(17);	// LEA_xy
goto INDEXED;
		case 0x31:              set_regop16(m_y);       push_state(17);	// LEA_xy
goto INDEXED;
		case 0x32:              set_regop16(m_s);       push_state(18);	// LEA_us
goto INDEXED;
		case 0x33:              set_regop16(m_u);       push_state(18);	// LEA_us
goto INDEXED;
		case 0x34:
			goto PSHS;
		case 0x35:
			goto PULS;
		case 0x36:
			goto PSHU;
		case 0x37:
			goto PULU;
		case 0x38:                                      set_imm();  goto XANDCC;
		case 0x39:
			goto RTS;
		case 0x3A:
			goto ABX;
		case 0x3B:
			goto RTI;
		case 0x3C:
			goto CWAI;
		case 0x3D:
			goto MUL;
		case 0x3E:
			goto XRES;
		case 0x3F:
			goto SWI;

		case 0x40:  case 0x41:                          set_a();    goto NEG8;
		case 0x42:                                      set_a();    goto XNC8;
		case 0x43:                                      set_a();    goto COM8;
		case 0x44:  case 0x45:                          set_a();    goto LSR8;
		case 0x46:                                      set_a();    goto ROR8;
		case 0x47:                                      set_a();    goto ASR8;
		case 0x48:                                      set_a();    goto ASL8;
		case 0x49:                                      set_a();    goto ROL8;
		case 0x4A:                                      set_a();    goto DEC8;
		case 0x4B:                                      set_a();    goto XDEC8;
		case 0x4C:                                      set_a();    goto INC8;
		case 0x4D:                                      set_a();    goto TST8;
		case 0x4E:                                      set_a();    goto XCLR8;
		case 0x4F:                                      set_a();    goto CLR8;

		case 0x50:  case 0x51:                          set_b();    goto NEG8;
		case 0x52:                                      set_b();    goto XNC8;
		case 0x53:                                      set_b();    goto COM8;
		case 0x54:  case 0x55:                          set_b();    goto LSR8;
		case 0x56:                                      set_b();    goto ROR8;
		case 0x57:                                      set_b();    goto ASR8;
		case 0x58:                                      set_b();    goto ASL8;
		case 0x59:                                      set_b();    goto ROL8;
		case 0x5A:                                      set_b();    goto DEC8;
		case 0x5B:                                      set_b();    goto XDEC8;
		case 0x5C:                                      set_b();    goto INC8;
		case 0x5D:                                      set_b();    goto TST8;
		case 0x5E:                                      set_b();    goto XCLR8;
		case 0x5F:                                      set_b();    goto CLR8;

		case 0x60:  case 0x61:
			push_state(3);	// NEG8
			goto INDEXED;
		case 0x62:
			push_state(4);	// XNC8
			goto INDEXED;
		case 0x63:
			push_state(5);	// COM8
			goto INDEXED;
		case 0x64:  case 0x65:
			push_state(6);	// LSR8
			goto INDEXED;
		case 0x66:
			push_state(7);	// ROR8
			goto INDEXED;
		case 0x67:
			push_state(8);	// ASR8
			goto INDEXED;
		case 0x68:
			push_state(9);	// ASL8
			goto INDEXED;
		case 0x69:
			push_state(10);	// ROL8
			goto INDEXED;
		case 0x6A:
			push_state(11);	// DEC8
			goto INDEXED;
		case 0x6B:
			push_state(12);	// XDEC8
			goto INDEXED;
		case 0x6C:
			push_state(13);	// INC8
			goto INDEXED;
		case 0x6D:
			push_state(14);	// TST8
			goto INDEXED;
		case 0x6E:
			push_state(15);	// JMP
			goto INDEXED;
		case 0x6F:
			push_state(16);	// CLR8
			goto INDEXED;

		case 0x70:  case 0x71:
			push_state(3);	// NEG8
			goto EXTENDED;
		case 0x72:
			push_state(4);	// XNC8
			goto EXTENDED;
		case 0x73:
			push_state(5);	// COM8
			goto EXTENDED;
		case 0x74:  case 0x75:
			push_state(6);	// LSR8
			goto EXTENDED;
		case 0x76:
			push_state(7);	// ROR8
			goto EXTENDED;
		case 0x77:
			push_state(8);	// ASR8
			goto EXTENDED;
		case 0x78:
			push_state(9);	// ASL8
			goto EXTENDED;
		case 0x79:
			push_state(10);	// ROL8
			goto EXTENDED;
		case 0x7A:
			push_state(11);	// DEC8
			goto EXTENDED;
		case 0x7B:
			push_state(12);	// XDEC8
			goto EXTENDED;
		case 0x7C:
			push_state(13);	// INC8
			goto EXTENDED;
		case 0x7D:
			push_state(14);	// TST8
			goto EXTENDED;
		case 0x7E:
			push_state(15);	// JMP
			goto EXTENDED;
		case 0x7F:
			push_state(16);	// CLR8
			goto EXTENDED;

		case 0x80:              set_regop8(m_q.r.a);    set_imm();  goto SUB8;
		case 0x81:              set_regop8(m_q.r.a);    set_imm();  goto CMP8;
		case 0x82:              set_regop8(m_q.r.a);    set_imm();  goto SBC8;
		case 0x83:              set_regop16(m_q.p.d);   set_imm();  goto SUB16;
		case 0x84:              set_regop8(m_q.r.a);    set_imm();  goto AND8;
		case 0x85:              set_regop8(m_q.r.a);    set_imm();  goto BIT8;
		case 0x86:              set_regop8(m_q.r.a);    set_imm();  goto LD8;
		case 0x87:              set_regop8(m_q.r.a);    set_imm();  goto XST8;
		case 0x88:              set_regop8(m_q.r.a);    set_imm();  goto EOR8;
		case 0x89:              set_regop8(m_q.r.a);    set_imm();  goto ADC8;
		case 0x8A:              set_regop8(m_q.r.a);    set_imm();  goto OR8;
		case 0x8B:              set_regop8(m_q.r.a);    set_imm();  goto ADD8;
		case 0x8C:              set_regop16(m_x);       set_imm();  goto CMP16;
		case 0x8D:
			goto BSR;
		case 0x8E:              set_regop16(m_x);       set_imm();  goto LD16;
		case 0x8F:              set_regop16(m_x);       set_imm();  goto XST16;

		case 0x90:              set_regop8(m_q.r.a);    push_state(19);	// SUB8
goto DIRECT;
		case 0x91:              set_regop8(m_q.r.a);    push_state(20);	// CMP8
goto DIRECT;
		case 0x92:              set_regop8(m_q.r.a);    push_state(21);	// SBC8
goto DIRECT;
		case 0x93:              set_regop16(m_q.p.d);   push_state(22);	// SUB16
goto DIRECT;
		case 0x94:              set_regop8(m_q.r.a);    push_state(23);	// AND8
goto DIRECT;
		case 0x95:              set_regop8(m_q.r.a);    push_state(24);	// BIT8
goto DIRECT;
		case 0x96:              set_regop8(m_q.r.a);    push_state(25);	// LD8
goto DIRECT;
		case 0x97:              set_regop8(m_q.r.a);    push_state(26);	// ST8
goto DIRECT;
		case 0x98:              set_regop8(m_q.r.a);    push_state(27);	// EOR8
goto DIRECT;
		case 0x99:              set_regop8(m_q.r.a);    push_state(28);	// ADC8
goto DIRECT;
		case 0x9A:              set_regop8(m_q.r.a);    push_state(29);	// OR8
goto DIRECT;
		case 0x9B:              set_regop8(m_q.r.a);    push_state(30);	// ADD8
goto DIRECT;
		case 0x9C:              set_regop16(m_x);       push_state(31);	// CMP16
goto DIRECT;
		case 0x9D:
			push_state(32);	// JSR
			goto DIRECT;
		case 0x9E:              set_regop16(m_x);       push_state(33);	// LD16
goto DIRECT;
		case 0x9F:              set_regop16(m_x);       push_state(34);	// ST16
goto DIRECT;

		case 0xA0:              set_regop8(m_q.r.a);    push_state(19);	// SUB8
goto INDEXED;
		case 0xA1:              set_regop8(m_q.r.a);    push_state(20);	// CMP8
goto INDEXED;
		case 0xA2:              set_regop8(m_q.r.a);    push_state(21);	// SBC8
goto INDEXED;
		case 0xA3:              set_regop16(m_q.p.d);   push_state(22);	// SUB16
goto INDEXED;
		case 0xA4:              set_regop8(m_q.r.a);    push_state(23);	// AND8
goto INDEXED;
		case 0xA5:              set_regop8(m_q.r.a);    push_state(24);	// BIT8
goto INDEXED;
		case 0xA6:              set_regop8(m_q.r.a);    push_state(25);	// LD8
goto INDEXED;
		case 0xA7:              set_regop8(m_q.r.a);    push_state(26);	// ST8
goto INDEXED;
		case 0xA8:              set_regop8(m_q.r.a);    push_state(27);	// EOR8
goto INDEXED;
		case 0xA9:              set_regop8(m_q.r.a);    push_state(28);	// ADC8
goto INDEXED;
		case 0xAA:              set_regop8(m_q.r.a);    push_state(29);	// OR8
goto INDEXED;
		case 0xAB:              set_regop8(m_q.r.a);    push_state(30);	// ADD8
goto INDEXED;
		case 0xAC:              set_regop16(m_x);       push_state(31);	// CMP16
goto INDEXED;
		case 0xAD:
			push_state(32);	// JSR
			goto INDEXED;
		case 0xAE:              set_regop16(m_x);       push_state(33);	// LD16
goto INDEXED;
		case 0xAF:              set_regop16(m_x);       push_state(34);	// ST16
goto INDEXED;

		case 0xB0:              set_regop8(m_q.r.a);    push_state(19);	// SUB8
goto EXTENDED;
		case 0xB1:              set_regop8(m_q.r.a);    push_state(20);	// CMP8
goto EXTENDED;
		case 0xB2:              set_regop8(m_q.r.a);    push_state(21);	// SBC8
goto EXTENDED;
		case 0xB3:              set_regop16(m_q.p.d);   push_state(22);	// SUB16
goto EXTENDED;
		case 0xB4:              set_regop8(m_q.r.a);    push_state(23);	// AND8
goto EXTENDED;
		case 0xB5:              set_regop8(m_q.r.a);    push_state(24);	// BIT8
goto EXTENDED;
		case 0xB6:              set_regop8(m_q.r.a);    push_state(25);	// LD8
goto EXTENDED;
		case 0xB7:              set_regop8(m_q.r.a);    push_state(26);	// ST8
goto EXTENDED;
		case 0xB8:              set_regop8(m_q.r.a);    push_state(27);	// EOR8
goto EXTENDED;
		case 0xB9:              set_regop8(m_q.r.a);    push_state(28);	// ADC8
goto EXTENDED;
		case 0xBA:              set_regop8(m_q.r.a);    push_state(29);	// OR8
goto EXTENDED;
		case 0xBB:              set_regop8(m_q.r.a);    push_state(30);	// ADD8
goto EXTENDED;
		case 0xBC:              set_regop16(m_x);       push_state(31);	// CMP16
goto EXTENDED;
		case 0xBD:
			push_state(32);	// JSR
			goto EXTENDED;
		case 0xBE:              set_regop16(m_x);       push_state(33);	// LD16
goto EXTENDED;
		case 0xBF:              set_regop16(m_x);       push_state(34);	// ST16
goto EXTENDED;

		case 0xC0:              set_regop8(m_q.r.b);    set_imm();  goto SUB8;
		case 0xC1:              set_regop8(m_q.r.b);    set_imm();  goto CMP8;
		case 0xC2:              set_regop8(m_q.r.b);    set_imm();  goto SBC8;
		case 0xC3:              set_regop16(m_q.p.d);   set_imm();  goto ADD16;
		case 0xC4:              set_regop8(m_q.r.b);    set_imm();  goto AND8;
		case 0xC5:              set_regop8(m_q.r.b);    set_imm();  goto BIT8;
		case 0xC6:              set_regop8(m_q.r.b);    set_imm();  goto LD8;
		case 0xC7:              set_regop8(m_q.r.b);    set_imm();  goto XST8;
		case 0xC8:              set_regop8(m_q.r.b);    set_imm();  goto EOR8;
		case 0xC9:              set_regop8(m_q.r.b);    set_imm();  goto ADC8;
		case 0xCA:              set_regop8(m_q.r.b);    set_imm();  goto OR8;
		case 0xCB:              set_regop8(m_q.r.b);    set_imm();  goto ADD8;
		case 0xCC:              set_regop16(m_q.p.d);   set_imm();  goto LD16;
		case 0xCD:
			goto FREERUN;
		case 0xCE:              set_regop16(m_u);       set_imm();  goto LD16;
		case 0xCF:              set_regop16(m_u);       set_imm();  goto XST16;

		case 0xD0:              set_regop8(m_q.r.b);    push_state(19);	// SUB8
goto DIRECT;
		case 0xD1:              set_regop8(m_q.r.b);    push_state(20);	// CMP8
goto DIRECT;
		case 0xD2:              set_regop8(m_q.r.b);    push_state(21);	// SBC8
goto DIRECT;
		case 0xD3:              set_regop16(m_q.p.d);   push_state(35);	// ADD16
goto DIRECT;
		case 0xD4:              set_regop8(m_q.r.b);    push_state(23);	// AND8
goto DIRECT;
		case 0xD5:              set_regop8(m_q.r.b);    push_state(24);	// BIT8
goto DIRECT;
		case 0xD6:              set_regop8(m_q.r.b);    push_state(25);	// LD8
goto DIRECT;
		case 0xD7:              set_regop8(m_q.r.b);    push_state(26);	// ST8
goto DIRECT;
		case 0xD8:              set_regop8(m_q.r.b);    push_state(27);	// EOR8
goto DIRECT;
		case 0xD9:              set_regop8(m_q.r.b);    push_state(28);	// ADC8
goto DIRECT;
		case 0xDA:              set_regop8(m_q.r.b);    push_state(29);	// OR8
goto DIRECT;
		case 0xDB:              set_regop8(m_q.r.b);    push_state(30);	// ADD8
goto DIRECT;
		case 0xDC:              set_regop16(m_q.p.d);   push_state(33);	// LD16
goto DIRECT;
		case 0xDD:              set_regop16(m_q.p.d);   push_state(34);	// ST16
goto DIRECT;
		case 0xDE:              set_regop16(m_u);       push_state(33);	// LD16
goto DIRECT;
		case 0xDF:              set_regop16(m_u);       push_state(34);	// ST16
goto DIRECT;

		case 0xE0:              set_regop8(m_q.r.b);    push_state(19);	// SUB8
goto INDEXED;
		case 0xE1:              set_regop8(m_q.r.b);    push_state(20);	// CMP8
goto INDEXED;
		case 0xE2:              set_regop8(m_q.r.b);    push_state(21);	// SBC8
goto INDEXED;
		case 0xE3:              set_regop16(m_q.p.d);   push_state(35);	// ADD16
goto INDEXED;
		case 0xE4:              set_regop8(m_q.r.b);    push_state(23);	// AND8
goto INDEXED;
		case 0xE5:              set_regop8(m_q.r.b);    push_state(24);	// BIT8
goto INDEXED;
		case 0xE6:              set_regop8(m_q.r.b);    push_state(25);	// LD8
goto INDEXED;
		case 0xE7:              set_regop8(m_q.r.b);    push_state(26);	// ST8
goto INDEXED;
		case 0xE8:              set_regop8(m_q.r.b);    push_state(27);	// EOR8
goto INDEXED;
		case 0xE9:              set_regop8(m_q.r.b);    push_state(28);	// ADC8
goto INDEXED;
		case 0xEA:              set_regop8(m_q.r.b);    push_state(29);	// OR8
goto INDEXED;
		case 0xEB:              set_regop8(m_q.r.b);    push_state(30);	// ADD8
goto INDEXED;
		case 0xEC:              set_regop16(m_q.p.d);   push_state(33);	// LD16
goto INDEXED;
		case 0xED:              set_regop16(m_q.p.d);   push_state(34);	// ST16
goto INDEXED;
		case 0xEE:              set_regop16(m_u);       push_state(33);	// LD16
goto INDEXED;
		case 0xEF:              set_regop16(m_u);       push_state(34);	// ST16
goto INDEXED;

		case 0xF0:              set_regop8(m_q.r.b);    push_state(19);	// SUB8
goto EXTENDED;
		case 0xF1:              set_regop8(m_q.r.b);    push_state(20);	// CMP8
goto EXTENDED;
		case 0xF2:              set_regop8(m_q.r.b);    push_state(21);	// SBC8
goto EXTENDED;
		case 0xF3:              set_regop16(m_q.p.d);   push_state(35);	// ADD16
goto EXTENDED;
		case 0xF4:              set_regop8(m_q.r.b);    push_state(23);	// AND8
goto EXTENDED;
		case 0xF5:              set_regop8(m_q.r.b);    push_state(24);	// BIT8
goto EXTENDED;
		case 0xF6:              set_regop8(m_q.r.b);    push_state(25);	// LD8
goto EXTENDED;
		case 0xF7:              set_regop8(m_q.r.b);    push_state(26);	// ST8
goto EXTENDED;
		case 0xF8:              set_regop8(m_q.r.b);    push_state(27);	// EOR8
goto EXTENDED;
		case 0xF9:              set_regop8(m_q.r.b);    push_state(28);	// ADC8
goto EXTENDED;
		case 0xFA:              set_regop8(m_q.r.b);    push_state(29);	// OR8
goto EXTENDED;
		case 0xFB:              set_regop8(m_q.r.b);    push_state(30);	// ADD8
goto EXTENDED;
		case 0xFC:              set_regop16(m_q.p.d);   push_state(33);	// LD16
goto EXTENDED;
		case 0xFD:              set_regop16(m_q.p.d);   push_state(34);	// ST16
goto EXTENDED;
		case 0xFE:              set_regop16(m_u);       push_state(33);	// LD16
goto EXTENDED;
		case 0xFF:              set_regop16(m_u);       push_state(34);	// ST16
goto EXTENDED;
		default:
			goto ILLEGAL;
	}
	return;

DISPATCH10:
	m_opcode = read_opcode();
	switch(m_opcode)
	{
		case 0x10:
			goto DISPATCH10;
		case 0x11:
			goto DISPATCH10;

		case 0x20:              set_cond(true);                     goto LBRANCH;
		case 0x21:              set_cond(false);                    goto LBRANCH;
		case 0x22:              set_cond(cond_hi());                goto LBRANCH;
		case 0x23:              set_cond(!cond_hi());               goto LBRANCH;
		case 0x24:              set_cond(cond_cc());                goto LBRANCH;
		case 0x25:              set_cond(!cond_cc());               goto LBRANCH;
		case 0x26:              set_cond(cond_ne());                goto LBRANCH;
		case 0x27:              set_cond(!cond_ne());               goto LBRANCH;
		case 0x28:              set_cond(cond_vc());                goto LBRANCH;
		case 0x29:              set_cond(!cond_vc());               goto LBRANCH;
		case 0x2A:              set_cond(cond_pl());                goto LBRANCH;
		case 0x2B:              set_cond(!cond_pl());               goto LBRANCH;
		case 0x2C:              set_cond(cond_ge());                goto LBRANCH;
		case 0x2D:              set_cond(!cond_ge());               goto LBRANCH;
		case 0x2E:              set_cond(cond_gt());                goto LBRANCH;
		case 0x2F:              set_cond(!cond_gt());               goto LBRANCH;

		case 0x3E:
			goto XSWI2;
		case 0x3F:
			goto SWI2;

		case 0x83:              set_regop16(m_q.p.d);   set_imm();  goto CMP16;
		case 0x87:              set_regop8(m_q.r.a);    set_imm();  goto XST8;
		case 0x8C:              set_regop16(m_y);       set_imm();  goto CMP16;
		case 0x8E:              set_regop16(m_y);       set_imm();  goto LD16;
		case 0x8F:              set_regop16(m_y);       set_imm();  goto XST16;

		case 0x93:              set_regop16(m_q.p.d);   push_state(31);	// CMP16
goto DIRECT;
		case 0x9C:              set_regop16(m_y);       push_state(31);	// CMP16
goto DIRECT;
		case 0x9E:              set_regop16(m_y);       push_state(33);	// LD16
goto DIRECT;
		case 0x9F:              set_regop16(m_y);       push_state(34);	// ST16
goto DIRECT;

		case 0xA3:              set_regop16(m_q.p.d);   push_state(31);	// CMP16
goto INDEXED;
		case 0xAC:              set_regop16(m_y);       push_state(31);	// CMP16
goto INDEXED;
		case 0xAE:              set_regop16(m_y);       push_state(33);	// LD16
goto INDEXED;
		case 0xAF:              set_regop16(m_y);       push_state(34);	// ST16
goto INDEXED;

		case 0xB3:              set_regop16(m_q.p.d);   push_state(31);	// CMP16
goto EXTENDED;
		case 0xBC:              set_regop16(m_y);       push_state(31);	// CMP16
goto EXTENDED;
		case 0xBE:              set_regop16(m_y);       push_state(33);	// LD16
goto EXTENDED;
		case 0xBF:              set_regop16(m_y);       push_state(34);	// ST16
goto EXTENDED;

		case 0xC3:              set_regop16(m_q.p.d);   set_imm();  goto XADD16;
		case 0xC7:              set_regop8(m_q.r.b);    set_imm();  goto XST8;
		case 0xCE:              set_regop16(m_s);       set_imm();  goto LD16;
		case 0xCF:              set_regop16(m_s);       set_imm();  goto XST16;

		case 0xD3:              set_regop16(m_q.p.d);   push_state(37);	// XADD16
goto DIRECT;
		case 0xDE:              set_regop16(m_s);       push_state(33);	// LD16
goto DIRECT;
		case 0xDF:              set_regop16(m_s);       push_state(34);	// ST16
goto DIRECT;

		case 0xE3:              set_regop16(m_q.p.d);   push_state(37);	// XADD16
goto INDEXED;
		case 0xEE:              set_regop16(m_s);       push_state(33);	// LD16
goto INDEXED;
		case 0xEF:              set_regop16(m_s);       push_state(34);	// ST16
goto INDEXED;

		case 0xF3:              set_regop16(m_q.p.d);   push_state(37);	// XADD16
goto EXTENDED;
		case 0xFE:              set_regop16(m_s);       push_state(33);	// LD16
goto EXTENDED;
		case 0xFF:              set_regop16(m_s);       push_state(34);	// ST16
goto EXTENDED;

		// Undefined page 2/3 opcodes execute as page 1, discarding the prefix
		default:                                                    goto EXECUTE01;
	}
	return;

DISPATCH11:
	m_opcode = read_opcode();
	switch(m_opcode)
	{
		case 0x10:
			goto DISPATCH11;
		case 0x11:
			goto DISPATCH11;

		case 0x3E:
			goto XFIRQ;
		case 0x3F:
			goto SWI3;
		case 0x83:              set_regop16(m_u);       set_imm();  goto CMP16;
		case 0x8C:              set_regop16(m_s);       set_imm();  goto CMP16;
		case 0x87:              set_regop8(m_q.r.a);    set_imm();  goto XST8;
		case 0x8F:              set_regop16(m_x);       set_imm();  goto XST16;
		case 0x93:              set_regop16(m_u);       push_state(31);	// CMP16
goto DIRECT;
		case 0x9C:              set_regop16(m_s);       push_state(31);	// CMP16
goto DIRECT;
		case 0xC3:              set_regop16(m_u);       set_imm();  goto XADD16;
		case 0xC7:              set_regop8(m_q.r.b);    set_imm();  goto XST8;
		case 0xCF:              set_regop16(m_u);       set_imm();  goto XST16;
		case 0xA3:              set_regop16(m_u);       push_state(31);	// CMP16
goto INDEXED;
		case 0xAC:              set_regop16(m_s);       push_state(31);	// CMP16
goto INDEXED;
		case 0xB3:              set_regop16(m_u);       push_state(31);	// CMP16
goto EXTENDED;
		case 0xBC:              set_regop16(m_s);       push_state(31);	// CMP16
goto EXTENDED;
		case 0xD3:              set_regop16(m_u);       push_state(37);	// XADD16
goto DIRECT;
		case 0xE3:              set_regop16(m_u);       push_state(37);	// XADD16
goto INDEXED;
		case 0xF3:              set_regop16(m_u);       push_state(37);	// XADD16
goto EXTENDED;
		// Undefined page 2/3 opcodes execute as page 1, discarding the prefix
		default:                                                    goto EXECUTE01;
	}
	return;

// license:BSD-3-Clause
// copyright-holders:Nathan Woods
NMI:
	m_nmi_asserted = false;
	dummy_read_opcode_arg(0);
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	m_cc |= CC_E;
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	push_state(42);
	goto PUSH_REGISTERS;
state_42:
	m_cc |= CC_I | CC_F;
	set_ea(VECTOR_NMI);
	goto INTERRUPT_VECTOR;

FIRQ:
	dummy_read_opcode_arg(0);
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	if (firq_saves_entire_state())
	{
		m_cc |= CC_E;
		m_temp.w = entire_state_registers();
	}
	else
	{
		m_cc &= ~CC_E;
		m_temp.w = partial_state_registers();
	}
	set_regop16(m_s);
	push_state(46);
	goto PUSH_REGISTERS;
state_46:
	m_cc |= CC_I | CC_F;
	set_ea(VECTOR_FIRQ);
	goto INTERRUPT_VECTOR;

IRQ:
	dummy_read_opcode_arg(0);
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	m_cc |= CC_E;
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	push_state(50);
	goto PUSH_REGISTERS;
state_50:
	m_cc |= CC_I;
	set_ea(VECTOR_IRQ);
	goto INTERRUPT_VECTOR;

INTERRUPT_VECTOR:
	dummy_vma(1);
	m_pc.b.h = read_vector(0);
	m_pc.b.l = read_vector(1);
	dummy_vma(1);
	return;

NEG8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags(CC_NZVC, (uint8_t)0, m_temp.b.l, -m_temp.b.l);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

COM8:
	m_temp.b.l = read_operand();
	m_cc &= ~CC_V;
	m_cc |= CC_C;
	m_temp.b.l = set_flags(CC_NZ, (uint8_t) ~m_temp.b.l);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

LSR8:
	m_temp.b.l = read_operand();
	m_cc &= ~CC_C;
	m_cc |= (m_temp.b.l & 1) ? CC_C : 0;
	m_temp.b.l = set_flags<uint8_t>(CC_NZ, m_temp.b.l >> 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

ROR8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags<uint8_t>(CC_NZ, rotate_right(m_temp.b.l));
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

ASR8:
	m_temp.b.l = read_operand();
	m_cc &= ~CC_C;
	m_cc |= (m_temp.b.l & 1) ? CC_C : 0;
	m_temp.b.l = set_flags<uint8_t>(CC_NZ, ((int8_t) m_temp.b.l) >> 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

ASL8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags<uint8_t>(CC_NZVC, m_temp.b.l, m_temp.b.l, m_temp.b.l << 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

ROL8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags<uint8_t>(CC_NZV, m_temp.b.l, m_temp.b.l, rotate_left(m_temp.b.l));
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

DEC8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags<uint8_t>(CC_NZV, m_temp.b.l, 1, m_temp.b.l - 1);
	if(!hd6309_native_mode() || !is_register_addressing_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

INC8:
	m_temp.b.l = read_operand();
	m_temp.b.l = set_flags<uint8_t>(CC_NZV, m_temp.b.l, 1, m_temp.b.l + 1);
	if(!hd6309_native_mode() || !is_register_addressing_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

TST8:
	m_temp.b.l = read_operand();
	set_flags(CC_NZV, m_temp.b.l);
	if(!hd6309_native_mode())
	{
		dummy_vma(1);
		;
	}
	if(!is_register_addressing_mode())
	{
		dummy_vma(1);
		;
	}
	return;

JMP:
	m_pc.w = m_ea.w;
	return;

CLR8:
	read_operand();
	m_cc &= ~CC_NZVC;
	m_cc |= CC_Z;
	if(!hd6309_native_mode() || !is_register_addressing_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0);
	return;

NEG16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags(CC_NZVC, (uint16_t)0, m_temp.w, -m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

LSR16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_cc &= ~CC_C;
	m_cc |= (m_temp.w & 1) ? CC_C : 0;
	m_temp.w = set_flags<uint16_t>(CC_NZ, m_temp.w >> 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

ROR16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags<uint16_t>(CC_NZ, rotate_right(m_temp.w));
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

ASR16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_cc &= ~CC_C;
	m_cc |= (m_temp.w & 1) ? CC_C : 0;
	m_temp.w = set_flags<uint16_t>(CC_NZ, ((int16_t) m_temp.w) >> 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

ASL16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags<uint16_t>(CC_NZVC, m_temp.w, m_temp.w, m_temp.w << 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

ROL16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags<uint16_t>(CC_NZV, rotate_left(m_temp.w));
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

DEC16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags<uint16_t>(CC_NZVC, m_temp.w, 1, m_temp.w - 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

INC16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	m_temp.w = set_flags<uint16_t>(CC_NZVC, m_temp.w, 1, m_temp.w + 1);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0, m_temp.b.h);
	write_operand(1, m_temp.b.l);
	return;

TST16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	set_flags(CC_NZV, m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_vma(1);
		;
	}
	if(!is_register_addressing_mode())
	{
		dummy_vma(1);
		;
	}
	return;

CLR16:
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	m_cc &= ~CC_NZVC;
	m_cc |= CC_Z;
	write_operand(0, 0x00);
	write_operand(1, 0x00);
	return;

SUB8:
	m_temp.b.l = read_operand();
	regop8() = set_flags(CC_NZVC, regop8(), m_temp.b.l, regop8() - m_temp.b.l);
	return;

CMP8:
	m_temp.b.l = read_operand();
	set_flags(CC_NZVC, regop8(), m_temp.b.l, regop8() - m_temp.b.l);
	return;

SBC8:
	m_temp.b.l = read_operand();
	regop8() = set_flags(CC_NZVC, regop8(), m_temp.b.l, regop8() - m_temp.b.l - (m_cc & CC_C ? 1 : 0));
	return;

AND8:
	m_cc &= ~CC_V;
	regop8() = set_flags(CC_NZ, (uint8_t)0, regop8(), regop8() & read_operand());
	return;

BIT8:
	m_cc &= ~CC_V;
	set_flags(CC_NZ, (uint8_t)0, regop8(), regop8() & read_operand());
	return;

EOR8:
	m_cc &= ~CC_V;
	regop8() = set_flags(CC_NZ, (uint8_t)0, regop8(), regop8() ^ read_operand());
	return;

ADC8:
	m_temp.b.l = read_operand();
	regop8() = set_flags(add8_sets_h() ? CC_HNZVC : CC_NZVC, regop8(), m_temp.b.l, regop8() + m_temp.b.l + (m_cc & CC_C ? 1 : 0));
	return;

OR8:
	m_cc &= ~CC_V;
	regop8() = set_flags(CC_NZ, (uint8_t)0, regop8(), regop8() | read_operand());
	return;

ADD8:
	m_temp.b.l = read_operand();
	regop8() = set_flags(add8_sets_h() ? CC_HNZVC : CC_NZVC, regop8(), m_temp.b.l, regop8() + m_temp.b.l);
	return;

ADD16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	regop16().w = set_flags(CC_NZVC, regop16().w, m_temp.w, regop16().w + m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

SUB16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	regop16().w = set_flags(CC_NZVC, regop16().w, m_temp.w, regop16().w - m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

CMP16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	set_flags(CC_NZVC, regop16().w, m_temp.w, regop16().w - m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

LD8:
	regop8() = read_operand();
	set_flags(CC_NZV, regop8());
	return;

LD16:
	regop16().b.h = read_operand(0);
	regop16().b.l = read_operand(1);
	set_flags(CC_NZV, regop16().w);
	if (&regop16() == &m_s)
		m_lds_encountered = true;
	return;

ST8:
	write_ea(set_flags(CC_NZV, regop8()));
	return;

ST16:
	write_operand(0, regop16().b.h);
	write_operand(1, regop16().b.l);
	set_flags(CC_NZV, regop16().w);
	return;

NOP:
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

SYNC:
	// SYNC stops processing instructions until an interrupt request happens.
	// This doesn't require the corresponding interrupt to be enabled: if it
	// is disabled, execution continues with the next instruction.
	dummy_read_opcode_arg(0);

	m_state |= SYNCING;
	return;

DAA:
	daa();
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

ORCC:
	m_cc |= read_operand();
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

ANDCC:
	m_cc &= read_operand();
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

SEX:
	m_q.r.d = set_flags<uint16_t>(CC_NZ, (int8_t) m_q.r.b);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

BRANCH:
	m_temp.b.l = read_opcode_arg();
	dummy_vma(1);
	if (branch_taken())
	{
		m_pc.w += (int8_t) m_temp.b.l;
	}
	return;

LBRANCH:
	m_temp.b.h = read_opcode_arg();
	m_temp.b.l = read_opcode_arg();
	dummy_vma(1);
	if (branch_taken())
	{
		m_pc.w += m_temp.w;
		if(!hd6309_native_mode())
		{
			dummy_vma(1);
			;
		}
	}
	return;

BSR:
	m_temp.b.l = read_opcode_arg();
	m_ea.w = m_pc.w + (int8_t) m_temp.b.l;
	dummy_vma(hd6309_native_mode() ? 2 : 3);
	goto GOTO_SUBROUTINE;

LBSR:
	m_temp.b.h = read_opcode_arg();
	m_temp.b.l = read_opcode_arg();
	m_ea.w = m_pc.w + (int16_t) m_temp.w;
	dummy_vma(hd6309_native_mode() ? 2 : 4);
	goto GOTO_SUBROUTINE;

JSR:
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	goto GOTO_SUBROUTINE;

GOTO_SUBROUTINE:
	write_memory(--m_s.w, m_pc.b.l);
	write_memory(--m_s.w, m_pc.b.h);
	m_pc.w = m_ea.w;
	return;

RTS:
	m_temp.w = 0x80; // RTS is equivalent to "PULS PC"
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	set_regop16(m_s);
	goto PULL_REGISTERS;

ABX:
	m_x.w += m_q.r.b;
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		dummy_vma(1);
		;
	}
	return;

MUL:
	mul();
	dummy_read_opcode_arg(0);
	dummy_vma(hd6309_native_mode() ? 8 : 9);
	return;

RTI:
	dummy_read_opcode_arg(0);
	set_regop16(m_s);
	m_cc = read_memory(regop16().w++);// PULS CC
	m_temp.w = ((m_cc & CC_E) ? entire_state_registers() : partial_state_registers()) & ~0x01;
	goto PULL_REGISTERS;

CWAI:
	m_cc &= read_opcode_arg();
	dummy_read_opcode_arg(0);
	dummy_vma(1);

	m_cc |= CC_E;
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	push_state(147);
	goto PUSH_REGISTERS;
state_147:

	m_state |= WAITING;
	return;

LEA_xy:
	regop16().w = set_flags(CC_Z, m_ea.w);
	dummy_vma(1);
	return;

LEA_us:
	if (&regop16() == &m_s)
		m_lds_encountered = true;
	regop16().w = m_ea.w;
	dummy_vma(1);
	return;

PSHS:
	m_temp.w = read_opcode_arg();
	dummy_vma(2);
	set_regop16(m_s);
	if(!hd6309_native_mode())
	{
		eat(1);
		;
	}
	goto PUSH_REGISTERS;

PULS:
	m_temp.w = read_opcode_arg();
	dummy_vma(hd6309_native_mode() ? 1 : 2);
	set_regop16(m_s);
	goto PULL_REGISTERS;

PSHU:
	m_temp.w = read_opcode_arg();
	dummy_vma(2);
	set_regop16(m_u);
	if(!hd6309_native_mode())
	{
		eat(1);
		;
	}
	goto PUSH_REGISTERS;

PULU:
	m_temp.w = read_opcode_arg();
	dummy_vma(hd6309_native_mode() ? 1 : 2);
	set_regop16(m_u);
	goto PULL_REGISTERS;

SWI:
	// doesn't use SOFTWARE_INTERRUPT label because SWI will
	// inhibit IRQ/FIRQ
	set_ea(VECTOR_SWI);
	m_cc |= CC_E;
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	push_state(161);
	goto PUSH_REGISTERS;
state_161:
	m_cc |= CC_I | CC_F;
	goto INTERRUPT_VECTOR;

SWI2:
	set_ea(VECTOR_SWI2);
	goto SOFTWARE_INTERRUPT;

SWI3:
	set_ea(VECTOR_SWI3);
	goto SOFTWARE_INTERRUPT;

SOFTWARE_INTERRUPT:
	// used for SWI2/SWI3 and illegal/div0 on 6309
	m_cc |= CC_E;
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	push_state(164);
	goto PUSH_REGISTERS;
state_164:
	goto INTERRUPT_VECTOR;

DIRECT:
	set_ea(((uint16_t)m_dp << 8) | read_opcode_arg());
	if(!hd6309_native_mode())
	{
		dummy_vma(1);
		;
	}
	return;

EXTENDED:
	set_ea_h(read_opcode_arg());
	set_ea_l(read_opcode_arg());
	if(!hd6309_native_mode())
	{
		dummy_vma(1);
		;
	}
	return;

PUSH_REGISTERS:
	if (m_temp.w & 0x80)
	{
		write_memory(--regop16().w, m_pc.b.l);
		write_memory(--regop16().w, m_pc.b.h);
		nop();
	}
	if (m_temp.w & 0x40)
	{
		write_memory(--regop16().w, (&regop16() == &m_s) ? m_u.b.l : m_s.b.l);
		write_memory(--regop16().w, (&regop16() == &m_s) ? m_u.b.h : m_s.b.h);
		nop();
	}
	if (m_temp.w & 0x20)
	{
		write_memory(--regop16().w, m_y.b.l);
		write_memory(--regop16().w, m_y.b.h);
		nop();
	}
	if (m_temp.w & 0x10)
	{
		write_memory(--regop16().w, m_x.b.l);
		write_memory(--regop16().w, m_x.b.h);
		nop();
	}
	if (m_temp.w & 0x08)
	{
		write_memory(--regop16().w, m_dp);
		nop();
	}
	if (m_temp.w & 0x04)
	{
		write_memory(--regop16().w, m_q.r.b);
		nop();
	}
	if (m_temp.w & 0x02)
	{
		write_memory(--regop16().w, m_q.r.a);
		nop();
	}
	if (m_temp.w & 0x01)
	{
		write_memory(--regop16().w, m_cc);
		nop();
	}
	return;

PULL_REGISTERS:
	if (m_temp.w & 0x01)
	{
		m_cc = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x02)
	{
		m_q.r.a = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x04)
	{
		m_q.r.b = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x08)
	{
		m_dp = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x10)
	{
		m_x.b.h = read_memory(regop16().w++);
		m_x.b.l = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x20)
	{
		m_y.b.h = read_memory(regop16().w++);
		m_y.b.l = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x40)
	{
		(&regop16() == &m_s ? m_u : m_s).b.h = read_memory(regop16().w++);
		(&regop16() == &m_s ? m_u : m_s).b.l = read_memory(regop16().w++);
		nop();
	}
	if (m_temp.w & 0x80)
	{
		m_pc.b.h = read_memory(regop16().w++);
		m_pc.b.l = read_memory(regop16().w++);
		nop();
	}
	eat(1);
	return;

INDEXED:
	m_opcode = read_opcode_arg();
	if (m_opcode & 0x80)
	{
		switch(m_opcode & 0x7F)
		{
			case 0x00: case 0x20: case 0x40: case 0x60:
			case 0x10: case 0x30: case 0x50: case 0x70:
				m_temp.w = ireg();
				ireg()++;
				dummy_read_opcode_arg(0);
				dummy_vma(2);
				break;

			case 0x01: case 0x21: case 0x41: case 0x61:
			case 0x11: case 0x31: case 0x51: case 0x71:
				m_temp.w = ireg();
				ireg() += 2;
				dummy_read_opcode_arg(0);
				dummy_vma(3);
				break;

			case 0x02: case 0x22: case 0x42: case 0x62:
			case 0x12: case 0x32: case 0x52: case 0x72:
				ireg()--;
				m_temp.w = ireg();
				dummy_read_opcode_arg(0);
				dummy_vma(2);
				break;

			case 0x03: case 0x23: case 0x43: case 0x63:
			case 0x13: case 0x33: case 0x53: case 0x73:
				ireg() -= 2;
				m_temp.w = ireg();
				dummy_read_opcode_arg(0);
				dummy_vma(3);
				break;

			case 0x04: case 0x24: case 0x44: case 0x64:
			case 0x14: case 0x34: case 0x54: case 0x74:
				m_temp.w = ireg();
				dummy_read_opcode_arg(0);
				break;

			case 0x05: case 0x25: case 0x45: case 0x65:
			case 0x15: case 0x35: case 0x55: case 0x75:
				m_temp.w = ireg() + (int8_t) m_q.r.b;
				dummy_read_opcode_arg(0);
				dummy_vma(1);
				break;

			case 0x06: case 0x26: case 0x46: case 0x66:
			case 0x16: case 0x36: case 0x56: case 0x76:
				m_temp.w = ireg() + (int8_t) m_q.r.a;
				dummy_read_opcode_arg(0);
				dummy_vma(1);
				break;

			case 0x08: case 0x28: case 0x48: case 0x68:
			case 0x18: case 0x38: case 0x58: case 0x78:
				m_temp.w = ireg() + (int8_t) read_opcode_arg();
				dummy_read_opcode_arg(0);
				break;

			case 0x09: case 0x29: case 0x49: case 0x69:
			case 0x19: case 0x39: case 0x59: case 0x79:
				m_temp.b.h = read_opcode_arg();
				m_temp.b.l = read_opcode_arg();
				m_temp.w = ireg() + m_temp.w;
				dummy_vma(3);
				break;

			case 0x0B: case 0x2B: case 0x4B: case 0x6B:
			case 0x1B: case 0x3B: case 0x5B: case 0x7B:
				m_temp.w = ireg() + m_q.r.d;
				dummy_read_opcode_arg(0);
				dummy_read_opcode_arg(1);
				dummy_vma(3);
				break;

			case 0x0C: case 0x2C: case 0x4C: case 0x6C:
			case 0x1C: case 0x3C: case 0x5C: case 0x7C:
				m_temp.b.l = read_opcode_arg();
				m_temp.w = m_pc.w + (int8_t) m_temp.b.l;
				dummy_vma(1);
				break;

			case 0x0D: case 0x2D: case 0x4D: case 0x6D:
			case 0x1D: case 0x3D: case 0x5D: case 0x7D:
				m_temp.b.h = read_opcode_arg();
				m_temp.b.l = read_opcode_arg();
				m_temp.w = m_pc.w + (int16_t) m_temp.w;
				dummy_vma(4);
				break;

			case 0x0F: case 0x2F: case 0x4F: case 0x6F:
			case 0x1F: case 0x3F: case 0x5F: case 0x7F:
				m_temp.b.h = read_opcode_arg();
				m_temp.b.l = read_opcode_arg();
				dummy_vma(1);
				break;

			default:
				m_temp.w = 0x0000;
				break;
		}

		// indirect mode
		if (m_opcode & 0x10)
		{
			set_ea(m_temp.w);
			m_temp.b.h = read_operand(0);
			m_temp.b.l = read_operand(1);
			dummy_vma(1);
			;
		}
	}
	else
	{
		// 5-bit offset
		m_temp.w = ireg() + (int8_t) ((m_opcode & 0x0F) | (m_opcode & 0x10 ? 0xF0 : 0x00));
		dummy_read_opcode_arg(0);
		dummy_vma(1);
		;
	}
	set_ea(m_temp.w);
	return;

EXG:
	{
		uint8_t param = read_opcode_arg();
		uint16_t reg1, reg2;

		// Exchange differs if 16 bit register or 8 bit register is first
		if (BIT(param, 7))
		{
			reg1 = read_tfr_exg_816_register(param >> 4);
			reg2 = read_tfr_exg_816_register(param >> 0);
		}
		else
		{
			reg1 = read_exg_168_register(param >> 4);
			reg2 = read_exg_168_register(param >> 0);
		}
		write_exgtfr_register(param >> 0, reg1);
		write_exgtfr_register(param >> 4, reg2);
	}
	dummy_vma(hd6309_native_mode() ? 3 : 6);
	return;

TFR:
	{
		uint8_t param = read_opcode_arg();
		uint16_t reg = read_tfr_exg_816_register(param >> 4);
		write_exgtfr_register(param >> 0, reg);
		if ((param & 0x0F) == 4)
		{
			m_lds_encountered = true;
		}
	}
	dummy_vma(hd6309_native_mode() ? 2 : 4);
	return;

FREERUN:
	// A CPU test mode that increments the address bus until reset.
	m_pc.w--;
	return;

X18:
	m_temp.b.l = read_opcode_arg(m_pc.w);
	m_temp.b.l = (m_cc & m_temp.b.l) << 1;
	m_cc = m_temp.b.l | ((m_cc & 0x04) >> 1);
	return;

XANDCC:
	eat(1);
	goto ANDCC;

XRES:
	set_ea(VECTOR_RESET_FFFE);
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	push_state(233);
	goto PUSH_REGISTERS;
state_233:
	goto INTERRUPT_VECTOR;

XNC8:
	if (m_cc & CC_C)
		goto COM8;
	else
		goto NEG8;

XDEC8:
	m_temp.b.l = read_operand();
	if (m_temp.b.l)
		m_cc |= CC_C;
	else
		m_cc &= ~CC_C;

	m_temp.b.l = set_flags<uint8_t>(CC_NZV, m_temp.b.l, 1, m_temp.b.l - 1);
	if(!hd6309_native_mode() || !is_register_addressing_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(m_temp.b.l);
	return;

XCLR8:
	read_operand();
	m_cc &= ~CC_NZV;
	m_cc |= CC_Z;
	if(!hd6309_native_mode() || !is_register_addressing_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	write_operand(0);
	return;

XST8:
	// TODO: Flag setting is much more complex, see:
	// https://github.com/hoglet67/6809Decoder/wiki/Undocumented-6809-Behaviours#store-immediate

	read_operand();
	set_flags(CC_NZV, regop8());
	return;

XST16:
	// TODO: Flag setting is much more complex, see:
	// https://github.com/hoglet67/6809Decoder/wiki/Undocumented-6809-Behaviours#store-immediate

	m_temp.b.h = read_operand(0);
	write_memory(m_pc.w++, regop16().b.l);
	set_flags(CC_NZV, regop16().w);
	return;

XSWI2:
	set_ea(VECTOR_SWI2);
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	push_state(241);
	goto PUSH_REGISTERS;
state_241:
	goto INTERRUPT_VECTOR;

XADD16:
	m_temp.b.h = read_operand(0);
	m_temp.b.l = read_operand(1);
	set_flags(CC_NZVC, regop16().w, m_temp.w, regop16().w + m_temp.w);
	if(!hd6309_native_mode())
	{
		dummy_read_opcode_arg(0);
		;
	}
	return;

XFIRQ:
	set_ea(VECTOR_FIRQ);
	set_regop16(m_s);
	m_temp.w = entire_state_registers();
	dummy_read_opcode_arg(0);
	dummy_vma(1);
	push_state(247);
	goto PUSH_REGISTERS;
state_247:
	goto INTERRUPT_VECTOR;

ILLEGAL:
	log_illegal();
	return;
