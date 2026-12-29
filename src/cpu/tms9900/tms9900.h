// The TMS9980 and TMS9995, from MAME. Works in 32 and 64-bit programs.
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
	int32_t is_9995;                    // 0: TMS9980
	uint32_t unused_4;
	uint32_t no_interrupt;              // the next instruction runs first
	uint16_t wp, pc, st, ir;
	uint32_t pending, nmi;              // pending: an interrupt that is allowed now
	int32_t level;                      // of the most important request, 16 if there are none
	uint32_t lines, latches;            // a bit for each level: requested now, requested earlier. TMS9995 only, the TMS9980 has just the level
	uint32_t idle, unused_30;
	uint8_t ram[0x100];                 // in the TMS9995, F000-F0FB and FFFC-FFFF
	uint32_t timer_on;
	uint16_t timer_start, unused_13a;
	int32_t timer;                      // time left, four for each count
	uint16_t events, unused_142;        // counts left when the timer counts a signal
	uint32_t unused_144;
	uint16_t flags, unused_14a;         // that the program reaches as bits F70-F7F
	uint32_t illegal;                   // an unknown instruction was found, bit FED
	uint32_t unused_150[2];
	int32_t time;                       // of the last step
} Tms9900;
// The TMS9980 uses the first two, the TMS9995 the next two. Bits are numbered, so an address in a program is twice as high.
typedef struct {
	uint16_t (*read16)(void *to, uint32_t address);
	void (*write16)(void *to, uint32_t address, uint16_t value);
	uint8_t (*read8)(void *to, uint32_t address);
	void (*write8)(void *to, uint32_t address, uint8_t value);
	uint8_t (*read_bit)(void *to, uint32_t bit);
	void (*write_bit)(void *to, uint32_t bit, uint8_t value);
} Tms9900Host;
int32_t tms9900_step(Tms9900 *chip, const Tms9900Host *host, void *to);     // one instruction and an interrupt after it. Returns the time
void tms9900_reset(Tms9900 *chip, uint32_t is_9995, const Tms9900Host *host, void *to);
// TMS9980: line is the number on its three interrupt pins. TMS9995: 0 and 1 are INT1 and INT4, 7F is NMI
void tms9900_input(Tms9900 *chip, uint32_t line, uint32_t on, const Tms9900Host *host, void *to);
// Inside this folder
int32_t tms9980_execute(Tms9900 *chip, const Tms9900Host *host, void *to);
int32_t tms9980_interrupt(Tms9900 *chip, int32_t level, const Tms9900Host *host, void *to);     // level -1: NMI, -2: reset
int32_t tms9995_execute(Tms9900 *chip, const Tms9900Host *host, void *to);
int32_t tms9995_interrupt(Tms9900 *chip, uint16_t vector, uint16_t mask, const Tms9900Host *host, void *to);
void tms9995_timer_setup(Tms9900 *chip);
#ifdef __cplusplus
}
#endif
