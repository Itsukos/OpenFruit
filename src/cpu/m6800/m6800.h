/* Motorola 6800 and 6802, and Hitachi 6303, using MAME's instructions. Works in 32 and 64-bit programs.
   The owner keeps the registers, provides the memory, and decides when an interrupt comes. The parts built into the 6303 are in src/chips/hd6303.c. */
#ifndef M6800_H
#define M6800_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* d holds B in its low byte and A in its high byte. The upper halves are not used. */
typedef struct { uint32_t pc, s, x, d, ea; uint8_t cc; } M6800Registers;
typedef struct {
	uint8_t (*read)(void *to, uint32_t address);
	void (*write)(void *to, uint32_t address, uint8_t value);
	void (*wait)(void *to);             /* WAI has saved the registers, and the processor stops until an interrupt */
} M6800Host;
enum { M6800_6800, M6800_6303 };
/* Runs one instruction and returns its time. */
uint32_t m6800_step(M6800Registers *registers, int type, const M6800Host *host, void *to);
/* Goes to the address that is kept at vector, FFFE for a reset. saved: WAI has already put the registers on the stack. */
void m6800_interrupt(M6800Registers *registers, uint32_t vector, int saved, const M6800Host *host, void *to);
void m6800_reset(M6800Registers *registers, const M6800Host *host, void *to);
enum { M6800_INTERRUPT_TIME = 12, M6800_AFTER_WAIT_TIME = 4 };
#ifdef __cplusplus
}
#endif
#endif
