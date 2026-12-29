/* Motorola 6809, using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers and provides the memory. */
#ifndef M6809_H
#define M6809_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* d holds B in its low byte and A in its high byte. The upper halves are not used. */
typedef struct { uint32_t pc, u, s, x, y, d; uint8_t dp, unused[3], cc; } M6809Registers;
typedef struct {
	uint8_t (*read)(void *to, uint32_t address);
	void (*write)(void *to, uint32_t address, uint8_t value);
} M6809Host;
/* Bits of the state, which the owner also keeps */
enum { M6809_WAITING = 1, M6809_SYNCING = 2, M6809_NMI_ALLOWED = 4 };       /* stopped by CWAI, stopped by SYNC, S has been set */
enum { M6809_NMI = 1, M6809_FIRQ, M6809_IRQ };
/* Runs one instruction and returns its time. */
uint32_t m6809_step(M6809Registers *registers, uint8_t *state, const M6809Host *host, void *to);
/* Reports an interrupt between instructions. Returns the time it took, or 0 if it is not allowed now. */
uint32_t m6809_interrupt(M6809Registers *registers, uint8_t *state, int kind, const M6809Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
