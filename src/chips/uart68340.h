/* The two serial ports of a 68340. Like a 68681, with a few differences. Used by Pluto 5, System 80 and MPU5's program card. */
#ifndef UART68340_H
#define UART68340_H
#include "chips.h"
#define UART68340_QUEUE 60

typedef struct {
    uint32_t (*inputs)(void *machine);                        /* the input pins */
    uint32_t (*clock)(void *machine);                         /* the processor's cycles per second */
} Uart68340Host;
typedef struct { void (*fn)(void *to, uint8_t outputs, uint8_t changed); void *to; } OutputsCallback;

/* Two of a thing: port A and port B. */
typedef struct {
    uint8_t module_low, module_high, interrupt_level, vector, aux_control, input_change, interrupt_mask, interrupts, output_mode;      /* 00 MCR ILR IVR ACR IPCR IER ISR OPCR */
    uint8_t mode2[2], mode1[2], clock_select[2], status[2], command[2], unknown_13;      /* 09 */
    int32_t tx_data[2];                                       /* 14, -1 if there is none */
    uint8_t unknown_1c[2], rts[2], cts[2], rx_on[2], tx_on[2], unknown_26[6];      /* 1C */
    int32_t tx_left[2];                                       /* 2C */
    uint8_t tx_shift[2], queue_started, queue_address, fifo_full[2], queue_count, queue_at;      /* 34. queue_address: the first character of what is received is an address */
    int32_t queue_wait[2], character[4];                      /* 3C, 44 cycles per character: A sent, A received, B sent, B received */
    uint8_t queue[2][UART68340_QUEUE], queue_b_end, queue_b_at, fifo_a[4], fifo_a_count, fifo_b[4], fifo_b_count;      /* 54, CC characters still to be received */
    void *machine;                                            /* D8 */
    uint8_t outputs, new_outputs, unknown_de[2]; uint32_t busy, baud[4];      /* DC (4 more from here on in 64-bit builds), E4 as character */
    ByteCallback sent[2];                                     /* F4 */
    OutputsCallback set_outputs;                              /* 104 */
} Uart68340;
_Static_assert(offsetof(Uart68340, tx_data) == 0x14 && offsetof(Uart68340, queue) == 0x54 && offsetof(Uart68340, fifo_a_count) == 0xD2 && offsetof(Uart68340, machine) == 0xD8, "layout");
#if UINTPTR_MAX == 0xFFFFFFFF
_Static_assert(offsetof(Uart68340, sent) == 0xF4 && offsetof(Uart68340, set_outputs) == 0x104, "layout");
#endif

void uart68340_reset(Uart68340 *u, int keep_module);
void uart68340_write(Uart68340 *u, const Uart68340Host *host, uint32_t address, uint8_t value);
uint8_t uart68340_read(Uart68340 *u, const Uart68340Host *host, uint32_t address);
void uart68340_run(Uart68340 *u, int32_t cycles);
void uart68340_update_timing(Uart68340 *u, const Uart68340Host *host);
/* Characters that will be received one after the other, at the right speed. */
void uart68340_queue_a(Uart68340 *u, const uint8_t *data, int32_t length, uint8_t address_first);      /* instead of any others */
void uart68340_add_a(Uart68340 *u, const uint8_t *data, int32_t length);
void uart68340_add_b(Uart68340 *u, const uint8_t *data, int32_t length);
void uart68340_receive_a(Uart68340 *u, uint8_t value);        /* now */
void uart68340_receive_b(Uart68340 *u, uint8_t value);
#endif
