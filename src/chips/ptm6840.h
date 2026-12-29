/* Motorola 6840 programmable timer: three 16-bit counters that can clock and gate each other.
   MPU3 and MPU4 use it for interrupts and for the tones of their beeper. */
#ifndef PTM6840_H
#define PTM6840_H
#include "chips.h"

typedef struct {
    uint32_t output;                      /* 00 level, before the output enable bit */
    uint32_t single_shot_done;            /* 04 */
    uint32_t gate;                        /* 08 0 lets it count */
    uint32_t unknown_0c;
    uint32_t clocks, gates;               /* 10 the timer its output is wired to clock or gate, plus 1. 0 is none */
    uint32_t elapsed;                     /* 18 cycles in the current measuring period, first timer only */
    uint32_t reloads;                     /* 1C times it ran out in this period */
    uint32_t counter, latch;              /* 20 */
    uint32_t control;                     /* 28 */
    uint32_t pin;                         /* 2C level of the output pin */
    uint32_t rate;                        /* 30 a sixteenth of the reloads in the last whole period */
    uint32_t pin_fell;                    /* 34 set here, cleared by the machine */
    uint32_t bit, number;                 /* 38 its bit in the status register, and 0 to 2 */
} PtmTimer;

typedef struct {
    uint32_t high_buffer, low_buffer;     /* 00 the other half of a 16-bit write or read */
    uint32_t status_seen;                 /* 08 status when the program last read it */
    uint32_t interrupts_enabled, status;  /* 0C */
    PtmTimer timer[3];                    /* 14 */
    uint32_t period;                      /* D4 cycles in one measuring period */
    uint32_t pins;                        /* D8 all output pins combined with exclusive or, by ptm_step */
    uint32_t prescaler;                   /* DC the third timer can divide its clock by 8 */
} Ptm6840;
_Static_assert(sizeof(PtmTimer) == 0x40 && offsetof(Ptm6840, period) == 0xD4 && sizeof(Ptm6840) == 0xE0, "layout");

void ptm_reset(Ptm6840 *p, uint32_t period);
uint8_t ptm_read(Ptm6840 *p, uint8_t reg);
void ptm_write(Ptm6840 *p, uint8_t reg, uint8_t value);
void ptm_run(Ptm6840 *p, int32_t cycles);
void ptm_step(Ptm6840 *p);                                    /* one cycle, and works out pins */
void ptm_clock(Ptm6840 *p, int timer);                        /* one pulse on a timer's outside clock pin */
void ptm_set_gate(Ptm6840 *p, int timer, uint32_t level);
void ptm_wire_gate(Ptm6840 *p, int from, int to);
void ptm_wire_clock(Ptm6840 *p, int from, int to);
uint32_t ptm_sample_rate(const Ptm6840 *p);                   /* the same for a sample chip, which divides it by 8. With the third timer unused it is the first one alone */
uint32_t ptm_tone(const Ptm6840 *p);                          /* pitch the first and third timer make together */
#endif
