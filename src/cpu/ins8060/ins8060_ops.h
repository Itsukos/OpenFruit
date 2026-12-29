// license:BSD-3-Clause
// copyright-holders:Miodrag Milanovic
// Made by tools/import_ins8060.py from MAME, see third_party/mame. Do not edit.
uint16_t Ins8060::ADD12(uint16_t addr, int8_t val)
{
	return ((addr + val) & 0x0fff) | (addr & 0xf000);
}

uint8_t Ins8060::ROP()
{
	// PC is incremented before the fetch, not after
	m_PC.w = ADD12(m_PC.w,1);
	return m_cache.read_byte(m_PC.w);
}

uint8_t Ins8060::ARG()
{
	// PC is incremented before the fetch, not after
	m_PC.w = ADD12(m_PC.w,1);
	return m_cache.read_byte(m_PC.w);
}

uint8_t Ins8060::RM(uint32_t a)
{
	return m_program.read_byte(a);
}

void Ins8060::WM(uint32_t a, uint8_t v)
{
	m_program.write_byte(a, v);
}

void Ins8060::illegal(uint8_t)
{
}

PAIR16 *Ins8060::GET_PTR_REG(int num)
{
	switch(num) {
	case 1: return &m_P1;
	case 2: return &m_P2;
	case 3: return &m_P3;
	default: return &m_PC;
	}
}

void Ins8060::BIN_ADD(uint8_t val)
{
	uint16_t tmp = m_AC + val + ((m_SR >> 7) & 1);
	uint8_t ov = (((m_AC & 0x80)==(val & 0x80)) && ((m_AC & 0x80)!=(tmp & 0x80))) ? 0x40 : 0x00;

	m_AC = tmp & 0xff;
	m_SR &= 0x3f; // clear CY/L and OV flag
	m_SR |= (tmp & 0x100) ? 0x80 : 0x00; // set CY/L
	m_SR |= ov;
}

uint16_t Ins8060::GET_ADDR(uint8_t code)
{
	uint16_t addr;
	int8_t offset;
	uint16_t retVal = 0;
	uint16_t ptr = GET_PTR_REG(code & 0x03)->w;

	uint8_t arg = ARG();
	if (arg == 0x80)
		offset = m_ER;
	else
		offset = (int8_t)arg;

	addr = ADD12(ptr,offset);

	if (code & 0x04) {
		if (code & 0x03) {
			// Auto-indexed
			if (offset < 0) {
				// pre decrement
				GET_PTR_REG(code & 0x03)->w = addr;
				retVal = addr;
			} else {
				// post increment
				retVal = ptr;
				GET_PTR_REG(code & 0x03)->w = addr;
			}
		} else {
			// Immediate
		}
	} else {
		// Indexed
		retVal = addr;
	}
	return retVal;
}

void Ins8060::execute_one(int opcode)
{
	uint8_t tmp;
	uint8_t ptr = opcode & 3;
	if (BIT(opcode,7)) {
		// two bytes instructions
		switch (opcode)
		{
			// Memory Reference Instructions
			case 0xc0 : case 0xc1 : case 0xc2 : case 0xc3 :
			case 0xc5 : case 0xc6 : case 0xc7 :
						//LD
						m_icount -= 18;
						m_AC = RM(GET_ADDR(opcode));
						break;
			case 0xc8 : case 0xc9 : case 0xca : case 0xcb :
			case 0xcd : case 0xce : case 0xcf :
						// ST
						m_icount -= 18;
						WM(GET_ADDR(opcode),m_AC);
						break;
			case 0xd0 : case 0xd1 : case 0xd2 : case 0xd3 :
						case 0xd5 : case 0xd6 : case 0xd7 :
						// AND
						m_icount -= 18;
						m_AC &= RM(GET_ADDR(opcode));
						break;
			case 0xd8 : case 0xd9 : case 0xda : case 0xdb :
						case 0xdd : case 0xde : case 0xdf :
						//OR
						m_icount -= 18;
						m_AC |= RM(GET_ADDR(opcode));
						break;
			case 0xe0 : case 0xe1 : case 0xe2 : case 0xe3 :
						case 0xe5 : case 0xe6 : case 0xe7 :
						// XOR
						m_icount -= 18;
						m_AC ^= RM(GET_ADDR(opcode));
						break;
			case 0xe8 : case 0xe9 : case 0xea : case 0xeb :
						case 0xed : case 0xee : case 0xef :
						// DAD
						m_icount -= 23;
						DEC_ADD(RM(GET_ADDR(opcode)));
						break;
			case 0xf0 : case 0xf1 : case 0xf2 : case 0xf3 :
						case 0xf5 : case 0xf6 : case 0xf7 :
						// ADD
						m_icount -= 19;
						BIN_ADD(RM(GET_ADDR(opcode)));
						break;
			case 0xf8 : case 0xf9 : case 0xfa : case 0xfb :
						case 0xfd : case 0xfe : case 0xff :
						// CAD
						m_icount -= 20;
						BIN_ADD(~RM(GET_ADDR(opcode)));
						break;
			// Memory Increment/Decrement Instructions
			case 0xa8 : case 0xa9 : case 0xaa : case 0xab :
						// IDL
						{
							uint16_t addr = GET_ADDR(opcode);
							m_icount -= 22;
							m_AC = RM(addr) + 1;
							WM(addr,m_AC);
						}
						break;
			case 0xb8 : case 0xb9 : case 0xba : case 0xbb :
						// DLD
						{
							uint16_t addr = GET_ADDR(opcode);
							m_icount -= 22;
							m_AC = RM(addr) - 1;
							WM(addr,m_AC);
						}
						break;
			// Immediate Instructions
			case 0xc4 : // LDI
						m_icount -= 10;
						m_AC = ARG();
						break;
			case 0xd4 : // ANI
						m_icount -= 10;
						m_AC &= ARG();
						break;
			case 0xdc : // ORI
						m_icount -= 10;
						m_AC |= ARG();
						break;
			case 0xe4 : // XRI
						m_icount -= 10;
						m_AC ^= ARG();
						break;
			case 0xec : // DAI
						m_icount -= 15;
						DEC_ADD(ARG());
						break;
			case 0xf4 : // ADI
						m_icount -= 11;
						BIN_ADD(ARG());
						break;
			case 0xfc : // CAI
						m_icount -= 12;
						BIN_ADD(~ARG());
						break;
			// Transfer Instructions
			case 0x90 : case 0x91 : case 0x92 : case 0x93 :// JMP
						m_icount -= 11;
						tmp = ARG(); // PC must be updated before the destination address is calculated
						m_PC.w = ADD12(GET_PTR_REG(ptr)->w,(int8_t)tmp);
						break;
			case 0x94 : case 0x95 : case 0x96 : case 0x97 :
						// JP
						m_icount -= 9;
						tmp = ARG();
						if (!(m_AC & 0x80)) {
							m_PC.w = ADD12(GET_PTR_REG(ptr)->w,(int8_t)tmp);
							m_icount -= 2;
						}
						break;
			case 0x98 : case 0x99 : case 0x9a : case 0x9b :
						// JZ
						m_icount -= 9;
						tmp = ARG();
						if (!m_AC) {
							m_PC.w = ADD12(GET_PTR_REG(ptr)->w,(int8_t)tmp);
							m_icount -= 2;
						}
						break;
			case 0x9c : case 0x9d : case 0x9e : case 0x9f :
						// JNZ
						m_icount -= 9;
						tmp = ARG();
						if (m_AC) {
							m_PC.w = ADD12(GET_PTR_REG(ptr)->w,(int8_t)tmp);
							m_icount -= 2;
						}
						break;
			// Double-Byte Miscellaneous Instructions
			case 0x8f:  // DLY
						tmp = ARG();
						m_icount -= 13 + (m_AC * 2) + (((uint32_t)tmp) << 1) + (((uint32_t)tmp) << 9);
						m_AC = 0xff;
						break;
			// Others are illegal
			default :   m_icount -= 5;
						illegal (opcode);
						break;
		}
	} else {
		// one byte instructions
		switch (opcode)
		{
			// Extension Register Instructions
			case 0x40:  // LDE
						m_icount -= 6;
						m_AC = m_ER;
						break;
			case 0x01:  // XAE
						m_icount -= 7;
						tmp = m_AC;
						m_AC = m_ER;
						m_ER = tmp;
						break;
			case 0x50:  // ANE
						m_icount -= 6;
						m_AC &= m_ER;
						break;
			case 0x58:  // ORE
						m_icount -= 6;
						m_AC |= m_ER;
						break;
			case 0x60:  // XRE
						m_icount -= 6;
						m_AC ^= m_ER;
						break;
			case 0x68:  // DAE
						m_icount -= 11;
						DEC_ADD(m_ER);
						break;
			case 0x70:  // ADE
						m_icount -= 7;
						BIN_ADD(m_ER);
						break;
			case 0x78:  // CAE
						m_icount -= 8;
						BIN_ADD(~m_ER);
						break;
			// Pointer Register Move Instructions
			case 0x30: case 0x31: case 0x32: case 0x33: // XPAL
						m_icount -= 8;
						tmp = m_AC;
						m_AC = GET_PTR_REG(ptr)->b.l;
						GET_PTR_REG(ptr)->b.l = tmp;
						break;
			case 0x34:  case 0x35 :case 0x36: case 0x37:
						// XPAH
						m_icount -= 8;
						tmp = m_AC;
						m_AC = GET_PTR_REG(ptr)->b.h;
						GET_PTR_REG(ptr)->b.h = tmp;
						break;
			case 0x3c:  case 0x3d :case 0x3e: case 0x3f:
						// XPPC
						{
							uint16_t tmp16 = m_PC.w;
							m_icount -= 7;
							m_PC.w = GET_PTR_REG(ptr)->w;
							GET_PTR_REG(ptr)->w = tmp16;
						}
						break;
			// Shift, Rotate, Serial I/O Instructions
			case 0x19:  // SIO
						m_icount -= 5;
						m_sout_func(m_ER & 0x01);
						m_ER >>= 1;
						m_ER |= m_sin_func() ? 0x80 : 0x00;
						break;
			case 0x1c:  // SR
						m_icount -= 5;
						m_AC >>= 1;
						break;
			case 0x1d:  // SRL
						m_icount -= 5;
						m_AC >>= 1;
						m_AC |= m_SR & 0x80; // add C/L flag
						break;
			case 0x1e:  // RR
						m_icount -= 5;
						m_AC =  (m_AC >> 1) | ((m_AC & 0x01) << 7);
						break;
			case 0x1f:  // RRL
						m_icount -= 5;
						tmp = (m_AC & 0x01) << 7;
						m_AC =  (m_AC >> 1) | (m_SR & 0x80);
						m_SR = (m_SR & 0x7f) | tmp;
						break;
			// Single Byte Miscellaneous Instructions
			case 0x00:  // HALT
						m_icount -= 8;
						m_halt_func(1);
						m_halt_func(0);
						break;
			case 0x02:  // CCL
						m_icount -= 5;
						m_SR &= 0x7f;
						break;
			case 0x03:  // SCL
						m_icount -= 5;
						m_SR |= 0x80;
						break;
			case 0x04:  // DINT
						m_icount -= 6;
						m_SR &= 0xf7;
						break;
			case 0x05:  // IEN
						m_icount -= 6;
						m_SR |= 0x08;
						break;
			case 0x06:  // CSA
						m_icount -= 5;
						m_SR &= 0xcf; // clear SA and SB flags
						m_SR |= m_sensea_func() ? 0x10 : 0x00;
						m_SR |= m_senseb_func() ? 0x20 : 0x00;
						m_AC = m_SR;
						break;
			case 0x07:  // CAS
						m_icount -= 6;
						m_SR = m_AC;
						m_flag_out_func(m_SR & 0x07);
						break;
			case 0x08:  // NOP
						m_icount -= 5;
						break;
			// Others are illegal
			default :   m_icount -= 5;
						illegal (opcode);
						break;
		}
	}
}


void Ins8060::take_interrupt()
{
	uint16_t tmp = m_PC.w;
	m_SR &= 0xf7; // clear IE flag

	m_icount -= 8; // assumption
	// do XPPC 3
	m_PC.w = GET_PTR_REG(3)->w;
	GET_PTR_REG(3)->w = tmp;
}
