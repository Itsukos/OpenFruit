/* Zilog Z180, using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers and provides the memory and ports.
   The timers, serial ports and memory copying of the chip are not here: the owner does those. */
#ifndef Z180_H
#define Z180_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* The upper halves of the register pairs are not used. r2 has the top bit of the R register. halt is 2 after SLP. owner is not used here. */
typedef struct { uint32_t pc, sp, af, bc, de, hl, ix, iy, af2, bc2, de2, hl2; uint8_t r, r2, iff1, iff2, halt, im, i, owner; } Z180Registers;
typedef struct {
	const uint32_t *map;                /* where each of the 16 pages of 4 KB is in memory */
	uint8_t *after_ei;                  /* set when EI has just run */
	uint8_t memory_wait, port_wait;     /* extra time for each access */
} Z180Setup;
typedef struct {
	uint8_t (*in)(void *to, uint32_t port);                       /* including the ports inside the chip */
	void (*out)(void *to, uint32_t port, uint8_t value);
	uint8_t (*read)(void *to, uint32_t address);                  /* 20-bit addresses, after the map */
	void (*write)(void *to, uint32_t address, uint8_t value);
} Z180Host;
/* Runs one instruction and returns its time. first is its first byte, which the owner has read. */
uint32_t z180_step(Z180Registers *registers, const Z180Setup *setup, uint8_t first, const Z180Host *host, void *to);
/* Starts an interrupt and returns its time. source is 2 for INT0, 3 for INT1, and so on. il is the register with the top of the vector for those
   after INT0. vector is what the other chip gives for INT0: a byte, or CDxxxx or C3xxxx for a call or jump. */
uint32_t z180_interrupt(Z180Registers *registers, const Z180Setup *setup, int source, uint8_t il, uint32_t vector, const Z180Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
