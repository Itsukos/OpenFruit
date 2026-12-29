/* The two 16-bit timers and the watchdog inside a 68307. Used by Scorpion 4.
   Registers are kept in reverse byte order, as in timer5206.h: offset 0F is the first byte of a timer's block. */
#ifndef TIMER68307_H
#define TIMER68307_H
#include "chips.h"

typedef struct {
    uint16_t unknown_0, watchdog_counter, watchdog_reference;     /* 0 WCR WRR, in the second block */
    uint16_t events, counter, capture, reference, mode;           /* 6 TER TCN TCR TRR TMR */
} Timer68307Registers;

typedef struct {
    union { Timer68307Registers timer[2]; uint8_t bytes[0x20]; };
    struct { uint32_t cycles, divider; uint8_t running, unknown[3]; } state[2];      /* 20 */
    uint32_t watchdog_cycles, sixteenths, watchdog_ticks;         /* 38 */
    uint8_t  watchdog_expired;                                    /* 44 */
} Timer68307;
_Static_assert(sizeof(Timer68307Registers) == 0x10 && offsetof(Timer68307, watchdog_expired) == 0x44, "layout");

void timer68307_reset(Timer68307 *t);
void timer68307_run(Timer68307 *t, uint32_t cycles);
uint8_t timer68307_read8(const Timer68307 *t, uint32_t offset);
uint16_t timer68307_read16(const Timer68307 *t, uint32_t offset);
uint32_t timer68307_read32(const Timer68307 *t, uint32_t offset);
void timer68307_write8(Timer68307 *t, uint32_t offset, uint8_t value);
void timer68307_write16(Timer68307 *t, uint32_t offset, uint16_t value);
void timer68307_write32(Timer68307 *t, uint32_t offset, uint32_t value);
#endif
