/* The M-Bus of a 5206, also known as I2C: two wires to small chips such as memories. The 5206 is always the master. Used by Epoch. */
#ifndef MBUS5206_H
#define MBUS5206_H
#include "chips.h"

typedef struct {                                              /* what happens on the wires. 'ack' and 'value' are changed by a chip that answers */
    void (*start)(void *machine);
    void (*address)(void *machine, uint8_t address, uint8_t reading, uint8_t *ack);
    void (*stop)(void *machine, uint8_t address, uint8_t reading);
    void (*send)(void *machine, uint8_t address, uint8_t index, uint8_t value);
    void (*receive)(void *machine, uint8_t address, uint8_t index, uint8_t *value);
} MbusHost;

typedef struct {
    uint8_t address, clock, control, status, data, unknown_05[7];      /* 00 MADR MFDR MBCR MBSR MBDR */
    int32_t left, byte_time;                                  /* 0C clock cycles */
    void *machine;                                            /* 14 */
    uint8_t enabled, stopping, chip, reading, value, state, unknown_1e, index;      /* 18 (4 or 8 more from here on in 64-bit builds) */
} Mbus5206;
_Static_assert(offsetof(Mbus5206, machine) == sizeof(void *) * 2 + (sizeof(void *) == 4 ? 12 : 8), "layout");

void mbus5206_reset(Mbus5206 *m);
void mbus5206_write(Mbus5206 *m, const MbusHost *host, uint32_t address, uint8_t value);
uint8_t mbus5206_read(Mbus5206 *m, uint32_t address);
void mbus5206_run(Mbus5206 *m, const MbusHost *host, int32_t cycles);
#endif
