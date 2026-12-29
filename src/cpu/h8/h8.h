/* Hitachi H8/300H, the processor in the H8/3002, using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers,
   does the timers and serial ports of the chip, and decides which interrupt is next. */
#ifndef H8_H
#define H8_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
	uint32_t *registers;                /* ER0 to ER7 */
	uint32_t pc;
	uint8_t flags;                      /* CCR: I UI H U N Z V C */
	uint8_t one_mask;                   /* bit UE of SYSCR: UI is an ordinary flag, not a second interrupt mask */
	uint8_t no_interrupt;               /* result: none can come between this instruction and the next */
	uint8_t asleep;                     /* result: wait for an interrupt */
	uint8_t unknown;                    /* result: that is not an instruction */
} H8State;
typedef struct {                        /* addresses have 24 bits, and are even for the 16-bit ones */
	uint16_t (*fetch)(void *to, uint32_t address);     /* the first word of an instruction */
	uint8_t (*read8)(void *to, uint32_t address);
	uint16_t (*read16)(void *to, uint32_t address);
	void (*write8)(void *to, uint32_t address, uint8_t value);
	void (*write16)(void *to, uint32_t address, uint16_t value);
} H8Host;
/* Both return the time they take. */
int32_t h8_step(H8State *state, const H8Host *host, void *to);
int32_t h8_interrupt(H8State *state, uint32_t vector, const H8Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
