/* The two timers of a 68340. Used by Pluto 5, System 80 and MPU5's program card.
   Registers are kept in reverse byte order: offset 3F of each part is its first one. The part at 0x40 is timer 1. */
#ifndef TIMER68340_H
#define TIMER68340_H
#include "chips.h"

typedef struct { uint8_t unknown_00[0x2E]; uint16_t compare, preload2, preload1, counter, status, control, interrupt, unknown_3c, module; } Timer68340Registers;      /* 2E COM PREL2 PREL1 CNTR SR CR IR, 3E MCR */

typedef struct {
    union { Timer68340Registers timer[2]; uint8_t bytes[0x80]; };
    struct { uint32_t shift, remainder, cycles, mode; uint8_t second_half, unknown_11, output, prescaler, duty, unknown_15[3]; } state[2];      /* 80. The timer counts every 2^shift cycles. duty: 0 to 255, how long the output is on */
} Timer68340;
_Static_assert(sizeof(Timer68340Registers) == 0x40 && sizeof(Timer68340) == 0xB0, "layout");

void timer68340_reset(Timer68340 *t, int keep_module);
void timer68340_run(Timer68340 *t, uint32_t cycles);          /* timers that count the processor's clock */
void timer68340_clock(Timer68340 *t, uint32_t cycles);        /* the second timer, if it counts a clock from outside */
uint8_t timer68340_read8(const Timer68340 *t, uint32_t offset);
uint16_t timer68340_read16(const Timer68340 *t, uint32_t offset);
uint32_t timer68340_read32(const Timer68340 *t, uint32_t offset);
void timer68340_write8(Timer68340 *t, uint32_t offset, uint8_t value);
void timer68340_write16(Timer68340 *t, uint32_t offset, uint16_t value);
void timer68340_write32(Timer68340 *t, uint32_t offset, uint32_t value);
#endif
