/* Motorola 6821 PIA: two 8-bit ports with two control lines each.
   Used by MPU3, MPU4, M1A, MPS2, System 80 and others for lamps, reels, meters, buttons and displays.
   The machine looks at the "changed" and "written" fields after each write to see what to do. */
#ifndef PIA6821_H
#define PIA6821_H
#include "chips.h"

typedef struct {
    uint8_t control[2];                   /* 00 for ports A and B, as in every pair here */
    uint8_t output[2], input[2];          /* 02 */
    uint8_t changed[2];                   /* 06 output pins that the last write changed */
    uint8_t direction[2];                 /* 08 a 1 bit is an output */
    struct { uint8_t c1, c2; } line[2];   /* 0A levels of CA1 CA2 CB1 CB2 */
    uint8_t c2_outside[2];                /* 0E level the outside world gives C2 */
    uint8_t c2_changed[2], c2_written[2]; /* 10 */
    uint8_t written[2];                   /* 14 */
    uint8_t strobe[2];                    /* 16 C2 is low, waiting for C1: a read of A or a write of B */
    uint8_t interrupts;                   /* 18 bit 0 is A, bit 1 is B */
    uint8_t interrupt[2];                 /* 19 */
    uint32_t *shared_interrupts;          /* 1C the machine's interrupt bits, two for each PIA. May be NULL */
    uint8_t number;                       /* 20 (28 in 64-bit builds) */
} Pia6821;
_Static_assert(offsetof(Pia6821, c2_outside) == 0x0E && offsetof(Pia6821, interrupt) == 0x19, "layout");

void pia_connect(Pia6821 *p, uint8_t number, uint32_t *shared_interrupts);
void pia_reset(Pia6821 *p);
uint8_t pia_read(Pia6821 *p, uint8_t reg);
void pia_write(Pia6821 *p, uint8_t reg, uint8_t value);
void pia_set_ca1(Pia6821 *p, int level);
void pia_set_ca2(Pia6821 *p, int level);
void pia_set_cb1(Pia6821 *p, int level);
void pia_set_cb2(Pia6821 *p, int level);
void pia_update_interrupt_a(Pia6821 *p);
void pia_update_interrupt_b(Pia6821 *p);
#endif
