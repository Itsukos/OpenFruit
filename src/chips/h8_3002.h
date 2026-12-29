/* What is inside an H8/3002 besides the processor: memory, five timers, two serial ports, a watchdog and the choice of the next interrupt. Used by Epoch. */
#ifndef H8_3002_H
#define H8_3002_H
#include "chips.h"
enum { H8_TIMERS = 5, H8_SERIAL_PORTS = 2, H8_VECTORS = 0x40 };

typedef struct {
    uint8_t control, io, interrupts, status;                  /* 00 TCR TIOR TIER TSR */
    uint8_t status_read, unknown_05[3];                       /* 04 flags seen by the program, which it may now clear */
    uint32_t shift, mask, part;                               /* 08 the clock is divided by 1 << shift. part: time that has not been counted */
    uint32_t count, compare[2];                               /* 14 TCNT GRA GRB */
    uint16_t buffer[2];                                       /* 20 BRA BRB, only stored */
    uint8_t vector, unknown_25[3];                            /* 24 the first of its three interrupts */
} H8Timer;

typedef struct { uint8_t mode, divider, control, tx_data, status, status_read, rx_data; } H8SerialPort;      /* SMR BRR SCR TDR SSR - RDR */
typedef struct {
    H8SerialPort port[H8_SERIAL_PORTS];                       /* 00 */
    uint8_t sending[H8_SERIAL_PORTS];                         /* 0E the character on its way out */
    int32_t wait[H8_SERIAL_PORTS];                            /* 10 until it has been sent */
    uint8_t bits[H8_SERIAL_PORTS], unknown_1a[2];             /* 18 in a character, with start and stop */
    int32_t rate[H8_SERIAL_PORTS];                            /* 1C bits a second */
    uint8_t sent[H8_SERIAL_PORTS], sent_ready[H8_SERIAL_PORTS];      /* 24 the last character sent, for the machine, which clears sent_ready */
} H8Serial;

typedef struct {
    uint32_t pc;                                              /* 000 where the program is, only for messages */
    uint8_t interrupt;                                        /* 004 the next one. 40 added: low priority. 80 added: none */
    uint8_t priorities[H8_VECTORS];                           /* 005 */
    uint8_t asleep;                                           /* 045 for the owner */
    uint8_t bad_access;                                       /* 046 set when the program uses a register that does not exist */
    uint8_t unknown_047[0x81];
    uint8_t ram[0x200];                                       /* 0C8 FFFD10 to FFFF0F */
    uint8_t running, synchronise, timer_mode, timer_function, outputs_on, output_levels, unknown_2ce[2];      /* 2C8 TSTR TSNC TMDR TFCR TOER TOCR */
    H8Timer timer[H8_TIMERS];                                 /* 2D0 */
    H8Serial serial;                                          /* 398 */
    uint8_t wait_control, system_control, mode, edges;        /* 3C0 WCER SYSCR MDCR ISCR */
    uint8_t lines_on, lines, lines_read, high_a, high_b;      /* 3C4 IER ISR - IPRA IPRB */
    uint8_t watchdog, unknown_3ca[2];                         /* 3C9 TCSR */
    uint32_t watchdog_count, watchdog_shift, watchdog_part;   /* 3CC TCNT */
    uint8_t ram_on, one_mask, bus_release, no_interrupt;      /* 3D8 RAME and UE of SYSCR, BRCR, and one for the owner */
    int32_t time;                                             /* 3DC for the owner */
    uint8_t watchdog_reset, unknown_3e1[3];                   /* 3E0 the watchdog wants to reset the machine */
} H8Chip;
_Static_assert(offsetof(H8Chip, ram) == 0xC8 && offsetof(H8Chip, timer) == 0x2D0 && offsetof(H8Chip, serial) == 0x398 && offsetof(H8Chip, wait_control) == 0x3C0 && offsetof(H8Chip, watchdog) == 0x3C9 && offsetof(H8Chip, time) == 0x3DC && sizeof(H8Timer) == 0x28 && sizeof(H8Serial) == 0x28, "layout");

typedef struct {                                              /* everything outside the chip */
    uint8_t (*read8)(void *to, uint32_t address);
    uint16_t (*read16)(void *to, uint32_t address);
    void (*write8)(void *to, uint32_t address, uint8_t value);
    void (*write16)(void *to, uint32_t address, uint16_t value);
    uint8_t (*read_port)(void *to, uint32_t address);         /* ports, by the address of their register */
    void (*write_port)(void *to, uint32_t address, uint8_t value);
} H8ChipHost;

void h8_chip_reset(H8Chip *h);
void h8_chip_run(H8Chip *h, int32_t time);                    /* also chooses the next interrupt */
void h8_chip_line(H8Chip *h, uint32_t line);                  /* interrupt lines 0 to 5 */
uint8_t h8_chip_read8(H8Chip *h, uint32_t address, const H8ChipHost *host, void *to);
uint16_t h8_chip_read16(H8Chip *h, uint32_t address, const H8ChipHost *host, void *to);
void h8_chip_write8(H8Chip *h, uint32_t address, uint8_t value, const H8ChipHost *host, void *to);
void h8_chip_write16(H8Chip *h, uint32_t address, uint16_t value, const H8ChipHost *host, void *to);

void h8_serial_reset(H8Serial *s);
void h8_serial_run(H8Serial *s, int32_t time);
uint8_t h8_serial_read(H8Serial *s, uint32_t address);
void h8_serial_write(H8Serial *s, uint32_t address, uint8_t value);
void h8_serial_receive(H8Serial *s, uint8_t value, uint32_t port);
#endif
