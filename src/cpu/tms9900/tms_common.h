// Shared by the two processors. The names are MAME's.
#pragma once
#include "../mame.h"
#include "tms9900.h"
static inline u16 swapendian_int16(u16 v) { return static_cast<u16>(v << 8 | v >> 8); }
typedef const uint8_t *microprogram;
struct tms_instruction { uint16_t opcode; int id; int format; microprogram prog; };
// Which entry of MAME's list each opcode uses. MAME searches a tree instead.
struct OpcodeTable { u8 index[0x10000]; };
constexpr OpcodeTable make_table(const tms_instruction *list, const int *lengths, int count) {
	OpcodeTable t {};
	for (int i = 0; i < 0x10000; i++) t.index[i] = 0xFF;
	for (int i = 0; i < count; i++) for (int n = 0; n < 1 << (16 - lengths[list[i].format]); n++) t.index[list[i].opcode + n] = static_cast<u8>(i);
	return t;
}
