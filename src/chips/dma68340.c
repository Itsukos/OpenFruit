/* The DMA channels of a 68340. See dma68340.h. */
#include "dma68340.h"

enum { CONTROL_START = 1, CONTROL_MOVE_DESTINATION = 0x400, CONTROL_MOVE_SOURCE = 0x800, CONTROL_REQUEST = 0x30, REQUEST_OUTSIDE_BURST = 0x10, REQUEST_OUTSIDE = 0x30 };
enum { STATUS_ANY = 0x80, STATUS_DONE = 0x40, STATUS_SETUP_WRONG = 8, STATUS_CLEARABLE = 0x7C };
static const uint8_t sizes[4] = { 4, 1, 2, 0 };

void dma68340_reset(Dma68340 *d, int keep_module) {
    for (int i = 0; i < 2; i++) {
        Dma68340Registers *r = &d->channel[i]; r->status = 0; r->control &= ~CONTROL_START; d->last_control[i] = r->control; r->interrupt = 15; if (!keep_module) r->module = 0x80;
    }
    d->running = 0;
}

static void control_written(Dma68340 *d, const DmaHost *host, int i) {
    Dma68340Registers *r = &d->channel[i];
    if (r->control != d->last_control[i]) {
        if (!(r->control & CONTROL_START)) { if (r->left) host->stopped(d->machine, (uint32_t)(1 - i), r->left); }
        else if (!r->left || r->status & (STATUS_ANY | STATUS_CLEARABLE)) { r->control &= ~CONTROL_START; d->running &= ~(1u << i); if (!r->left) r->status |= STATUS_ANY | STATUS_SETUP_WRONG; }
        else {
            d->source_size[i] = sizes[r->control >> 8 & 3]; d->destination_size[i] = sizes[r->control >> 6 & 3];
            host->started(d->machine, (uint32_t)(1 - i), r->source, d->source_size[i], r->left, r->destination); d->running |= 1u << i;
        }
    }
    d->last_control[i] = r->control;
}

static void update_status(Dma68340Registers *r) { if (r->status & STATUS_CLEARABLE) r->status |= STATUS_ANY; else r->status &= ~STATUS_ANY; }

/* Acts on a write that has already been stored. */
static void written(Dma68340 *d, const DmaHost *host, uint32_t offset) {
    int i = 0x3F - offset < 0x20; Dma68340Registers *r = &d->channel[i]; uint32_t address = (i ? 0x3F : 0x1F) - offset;
    switch (address) {
    case 0x00: d->level[i] = r->module >> 8 & 7; break;
    case 0x04: case 0x0B: case 0x0C: case 0x0E: case 0x10: case 0x12: break;
    case 0x08: case 0x09: control_written(d, host, i); break;
    case 0x0A: update_status(r); break;
    case 0x14: case 0x16:
        if (r->left || !(r->control & CONTROL_START)) break;
        r->control &= ~CONTROL_START; d->last_control[i] = r->control; r->status |= STATUS_ANY | STATUS_SETUP_WRONG; host->stopped(d->machine, (uint32_t)(1 - i), r->left); break;
    default: chip_message("base2 %d chan %d", address, 1 - i);
    }
}

uint8_t dma68340_read8(const Dma68340 *d, uint32_t offset) { return d->bytes[offset]; }
uint16_t dma68340_read16(const Dma68340 *d, uint32_t offset) { return (uint16_t)(d->bytes[offset] << 8 | d->bytes[offset - 1]); }
uint32_t dma68340_read32(const Dma68340 *d, uint32_t offset) { return (uint32_t)dma68340_read16(d, offset) << 16 | dma68340_read16(d, offset - 2); }

void dma68340_write8(Dma68340 *d, const DmaHost *host, uint32_t offset, uint8_t value) {
    if (offset == 0x35 || offset == 0x15) value = (uint8_t)(d->bytes[offset] & ~(value & STATUS_CLEARABLE));      /* writing a 1 clears that bit */
    d->bytes[offset] = value; written(d, host, offset);
}
void dma68340_write16(Dma68340 *d, const DmaHost *host, uint32_t offset, uint16_t value) {
    if (offset == 0x37 || offset == 0x17) { int i = offset == 0x37; if (~value & d->channel[i].control & CONTROL_START) d->running &= ~(1u << i); }
    d->bytes[offset] = (uint8_t)(value >> 8); d->bytes[offset - 1] = (uint8_t)value; written(d, host, offset);
}
void dma68340_write32(Dma68340 *d, const DmaHost *host, uint32_t offset, uint32_t value) {
    for (uint32_t i = 0; i < 4; i++) d->bytes[offset - i] = (uint8_t)(value >> (24 - 8 * i));
    written(d, host, offset);
}

static void run(Dma68340 *d, const DmaHost *host, int i) {
    Dma68340Registers *r = &d->channel[i]; int all;
    if (!(r->control & CONTROL_START) || !r->left || r->status & STATUS_CLEARABLE || host->level(d->machine) > d->level[i]) return;
    switch (r->control & CONTROL_REQUEST) {
    case REQUEST_OUTSIDE_BURST: return;
    case REQUEST_OUTSIDE: if (host->waiting(d->machine, (uint32_t)(1 - i))) return; all = 0; break;
    default: all = 1;
    }
    uint32_t from = d->source_size[i], to = d->destination_size[i]; if (!from) return;      /* a size that does not exist. MFME never ends */
    do {
        uint32_t v = host->read(d->machine, r->source, from); if (to) host->write(d->machine, r->destination, to, to == 4 ? v : v & ((1u << 8 * to) - 1));
        if (r->control & CONTROL_MOVE_SOURCE) r->source += from;
        if (r->control & CONTROL_MOVE_DESTINATION) r->destination += to;
        r->left -= from;
    } while (r->left && all);
    if (!r->left) {
        r->status |= STATUS_DONE; r->control &= ~CONTROL_START; d->last_control[i] = r->control; d->running &= ~(1u << i); host->stopped(d->machine, (uint32_t)(1 - i), 0);
    }
    update_status(r);
}
void dma68340_run(Dma68340 *d, const DmaHost *host) { run(d, host, 0); run(d, host, 1); }
