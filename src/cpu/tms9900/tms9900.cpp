// Interrupts, reset and the timer of the TMS9980 and TMS9995. The instructions are in tms9980.cpp and tms9995.cpp.
#include "tms_common.h"

static void update_interrupts(Tms9900 *c) {
	if (c->is_9995) {
		u32 wanted = (c->flags & 1 ? c->lines & ~0x10u : c->lines) | c->latches;     // with flag 0 on, the INT4 pin is for the timer
		c->level = wanted ? __builtin_ctz(wanted) : 16;
	}
	c->pending = c->nmi || c->level <= (c->st & 15);
}
static void latch(Tms9900 *c, u32 level, u32 flag) { c->latches |= level; c->flags = static_cast<u16>(c->flags | flag); }

static int32_t interrupt(Tms9900 *c, const Tms9900Host *host, void *to) {
	bool nmi = c->nmi; int level = c->level;
	if (!nmi && (c->no_interrupt || level > (c->st & 15))) return 0;
	c->idle = 0; if (nmi) c->nmi = 0;
	if (!c->is_9995) return tms9980_interrupt(c, nmi ? -1 : level, host, to);
	if (nmi) return tms9995_interrupt(c, 0xFFFC, 0, host, to);
	c->latches &= ~(1u << level); c->flags = static_cast<u16>(c->flags & ~(level == 1 ? 4 : 1 << level));
	return tms9995_interrupt(c, static_cast<u16>(level * 4), static_cast<u16>(level ? level - 1 : 0), host, to);
}

extern "C" int32_t tms9900_step(Tms9900 *c, const Tms9900Host *host, void *to) {
	int32_t time;
	if (c->idle) { time = 2; if (!c->is_9995) host->write_bit(to, 0x1000, 0); }
	else time = c->is_9995 ? tms9995_execute(c, host, to) : tms9980_execute(c, host, to);
	update_interrupts(c);
	time += interrupt(c, host, to);
	if (c->timer && (c->timer -= time) < 1) { c->timer += c->timer_start * 4; latch(c, 8, 8); }
	update_interrupts(c);
	return c->time = time;
}
extern "C" void tms9900_reset(Tms9900 *c, uint32_t is_9995, const Tms9900Host *host, void *to) {
	c->is_9995 = is_9995 & 1; c->idle = c->no_interrupt = 0;
	if (c->is_9995) { c->illegal = 0; c->latches = 0; c->flags &= 0xFFE0; tms9995_timer_setup(c); }
	c->timer_start = 0;
	c->time = c->is_9995 ? tms9995_interrupt(c, 0, 0, host, to) : tms9980_interrupt(c, -2, host, to);
	c->st = 0; update_interrupts(c);
}
extern "C" void tms9900_input(Tms9900 *c, uint32_t line, uint32_t on, const Tms9900Host *host, void *to) {
	if (!c->is_9995) {
		c->nmi = on && line == 2; c->lines = on && line > 2 && line != 7; c->level = c->lines ? static_cast<int32_t>(line - 2) : 16;
		if (on && line < 2) tms9900_reset(c, 0, host, to);
	} else if (line == 0x7F) c->nmi = on;
	else {
		u32 bit = line ? 0x10 : 2;
		if (!(c->lines & bit) == !on) return;
		c->lines ^= bit;
		if (on && line == 1 && c->flags & 1) { if (c->timer_on && !--c->events) { latch(c, 8, 8); c->events = c->timer_start; } }
		else if (on) latch(c, bit, line ? 0x10 : 4);
	}
	update_interrupts(c);
}
