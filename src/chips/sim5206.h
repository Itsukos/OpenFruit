/* The part of a 5206 that decides which chip answers at which address, and the watchdog's setting. Used by Epoch.
   Registers are kept in reverse byte order: offset FF is the first one. */
#ifndef SIM5206_H
#define SIM5206_H
#include "chips.h"
#define SIM5206_SELECTS 8

typedef struct {
    union { uint8_t bytes[0x104]; struct { uint8_t unknown_00[0x100], started; }; };      /* started: the first chip select has been set, so it no longer answers everywhere */
    struct { uint32_t wait, base, mask, spaces, writable; } select[SIM5206_SELECTS];      /* 104 */
    uint32_t unknown_1a4, unknown_1a8[4], watchdog_cycles, unknown_1bc[2];                /* 1A4, 1B8 */
    void *machine;                                            /* 1C4 */
} Sim5206;
#if UINTPTR_MAX == 0xFFFFFFFF
_Static_assert(offsetof(Sim5206, select) == 0x104 && offsetof(Sim5206, watchdog_cycles) == 0x1B8 && offsetof(Sim5206, machine) == 0x1C4, "layout");
#endif

typedef uint32_t (*ProgramCounter)(void *machine);            /* only for messages */
void sim5206_reset(Sim5206 *s);
uint8_t sim5206_read8(const Sim5206 *s, uint32_t offset);
uint16_t sim5206_read16(const Sim5206 *s, uint32_t offset);
uint32_t sim5206_read32(const Sim5206 *s, uint32_t offset);
void sim5206_write8(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint8_t value);
void sim5206_write16(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint16_t value);
void sim5206_write32(Sim5206 *s, ProgramCounter pc, uint32_t offset, uint32_t value);
#endif
