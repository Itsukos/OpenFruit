/* A whole Z180: the processor in src/cpu/z180 with its timers, serial ports, memory copying (DMA), interrupts and memory map. */
#ifndef Z180_CHIP_H
#define Z180_CHIP_H
#include "chips.h"
#include "../cpu/z180/z180.h"

typedef struct {
    int32_t tx_left, rx_left;                                 /* 000 time until the character has gone, or has arrived */
    uint8_t control_a, control_b, status, tx_next;            /* 008 */
    uint8_t tx_now, rx_data, rx_arriving, unknown_00f;        /* 00C the machine puts a character in rx_arriving, then its time in rx_left */
    int32_t rate, character_time;                             /* 010 in bits a second, in cycles */
    uint8_t tx_waiting, unknown_019[3];                       /* 018 tx_next has not been sent yet */
    uint32_t unknown_01c[2];                                  /* 01C */
} Z180Serial;

typedef struct {
    uint32_t previous_pc;                                     /* 000 */
    Z180Registers registers;                                  /* 004 owner: bit 0 and 1 are set while timer_high holds what will be read next */
    uint8_t timer_reads[2], unknown_03e[2];                   /* 03C */
    uint32_t requests;                                        /* 040 DMA requests and "last byte" signals */
    uint8_t io[0x40];                                         /* 044 the registers. 00 to 09 are in serial instead */
    uint32_t map[16];                                         /* 084 where each 4 KB is in memory */
    uint8_t timer_high[2]; uint16_t timer[2]; uint8_t timer_done[2];     /* 0C4 */
    uint8_t nmi_line, nmi, lines[3];                          /* 0CC INT0 to INT2 */
    uint8_t pending[12];                                      /* 0D1 */
    uint8_t after_ei, unknown_0de[2];                         /* 0DD */
    uint32_t unknown_0e0;                                     /* 0E0 */
    uint8_t prescaler, unknown_0e5[7];                        /* 0E4 the timers count once in 20 cycles */
    int32_t left, extra;                                      /* 0EC */
    uint32_t unknown_0f4[6];                                  /* 0F4 */
    Z180Serial serial[2];                                     /* 10C */
} Z180Chip;
_Static_assert(offsetof(Z180Chip, timer_reads) == 0x3C && offsetof(Z180Chip, map) == 0x84 && offsetof(Z180Chip, timer) == 0xC6 && offsetof(Z180Chip, pending) == 0xD1 && offsetof(Z180Chip, after_ei) == 0xDD && offsetof(Z180Chip, left) == 0xEC && offsetof(Z180Chip, serial) == 0x10C && sizeof(Z180Serial) == 0x24, "layout");

typedef struct {
    uint8_t (*read)(void *to, uint32_t address);              /* 20-bit addresses */
    void (*write)(void *to, uint32_t address, uint8_t value);
    uint8_t (*in)(void *to, uint32_t port);                   /* also told of the ports inside the chip */
    void (*out)(void *to, uint32_t port, uint8_t value);
    void (*sent)(void *to, uint32_t port, uint8_t value);     /* a character has left serial port 0 or 1 */
} Z180ChipHost;

enum { Z180_INT0, Z180_INT1, Z180_INT2, Z180_NMI };
void z180_chip_reset(Z180Chip *c);
void z180_chip_line(Z180Chip *c, uint32_t line, uint8_t on);
int32_t z180_chip_run(Z180Chip *c, const Z180ChipHost *host, void *to);      /* about 200 cycles. Returns how many it really ran */
/* Parts of z180_chip_run, for the tests: one instruction whose first byte has been read, and the start of an interrupt. Both return their time. */
uint32_t z180_chip_instruction(Z180Chip *c, uint8_t first, const Z180ChipHost *host, void *to);
uint32_t z180_chip_interrupt(Z180Chip *c, uint32_t source, const Z180ChipHost *host, void *to);
#endif
