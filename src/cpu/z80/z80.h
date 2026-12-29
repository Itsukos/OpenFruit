/* Zilog Z80, using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers and provides the memory and ports. */
#ifndef Z80_H
#define Z80_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* The upper halves of the register pairs are not used. r2 has the top bit of the R register. */
typedef struct { uint32_t af, bc, de, hl, ix, iy, pc, sp, af2, bc2, de2, hl2, iff1, iff2, halt, im, i, r, r2; } Z80Registers;
typedef struct { uint16_t wz; uint8_t q, after_ei; } Z80Hidden;             /* what programs can only see through undocumented flags, and whether EI has just run */
typedef struct {
	uint8_t (*in)(void *to, uint32_t port);
	void (*out)(void *to, uint32_t port, uint8_t value);
	uint8_t (*read)(void *to, uint32_t address);
	void (*write)(void *to, uint32_t address, uint8_t value);
	void (*reti)(void *to);             /* tells the other chips that an interrupt has been dealt with */
	void (*retn)(void *to);
} Z80Host;
#define Z80_NMI 0xFFFFFFFEu
/* Runs one instruction and returns its time. */
uint32_t z80_step(Z80Registers *registers, Z80Hidden *hidden, const Z80Host *host, void *to);
/* Starts an interrupt and returns its time. vector is what the other chip gives: a byte, CDxxxx or C3xxxx for a call or jump, or Z80_NMI. The caller checks iff1. */
uint32_t z80_interrupt(Z80Registers *registers, Z80Hidden *hidden, uint32_t vector, const Z80Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
