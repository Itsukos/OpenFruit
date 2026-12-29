/* What is inside an HD6303 besides the processor: memory, two timers, a serial port and the ports. Used by spACE and others. */
#ifndef HD6303_H
#define HD6303_H
#include "chips.h"

typedef struct {
    uint8_t waiting, unknown_001[2], direction1, direction2, unknown_005;      /* 000 for the owner; P1DDR P2DDR */
    uint8_t port2, unknown_007[5];                            /* 006 */
    uint8_t ram_control, direction_x, port_x, unknown_00f[2]; /* 00C only set by a reset. What the last two do in MFME is not known */
    uint8_t timer1_control, counter[2], compare1[2], capture[2], timer1_control2;      /* 011 TCSR1 FRC OCR1 ICR TCSR2, high bytes first */
    uint8_t rate, serial_control, rx_data, tx_data, control5; /* 019 RMCR TRCSR1 RDR TDR RP5CR */
    uint8_t port5, direction6, port6, unknown_021;            /* 01E */
    uint8_t compare2[2], timer2_control, timer2_limit, timer2, serial_control2, unknown_028, direction7, control6;      /* 022 OCR2 TCSR3 TCONR T2CNT TRCSR2 - P7DDR P6CSR */
    uint8_t timer2_wait, timer2_divider;                      /* 02B */
    uint8_t unknown_02d[0x40], ram[0x100], unknown_16d[3];    /* 06D the RAM is at 40 to 13F */
    int32_t tx_wait, rx_wait;                                 /* 170 until a character has gone or come */
    uint8_t counter_high, sent, sent_ready;                   /* 178 the last character sent, for the machine, which clears sent_ready */
} Hd6303;
_Static_assert(offsetof(Hd6303, timer1_control) == 0x11 && offsetof(Hd6303, serial_control) == 0x1A && offsetof(Hd6303, compare2) == 0x22 && offsetof(Hd6303, control6) == 0x2A && offsetof(Hd6303, ram) == 0x6D && offsetof(Hd6303, tx_wait) == 0x170, "layout");

typedef struct {
    uint8_t (*read)(void *to, uint32_t address);              /* everything outside the chip */
    void (*write)(void *to, uint32_t address, uint8_t value);
    uint8_t (*read_port)(void *to, uint32_t port);            /* ports 2, 5 and 6 */
    void (*write_port)(void *to, uint32_t port, uint8_t value, uint8_t changed);
} Hd6303Host;

void hd6303_reset(Hd6303 *h);
void hd6303_run(Hd6303 *h, uint32_t cycles);
void hd6303_receive(Hd6303 *h, uint8_t value);
/* Addresses have 16 bits. inside: set if it was in the chip, and for all reads below 28. */
uint8_t hd6303_read(Hd6303 *h, uint32_t address, uint8_t *inside, const Hd6303Host *host, void *to);
void hd6303_write(Hd6303 *h, uint32_t address, uint8_t value, uint8_t *inside, const Hd6303Host *host, void *to);
#endif
