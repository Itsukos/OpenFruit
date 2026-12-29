/* The 68000 family processor: 68000 (also inside the 68307), CPU32 (68340) and ColdFire. From MAME; see third_party/mame.
   Portable: 32 and 64-bit, no Windows calls. */
#ifndef M68000_H
#define M68000_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

enum { M68K_68000, M68K_CPU32, M68K_COLDFIRE };

/* Registers whose values mean the same to everyone. They belong to the owner, who may read and change them between instructions. */
typedef struct {
    uint32_t dar[16];           /* D0 to D7, then A0 to A7. A7 is the stack pointer in use */
    uint32_t ppc;               /* where the current instruction started */
    uint32_t pc;
    uint32_t sp[4];             /* stack pointers not in use: user, interrupt, none, master */
    uint32_t vbr, sfc, dfc, cacr, caar;
    uint32_t ir;                /* first word of the current instruction */
} M68kRegisters;

/* The status register taken apart. 0 or not, except the last: 0 to 7. */
typedef struct { uint32_t t1, t0, s, m, x, n, not_z, v, c, interrupt_mask; } M68kFlags;

/* What the processor is connected to. Addresses are not limited to the processor's pins: that is up to these functions.
   "to" is whatever was given to m68k_connect. */
typedef struct {
    uint32_t (*fetch_opcode)(void *to, uint32_t address);           /* first word of an instruction */
    uint32_t (*fetch16)(void *to, uint32_t address);                /* the rest of an instruction */
    uint32_t (*fetch32)(void *to, uint32_t address);
    uint32_t (*read8)(void *to, uint32_t address);
    uint32_t (*read16)(void *to, uint32_t address);
    uint32_t (*read32)(void *to, uint32_t address);
    void (*write8)(void *to, uint32_t address, uint32_t value);
    void (*write16)(void *to, uint32_t address, uint32_t value);
    void (*write32)(void *to, uint32_t address, uint32_t value);
    /* MOVES: the program picks the address space, numbered 0 to 7 */
    uint32_t (*read8_space)(void *to, uint32_t address, uint32_t space);
    uint32_t (*read16_space)(void *to, uint32_t address, uint32_t space);
    uint32_t (*read32_space)(void *to, uint32_t address, uint32_t space);
    void (*write8_space)(void *to, uint32_t address, uint32_t space, uint32_t value);
    void (*write16_space)(void *to, uint32_t address, uint32_t space, uint32_t value);
    void (*write32_space)(void *to, uint32_t address, uint32_t space, uint32_t value);
    /* ColdFire: a control register other than the vector base was written. Most say where built-in memory and peripherals appear. Returns 0 if there is no such register */
    int (*write_control)(void *to, uint32_t number, uint32_t value);
    void (*reset)(void *to);                                        /* RESET instruction: reset everything outside the processor */
} M68kHost;

typedef struct M68k M68k;
extern const uint32_t m68k_size;                                    /* bytes of memory each processor needs, aligned to 8 */
void m68k_connect(M68k *cpu, int type, uint32_t jump_mask, M68kRegisters *registers, const M68kHost *host, void *to);     /* jump_mask: address lines kept when jumping */
int m68k_step(M68k *cpu);                                           /* runs one instruction, returns clock cycles. Does not look at m68k_stopped */
int m68k_step_with(M68k *cpu, M68kFlags *flags);                    /* the same, for an owner who keeps the flags too. Takes them from there and puts them back */
int m68k_exception(M68k *cpu, uint32_t vector, uint32_t pc);         /* starts an exception or interrupt that returns to pc, and wakes from STOP. Returns clock cycles. The caller sets the new interrupt level */
uint32_t m68k_status(const M68k *cpu);                              /* the status register */
void m68k_set_status(M68k *cpu, uint32_t value);                    /* also swaps stack pointers */
void m68k_load_status(M68k *cpu, uint32_t value);                   /* sets it without swapping: the registers already match */
int m68k_stopped(const M68k *cpu);                                  /* waiting for an interrupt after a STOP */
void m68k_wake(M68k *cpu);
#ifdef __cplusplus
}
#endif
#endif
