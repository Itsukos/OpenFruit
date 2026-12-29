/* Motorola 68681 dual serial port (DUART): two serial channels, a counter, six inputs and eight outputs.
   Used by IMPACT, MPU4 Video, M1A, MPU5, Pluto 5, Scorpion 4, Scorpion 5 and others.
   Each machine has one of these inside its own object, so the layout must stay as it is until the machines are replaced. */
#ifndef DUART68681_H
#define DUART68681_H
#include "chips.h"
#define DUART_QUEUE 100

typedef struct {
    uint8_t  mr1[2], sr[2], mr2[2], csr[2], cr[2];    /* 00 mode, status, second mode, clock select, command */
    uint8_t  opr;                                     /* 0A output port register */
    uint8_t  unknown_0b;
    int32_t  counter_rest;                            /* 0C cycles that did not make a whole step of the slow counter */
    uint8_t  counter_half, unknown_11;                /* 10 a timer interrupts every other time it runs out */
    uint8_t  fifo[2][3], fifo_count[2];               /* 12 received characters waiting to be read */
    uint8_t  tx_shift[2];                             /* 1A the character that is on its way */
    uint8_t  inputs, previous_inputs;                 /* 1C */
    uint8_t  queue_b_option, queue_b_state;           /* 1E option: 7F is sent twice, except as the first character */
    uint8_t  input_changes;                           /* 20 upper four bits of IPCR */
    uint8_t  opcr, acr, counter_high, counter_low;    /* 21 */
    uint8_t  isr, imr, ivr;                           /* 25 interrupt status, mask, vector */
    uint8_t  outputs;                                 /* 28 the pins, which are the inverse of opr */
    uint8_t  tx_data[2];                              /* 29 */
    uint8_t  unknown_2b;
    uint32_t tx_sending[2];                           /* 2C */
    uint8_t  unknown_34[2];
    uint8_t  outputs_changed;                         /* 36 which outputs the last write changed */
    uint8_t  unknown_37;
    uint32_t counter;                                 /* 38 in processor cycles */
    uint8_t  queue[2][DUART_QUEUE];                         /* 3C characters sent to us by a device such as a coin mech */
    uint8_t  unknown_104[4];
    int32_t  baud[2], character_cycles[2];            /* 108 */
    uint8_t  unknown_118[8];
    uint8_t  rx_enabled[2], tx_enabled[2];            /* 120 */
    struct { uint32_t start, end; } queue_at[2];      /* 124 */
    uint32_t busy;                                    /* 134 */
    int32_t  number;                                  /* 138 which DUART this is, for messages */
    ByteCallback sent[2];                             /* 13C. 8 bytes more from here on in 64-bit builds, twice */
    uint8_t  mode_second[2];                          /* 14C the next mode access is to mr2 */
    uint8_t  counter_running;                         /* 14E */
    uint8_t  unknown_14f[5];
    int32_t  cycles_per_clock;                        /* 154 */
    int32_t  tx_left[2];                              /* 158 */
    int32_t  rx_wait[2];                              /* 160 cycles until the next queued character arrives */
} Duart68681;
_Static_assert(offsetof(Duart68681, fifo) == 0x12 && offsetof(Duart68681, baud) == 0x108, "layout");
#if UINTPTR_MAX == 0xFFFFFFFF
_Static_assert(offsetof(Duart68681, cycles_per_clock) == 0x154 && sizeof(Duart68681) == 0x168, "layout");
#endif

void duart_reset(Duart68681 *d, int number);                        /* as after power on; the inputs are open: a test button on line 5 is not pressed */
void duart_update_timing(Duart68681 *d);
void duart_run(Duart68681 *d, int32_t cycles);                     /* only needed while busy is not 0 */
void duart_write(Duart68681 *d, uint8_t reg, uint8_t value);
uint8_t duart_read(Duart68681 *d, uint8_t reg);
void duart_set_inputs(Duart68681 *d, uint8_t inputs);
void duart_inputs_on(Duart68681 *d, uint8_t bits);
void duart_inputs_keep(Duart68681 *d, uint8_t bits);
void duart_receive_a(Duart68681 *d, uint8_t value);
void duart_receive_b(Duart68681 *d, uint8_t value);
void duart_wait_a(Duart68681 *d, int characters);
void duart_wait_b(Duart68681 *d, int characters);
void duart_queue_character_a(Duart68681 *d, uint8_t value);
void duart_queue_character_b(Duart68681 *d, uint8_t value);
void duart_queue_a(Duart68681 *d, const uint8_t *data, uint8_t length);
void duart_queue_b(Duart68681 *d, const uint8_t *data, uint8_t length, uint8_t option);
#endif
