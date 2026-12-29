/* The serial port inside a 68307. A single channel of a 68681 with a few differences. Used by Scorpion 4. */
#ifndef UART68307_H
#define UART68307_H
#include "chips.h"
#define UART68307_HISTORY 60

typedef struct {
    uint8_t mode1, mode2, status, clock_select, command;      /* 00 UMR1 UMR2 USR UCSR UCR */
    uint8_t unknown_05, tx_data;                              /* 05 */
    uint8_t input_change, aux_control;                        /* 07 UIPCR UACR */
    uint8_t interrupts, interrupt_mask;                       /* 09 UISR UIMR */
    uint8_t divider_high, divider_low, vector;                /* 0B UBG1 UBG2 UIVR */
    uint8_t inputs, outputs;                                  /* 0E UIP UOP */
    uint8_t mode_second, unknown_11[3];                       /* 10 the next mode access is to mode2 */
    uint32_t busy;                                            /* 14 */
    uint8_t unknown_18[4];
    uint8_t history[UART68307_HISTORY];                       /* 1C the last characters sent */
    uint8_t unknown_58[0x40];
    ByteCallback sent;                                        /* 98 */
    uint8_t rx_enabled, unknown_a1, tx_enabled, unknown_a3[3];      /* A0 (8 more from here on in 64-bit builds) */
    uint8_t tx_wait, unknown_a7, history_at, unknown_a9[3];   /* A6 bits left to send */
    uint8_t fifo[3], unknown_af[0x25], fifo_count;            /* AC, D4 */
} Uart68307;
_Static_assert(offsetof(Uart68307, busy) == 0x14 && offsetof(Uart68307, sent) == 0x98, "layout");

void uart68307_reset(Uart68307 *u);
uint8_t uart68307_read(Uart68307 *u, uint32_t address);
void uart68307_write(Uart68307 *u, uint32_t address, uint8_t value);
void uart68307_clock(Uart68307 *u);                           /* one bit */
void uart68307_receive(Uart68307 *u, uint8_t value);
#endif
