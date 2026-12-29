/* The chips made to go with the Z80: CTC (four counters), PIO (two parallel ports) and SIO (two serial ports). MMM and Proconn machines use them. */
#ifndef Z80_FAMILY_H
#define Z80_FAMILY_H
#include "chips.h"

typedef struct {
    uint32_t unknown_00, control, constant;                   /* 00 */
    int32_t counter;                                          /* 0C */
    uint32_t interrupt;                                       /* 10 1 wanted, 2 being handled */
    uint32_t elapsed, shift, mask;                            /* 14 cycles not counted yet; the prescaler, 16 or 256 */
} Z80CtcChannel;
typedef struct { uint32_t vector; Z80CtcChannel channel[4]; } Z80Ctc;
void z80ctc_reset(Z80Ctc *c);
void z80ctc_write(Z80Ctc *c, uint32_t channel, uint8_t value);
uint32_t z80ctc_read(const Z80Ctc *c, uint32_t channel);
void z80ctc_run(Z80Ctc *c, int32_t cycles);
uint32_t z80ctc_interrupt_wanted(const Z80Ctc *c);            /* 0 for none */
uint32_t z80ctc_acknowledge(Z80Ctc *c);                       /* starts the interrupt and returns its vector */
void z80ctc_return(Z80Ctc *c);                                /* RETI */

typedef struct {
    uint32_t vector[2], unknown_08[3];                        /* 00 */
    uint32_t mode[2];                                         /* 14 0 out, 1 in, 2 both, 3 bit by bit; 13 when the directions come next */
    uint32_t control[2], mask[2], directions[2];              /* 1C 1 in directions is an input */
    uint32_t ready[2], in[2], out[2], changed[2];             /* 34 changed: bits that the last write changed */
    uint8_t written[2], unknown_56[2];                        /* 54 */
    uint32_t unknown_58[2], interrupt[2];                     /* 58 */
} Z80Pio;
_Static_assert(offsetof(Z80Pio, ready) == 0x34 && offsetof(Z80Pio, written) == 0x54 && offsetof(Z80Pio, interrupt) == 0x60, "layout");
void z80pio_reset(Z80Pio *p);
void z80pio_write(Z80Pio *p, uint32_t reg, uint8_t value);    /* bit 0 is the port, bit 1 is set for control */
uint32_t z80pio_read(Z80Pio *p, uint32_t reg);

typedef struct {
    uint8_t wr[8];                                            /* 00 */
    union { uint8_t rr[8]; struct { uint8_t rr0, rr1, rr2, received[3], tx_next, tx_now; }; };      /* 08 only the first three are registers */
    uint8_t sent_character, unknown_11[3];                    /* 10 */
    int32_t tx_count, rx_count, tx_left, rx_left;             /* 14 characters waiting; time left */
    int32_t tx_time, rx_time, tx_clock, rx_clock;             /* 24 time of a character; clocks in Hz */
    uint32_t unknown_34;                                      /* 34 */
    uint8_t lines, sent, unknown_3a[2];                       /* 38 CTS and DCD as in rr[0]; sent is for the machine */
} Z80SioPort;
typedef struct { uint32_t unknown_00; int32_t clock; Z80SioPort port[2]; } Z80Sio;
_Static_assert(sizeof(Z80SioPort) == 0x3C && offsetof(Z80SioPort, tx_time) == 0x24 && offsetof(Z80SioPort, lines) == 0x38, "layout");
void z80sio_reset(Z80Sio *s);
void z80sio_reset_port(Z80Sio *s, uint32_t port);
void z80sio_write(Z80Sio *s, uint32_t reg, uint8_t value);    /* bit 0 is the port, bit 1 is set for control */
uint8_t z80sio_read(Z80Sio *s, uint32_t reg);
void z80sio_run(Z80Sio *s, int32_t cycles);
void z80sio_receive(Z80Sio *s, uint8_t value);                /* on port 0 */
void z80sio_set_lines(Z80Sio *s, uint8_t lines);              /* bits 0 and 1 are DCD and CTS of port 0, 2 and 3 of port 1 */
void z80sio_set_clock(Z80Sio *s, uint32_t port, int32_t clock, int32_t serial_clock);
#endif
