/* Zilog 8530 serial chip with two ports. The MPU4 machines with a plasma display use it. */
#ifndef SCC8530_H
#define SCC8530_H
#include "chips.h"

typedef struct {
    uint8_t wr[16], rr[16], received[3], rx_count;            /* 00 */
    int16_t counter;                                          /* 24 of the bit rate */
    uint8_t elapsed, shift, tx_bits, tx_data;                 /* 26 the counter counts once in 1 << shift cycles; tx_bits is how many are left */
    uint8_t unknown_2a, reg;                                  /* 2A the register the next access is for */
    uint8_t dtr, rts, rts_changed, old_wr5;                   /* 2C */
} SccPort;
typedef struct {
    uint32_t speed;                                           /* 00 */
    SccPort port[2];                                          /* 04 A is 0 */
    ByteCallback set_dtr[2], sent[2];                         /* 64 */
} Scc8530;
_Static_assert(sizeof(SccPort) == 0x30 && offsetof(SccPort, tx_bits) == 0x28 && offsetof(Scc8530, port) == 4, "layout");
void scc_connect(Scc8530 *s);                                 /* the first time */
void scc_reset(Scc8530 *s, uint32_t speed);
void scc_reset_port(Scc8530 *s, uint32_t port);
uint8_t scc_read(Scc8530 *s, uint32_t address);               /* 0 and 2 are the registers of port B and A, 1 and 3 the characters */
void scc_write(Scc8530 *s, uint32_t address, uint8_t value);
void scc_run(Scc8530 *s, uint8_t cycles);
uint8_t scc_interrupt_wanted(const Scc8530 *s);
void scc_receive(Scc8530 *s, uint32_t port, uint8_t value);
uint8_t scc_next_bit(Scc8530 *s, uint32_t port);              /* for a port whose clock comes from outside: the bit it sends now */
#endif
