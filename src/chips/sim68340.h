/* What a 68340 has around its processor: chip selects, two ports, the periodic interrupt, the watchdog and the clock. Used by Pluto 5, System 80 and MPU5's program card.
   Registers are kept in reverse byte order: offset 5F is the first one. */
#ifndef SIM68340_H
#define SIM68340_H
#include "chips.h"
#define SIM68340_SELECTS 4

typedef struct {
    uint32_t (*read_a)(void *machine), (*read_b)(void *machine);
    void (*write_a)(void *machine, uint8_t value), (*write_b)(void *machine, uint8_t value);
    void (*interrupt)(void *machine, uint32_t level, uint32_t vector);
    uint32_t (*clock)(void *machine);                         /* cycles per second */
    void (*set_clock)(void *machine, uint32_t clock);
} Sim68340Host;

typedef struct {
    union {
        uint8_t bytes[0x60];
        struct {
            struct { uint32_t base, mask; } select_register[SIM68340_SELECTS];      /* 00, the last chip select first */
            uint32_t unknown_20[6]; uint16_t service, period, interrupt, protection;      /* 38 SWSR PITR PICR SYPCR */
            uint16_t pins_b, direction_b, data_b_2, data_b, pins_a2, pins_a1, direction_a, data_a;      /* 40 PPARB DDRB PORTB1 PORTB PPARA2 PPARA1 DDRA PORTA */
            uint32_t unknown_50[2]; uint8_t reset_status, autovector; uint16_t clock_control, unknown_5c, module;      /* 50, 58 RSR AVR SYNCR, 5E MCR */
        };
    };
    uint32_t period_cycles, period_length; uint8_t period_left, unknown_69[3];      /* 60 */
    void *machine;                                            /* 6C */
    uint8_t period_interrupt, unknown_71[3]; uint32_t unknown_74[4], unknown_84;      /* 70 */
    struct { uint32_t mask, spaces_ignored, base, space, wait; } select[SIM68340_SELECTS];      /* 88 what MFME's debugger shows */
    uint32_t unknown_d8, mask[SIM68340_SELECTS], unknown_ec, base[SIM68340_SELECTS]; struct { uint32_t ignored, value; } space[SIM68340_SELECTS];      /* D8, DC, F0, 100 */
    uint8_t output_a, input_a, changed_a, output_b, input_b, unknown_125, last_direction_a, changed_direction_a, last_direction_b, changed_direction_b, last_service, unknown_12b;      /* 120 */
    int32_t watchdog_cycles, watchdog_length; uint8_t watchdog_expired;      /* 12C */
} Sim68340;
#if UINTPTR_MAX == 0xFFFFFFFF
_Static_assert(offsetof(Sim68340, machine) == 0x6C && offsetof(Sim68340, select) == 0x88 && offsetof(Sim68340, mask) == 0xDC && offsetof(Sim68340, space) == 0x100 && offsetof(Sim68340, output_a) == 0x120 && offsetof(Sim68340, watchdog_expired) == 0x134, "layout");
#endif

void sim68340_reset(Sim68340 *s);
uint8_t sim68340_read8(Sim68340 *s, const Sim68340Host *host, uint32_t offset);
uint16_t sim68340_read16(Sim68340 *s, const Sim68340Host *host, uint32_t offset);
uint32_t sim68340_read32(const Sim68340 *s, uint32_t offset);
void sim68340_write8(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint8_t value);
void sim68340_write16(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint16_t value);
void sim68340_write32(Sim68340 *s, const Sim68340Host *host, uint32_t offset, uint32_t value);
void sim68340_run(Sim68340 *s, int32_t cycles);
void sim68340_interrupt(Sim68340 *s, const Sim68340Host *host, uint32_t level, uint32_t vector);
int sim68340_find(const Sim68340 *s, uint32_t address, uint32_t space);              /* which chip select, 1 to 4, or 0. For reading */
int sim68340_find_writable(const Sim68340 *s, uint32_t address, uint32_t space);
#endif
