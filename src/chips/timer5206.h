/* The two 16-bit timers inside a ColdFire 5206. Used by Scorpion 5.
   Registers are kept in the reverse of the 5206's byte order, so that 16-bit ones can be used directly: offset 1F is the first byte of a timer's block.
   An access of 2 or 4 bytes gives the offset of its first, most significant byte. */
#ifndef TIMER5206_H
#define TIMER5206_H
#include "chips.h"

typedef struct {
    uint8_t  unknown_00[0x0E], events, unknown_0f[3];         /* 0E TER */
    uint16_t counter, unknown_14, capture, unknown_18;        /* 12 TCN, 16 TCR */
    uint16_t reference, unknown_1c, mode;                     /* 1A TRR, 1E TMR */
} Timer5206Registers;

typedef struct {
    union { Timer5206Registers timer[2]; uint8_t bytes[0x40]; };
    struct { uint32_t cycles, divider; uint8_t running, unknown[3]; } state[2];      /* 40 */
    uint32_t sixteenths;                                      /* 58 cycles not yet passed on by the divide by 16 clock */
} Timer5206;
_Static_assert(sizeof(Timer5206Registers) == 0x20 && offsetof(Timer5206, sixteenths) == 0x58, "layout");

void timer5206_reset(Timer5206 *t);
void timer5206_run(Timer5206 *t, uint32_t cycles);
uint8_t timer5206_read8(const Timer5206 *t, uint32_t offset);
uint16_t timer5206_read16(const Timer5206 *t, uint32_t offset);
uint32_t timer5206_read32(const Timer5206 *t, uint32_t offset);
void timer5206_write8(Timer5206 *t, uint32_t offset, uint8_t value);
void timer5206_write16(Timer5206 *t, uint32_t offset, uint16_t value);
void timer5206_write32(Timer5206 *t, uint32_t offset, uint32_t value);
#endif
