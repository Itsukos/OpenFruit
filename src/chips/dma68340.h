/* The two DMA channels of a 68340, which copy data without the processor. Used by Pluto 5, System 80 and MPU5's program card.
   Registers are kept in reverse byte order: offset 3F is the first one, of channel 1. The part at 0 here is channel 2. */
#ifndef DMA68340_H
#define DMA68340_H
#include "chips.h"

typedef struct {
    uint32_t unknown_00[2], left, destination, source;        /* 00, 08 BTC DAR SAR */
    uint8_t functions, status; uint16_t control, unknown_18, interrupt, unknown_1c, module;      /* 14 FCR CSR CCR, 1A INTR, 1E MCR */
} Dma68340Registers;

typedef struct {
    union { Dma68340Registers channel[2]; uint8_t bytes[0x40]; };
    uint32_t source_size[2], destination_size[2], level[2];   /* 40. Bytes at a time. level: the processor must not be busy with an interrupt above this */
    uint32_t running; uint16_t last_control[2];               /* 58 a bit per channel, 5C */
    void *machine;                                            /* 60 */
} Dma68340;
_Static_assert(sizeof(Dma68340Registers) == 0x20 && offsetof(Dma68340, machine) == 0x60, "layout");

typedef struct {                                              /* 'channel' is 1 for the first and 0 for the second */
    uint32_t (*read)(void *machine, uint32_t address, uint32_t size);      /* 1, 2 or 4 bytes */
    void (*write)(void *machine, uint32_t address, uint32_t size, uint32_t value);
    int (*waiting)(void *machine, uint32_t channel);          /* an outside device does not want the next piece yet */
    void (*started)(void *machine, uint32_t channel, uint32_t source, uint32_t size, uint32_t left, uint32_t destination);
    void (*stopped)(void *machine, uint32_t channel, uint32_t left);
    uint32_t (*level)(void *machine);                         /* the processor's interrupt level */
} DmaHost;

void dma68340_reset(Dma68340 *d, int keep_module);
void dma68340_run(Dma68340 *d, const DmaHost *host);
uint8_t dma68340_read8(const Dma68340 *d, uint32_t offset);
uint16_t dma68340_read16(const Dma68340 *d, uint32_t offset);
uint32_t dma68340_read32(const Dma68340 *d, uint32_t offset);
void dma68340_write8(Dma68340 *d, const DmaHost *host, uint32_t offset, uint8_t value);
void dma68340_write16(Dma68340 *d, const DmaHost *host, uint32_t offset, uint16_t value);
void dma68340_write32(Dma68340 *d, const DmaHost *host, uint32_t offset, uint32_t value);
#endif
