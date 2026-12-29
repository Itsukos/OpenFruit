/* The two serial ports inside a ColdFire 5206. Close relatives of the 68681, but each has its own set of registers.
   Used by Scorpion 5. */
#ifndef UART5206_H
#define UART5206_H
#include "chips.h"
#define UART5206_QUEUE 100

typedef struct {
    uint8_t mode1, mode2, status, clock_select, command;      /* UMR1 UMR2 USR UCSR UCR */
    uint8_t unknown_5, sending;                               /* the character on the line now */
    uint8_t input_change, aux_control;                        /* UIPCR UACR */
    uint8_t interrupts, interrupt_mask;                       /* UISR UIMR */
    uint8_t divider_high, divider_low, vector;                /* UBG1 UBG2 UIVR */
    uint8_t inputs, outputs;                                  /* UIP UOP */
} Uart5206Registers;

typedef struct {
    uint8_t  rx_enabled[2], tx_enabled[2];                    /* 000 */
    uint8_t  unknown_04[4];
    int32_t  tx_wait[2];                                      /* 008 cycles until the character has gone */
    uint8_t  unknown_10[8];
    struct { uint8_t data[3], count; } fifo[2];               /* 018 */
    int32_t  character_cycles[2], rx_wait[2], queued[2];      /* 020 */
    uint8_t  ready[2];                                        /* 038 we accept characters. Drops when the FIFO is full and the program asked for that */
    uint8_t  queue[2][UART5206_QUEUE];                        /* 03A characters on their way to us */
    Uart5206Registers port0;                                  /* 102 */
    uint8_t  mode_second0;                                    /* 112 the next mode access is to mode2 */
    Uart5206Registers port1;                                  /* 113 */
    uint8_t  unknown_123;
    uint32_t busy;                                            /* 124 */
    uint32_t tx_data[2];                                      /* 128 */
    uint8_t  mode_second1, unknown_131[3];                    /* 130 */
    uint32_t baud[2];                                         /* 134 */
    ByteCallback sent[2];                                     /* 13C */
} Uart5206;
_Static_assert(offsetof(Uart5206, port0) == 0x102 && offsetof(Uart5206, port1) == 0x113 && offsetof(Uart5206, baud) == 0x134, "layout");

void uart5206_reset(Uart5206 *u);
uint8_t uart5206_read(Uart5206 *u, uint32_t address);
void uart5206_write(Uart5206 *u, uint32_t address, uint8_t value);
void uart5206_run(Uart5206 *u, int32_t cycles);
void uart5206_receive(Uart5206 *u, int port, uint8_t value);
void uart5206_update_timing(Uart5206 *u, int port);
#endif
