/* Motorola 6821 PIA. See pia6821.h. */
#include "pia6821.h"

enum { A, B };
enum { C1_INTERRUPT = 1, C1_RISING = 2, PORT_SELECT = 4, C2_INTERRUPT = 8, C2_RISING = 0x10, C2_OUTPUT = 0x20, C2_FLAG = 0x40, C1_FLAG = 0x80, FLAGS = 0xC0 };
enum { C2_MODE = C2_OUTPUT | C2_RISING };                 /* as an output: C2_OUTPUT alone is a strobe, both bits set it by hand */
enum { C2_HIGH = 8 };                                     /* the same bit as C2_INTERRUPT, when C2 is an output */

static void update_interrupt(Pia6821 *p, int port) {
    uint8_t c = p->control[port]; uint32_t bit = 1u << port, shared = bit << (p->number * 2 & 31);
    int on = (c & (C1_FLAG | C1_INTERRUPT)) == (C1_FLAG | C1_INTERRUPT) || (c & (C2_FLAG | C2_OUTPUT | C2_INTERRUPT)) == (C2_FLAG | C2_INTERRUPT);
    p->interrupt[port] = (uint8_t)on;
    if (on) p->interrupts |= bit; else p->interrupts &= ~bit;
    if (!p->shared_interrupts) return;
    if (on) *p->shared_interrupts |= shared; else *p->shared_interrupts &= ~shared;
}
void pia_update_interrupt_a(Pia6821 *p) { update_interrupt(p, A); }
void pia_update_interrupt_b(Pia6821 *p) { update_interrupt(p, B); }

/* Follows a line, and says whether it just made the transition the control register asks for. */
static int transition(uint8_t *line, int level, int rising) {
    level = level != 0;
    if (*line == level) return 0;
    *line = (uint8_t)level;
    return level == (rising != 0);
}

static void set_c2(Pia6821 *p, int port, int level) {
    p->c2_outside[port] = level != 0;
    if (transition(&p->line[port].c2, level, p->control[port] & C2_RISING)) { p->control[port] |= C2_FLAG; update_interrupt(p, port); }
}
void pia_set_ca2(Pia6821 *p, int level) { set_c2(p, A, level); }
void pia_set_cb2(Pia6821 *p, int level) { set_c2(p, B, level); }

static void set_c1(Pia6821 *p, int port, int level) {
    if (!transition(&p->line[port].c1, level, p->control[port] & C1_RISING)) return;
    p->control[port] |= C1_FLAG; update_interrupt(p, port);
    if (p->strobe[port] && (p->control[port] & (C2_MODE | C2_HIGH)) == C2_OUTPUT) {      /* the other side has answered */
        chip_message(port ? "PIA%d Write Strobe cb1 transition" : "PIA%d Read Strobe ca1 transition", p->number);
        p->strobe[port] = 0; set_c2(p, port, 1);
    }
}
void pia_set_ca1(Pia6821 *p, int level) { set_c1(p, A, level); }
void pia_set_cb1(Pia6821 *p, int level) { set_c1(p, B, level); }

void pia_connect(Pia6821 *p, uint8_t number, uint32_t *shared_interrupts) { p->number = number; p->shared_interrupts = shared_interrupts; }

void pia_reset(Pia6821 *p) {
    for (int port = A; port <= B; port++) {
        p->control[port] = p->output[port] = p->input[port] = p->changed[port] = p->direction[port] = 0;
        p->line[port].c1 = p->line[port].c2 = p->c2_changed[port] = p->strobe[port] = p->interrupt[port] = 0;
        p->c2_outside[port] = 1;
    }
    p->interrupts = 0;
    if (p->shared_interrupts) *p->shared_interrupts &= ~(3u << (p->number * 2 & 31));
}

uint8_t pia_read(Pia6821 *p, uint8_t reg) {
    int port = reg >> 1 & 1; uint8_t outputs = p->direction[port];
    p->strobe[A] = 0;
    if (reg & 1) return p->control[port];
    if (!(p->control[port] & PORT_SELECT)) return outputs;
    uint8_t value = (p->output[port] & outputs) | (p->input[port] & ~outputs);
    p->control[port] &= ~FLAGS; update_interrupt(p, port);
    if (port == A && (p->control[A] & C2_MODE) == C2_OUTPUT) {
        chip_message("PIA%d Read Strobe ora %02x", p->number, value);
        p->strobe[A] = 1; set_c2(p, A, 0);
    }
    return value;
}

static void write_control(Pia6821 *p, int port, uint8_t value) {
    uint8_t *c2 = &p->line[port].c2, level;
    p->control[port] = (p->control[port] & FLAGS) | (value & ~FLAGS);
    if ((value & C2_MODE) == C2_MODE) {                               /* the program sets C2 by hand */
        level = (value & C2_HIGH) != 0; p->strobe[port] = 0; p->c2_written[port] = 1;
        if ((*c2 != 0) != level) p->c2_changed[port] = 1;
        *c2 = level;
    } else if (value & C2_OUTPUT) {
        if (value & C2_HIGH) chip_message(port ? "PIA%d Write Strobe E restore  mode not supported %02x" : "PIA%d Read Strobe E restore mode not supported %02x", p->number, value & (C2_MODE | C2_HIGH));
    } else if (port == A) {                                           /* an input again: back to the level from outside. MFME only does this for A */
        if (*c2 != p->c2_outside[A]) p->c2_written[A] = p->c2_changed[A] = 1;
        *c2 = p->c2_outside[A];
    }
    update_interrupt(p, port);
}

void pia_write(Pia6821 *p, uint8_t reg, uint8_t value) {
    int port = reg >> 1 & 1;
    for (int i = A; i <= B; i++) p->changed[i] = p->c2_changed[i] = p->c2_written[i] = p->written[i] = 0;
    p->strobe[B] = 0;
    if (reg & 1) { write_control(p, port, value); return; }
    if (!(p->control[port] & PORT_SELECT)) {
        p->changed[port] = (p->direction[port] ^ value) & ~p->output[port];
        p->written[port] = p->changed[port] != 0; p->direction[port] = value; return;
    }
    p->written[port] = 1; p->changed[port] = (p->output[port] ^ value) & p->direction[port]; p->output[port] = value;
    if (port == B && (p->control[B] & C2_MODE) == C2_OUTPUT) {
        p->strobe[B] = 1; chip_message("PIA%d Write Strobe orb %02x", p->number, value);
        set_c2(p, B, 0);
    }
}
