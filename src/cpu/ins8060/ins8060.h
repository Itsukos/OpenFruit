/* National INS8060 (SC/MP II), using MAME's instructions. Works in 32 and 64-bit programs. The owner keeps the registers and provides the memory and pins. */
#ifndef INS8060_H
#define INS8060_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* pc is the address of the next instruction. The processor itself has the address before it. The upper halves of pc and p1 to p3 are not used. */
typedef struct { uint32_t pc, p1, p2, p3; uint8_t ac, er, sr; } Ins8060Registers;
typedef struct {
	uint8_t (*read)(void *to, uint32_t address);
	void (*write)(void *to, uint32_t address, uint8_t value);
	void (*serial_out)(void *to, uint8_t bit);
	uint8_t (*serial_in)(void *to);
	void (*halt)(void *to, uint8_t on);
	uint8_t (*sense_a)(void *to);       /* also the interrupt */
	uint8_t (*sense_b)(void *to);
	void (*flags)(void *to, uint8_t value);
} Ins8060Host;
void ins8060_reset(Ins8060Registers *registers, uint8_t *wait);
/* Runs one instruction, after an interrupt if there is one, and returns its time. wait remembers that the interrupt has just been turned on: the next instruction still runs first. */
uint32_t ins8060_step(Ins8060Registers *registers, uint8_t *wait, const Ins8060Host *host, void *to);
#ifdef __cplusplus
}
#endif
#endif
