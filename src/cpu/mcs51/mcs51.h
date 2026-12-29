/* Intel 8051 family, using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers and memory of the chip,
   and does its timers, serial port and interrupts. */
#ifndef MCS51_H
#define MCS51_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
	uint16_t *pc;
	uint8_t *ram;                       /* only used for R0 to R7 */
	uint8_t *special;                   /* the special registers. The first is number 80, so this points 80 (hex) before it */
	uint8_t *changes;                   /* 1 while an instruction reads a port to change it. It then sees what was written, not the pins */
	uint8_t data_pointer;               /* 82, or 84 when the second one of a chip with two is chosen */
} Mcs51State;
typedef struct {
	uint8_t (*program)(void *to, uint32_t address);
	uint8_t (*read_ram)(void *to, uint8_t address);
	void (*write_ram)(void *to, uint8_t address, uint8_t value);
	uint8_t (*read_special)(void *to, uint8_t address);
	void (*write_special)(void *to, uint8_t address, uint8_t value);
	uint32_t (*external_address)(void *to, uint32_t offset, uint32_t mask);    /* mask is FF for addresses from R0 and R1 */
	uint8_t (*read_external)(void *to, uint32_t address);
	void (*write_external)(void *to, uint32_t address, uint8_t value);
	void (*interrupt_done)(void *to);
} Mcs51Host;
/* Runs one instruction, whose first byte the owner has read. */
void mcs51_execute(const Mcs51State *state, uint8_t first, const Mcs51Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
