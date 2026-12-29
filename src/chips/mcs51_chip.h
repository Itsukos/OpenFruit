/* A whole 8051, 8052, 80C52 or 80C552: the processor in src/cpu/mcs51 with its memory, timers, serial port, ports and interrupts. */
#ifndef MCS51_CHIP_H
#define MCS51_CHIP_H
#include "chips.h"
enum { MCS51_8052 = 1, MCS51_POWER_SAVING = 2, MCS51_80C52 = 7, MCS51_80C552 = 0x17 };      /* features. 0 for an 8051. Power saving is any of 2, 4 and 10 */

typedef struct {
    uint16_t previous_pc, pc;                                 /* 000 */
    uint8_t features, unknown_005, changes, unknown_007;      /* 004 changes: 1 while an instruction reads a port to change it */
    int32_t time, ram_top, interrupts;                        /* 008 of this instruction, last address of the RAM, number of interrupts */
    uint32_t parity_old, lines;                               /* 014 the accumulator may have changed; the last state of each line */
    int32_t pulses[3], capture_pulses;                        /* 01C on the inputs of the timers */
    int32_t level;                                            /* 02C of the interrupt being handled, or -1 */
    uint8_t active, levels[8], pointer_choice, unknown_03a[2];      /* 030 the levels being handled, the level of each interrupt, the register that chooses the data pointer */
    int32_t left;                                             /* 03C */
    uint8_t tx_data, tx_bits, unknown_042[2];                 /* 040 */
    int32_t rate_half, rx_clock, tx_clock;                    /* 044 */
    uint8_t rx_bits, sent, rx_data, rx_ready, bit9;           /* 050 sent and rx_ready are for the machine */
    uint8_t unknown_055[0x1B], unlock;                        /* 055 */
    uint8_t ram[0x100], special[0x100];                       /* 071 171 special registers start at 80 */
    uint8_t unknown_271[3];
} Mcs51Chip;
_Static_assert(offsetof(Mcs51Chip, time) == 8 && offsetof(Mcs51Chip, level) == 0x2C && offsetof(Mcs51Chip, pointer_choice) == 0x39 && offsetof(Mcs51Chip, rx_bits) == 0x50 && offsetof(Mcs51Chip, unlock) == 0x70 && offsetof(Mcs51Chip, special) == 0x171, "layout");

typedef struct {
    uint8_t (*program)(void *to, uint32_t address);
    uint8_t (*read_port)(void *to, uint32_t port);            /* 0 to 3 */
    void (*write_port)(void *to, uint32_t port, uint8_t value);
    uint8_t (*read_external)(void *to, uint32_t address);
    void (*write_external)(void *to, uint32_t address, uint8_t value);
    void (*ram_read)(void *to, uint32_t address, uint8_t value);       /* these two only watch, for a debugger */
    void (*ram_written)(void *to, uint32_t address, uint8_t value);
} Mcs51ChipHost;

void mcs51_chip_reset(Mcs51Chip *c, const Mcs51ChipHost *host, void *to);
int32_t mcs51_chip_run(Mcs51Chip *c, const Mcs51ChipHost *host, void *to);      /* one instruction. Returns its time, 0 when switched off */
void mcs51_chip_line(Mcs51Chip *c, uint32_t line, int on);
enum { MCS51_INT0, MCS51_INT1, MCS51_RX, MCS51_T0, MCS51_T1, MCS51_T2, MCS51_T2EX };
#endif
