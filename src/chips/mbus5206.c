/* The M-Bus of a 5206. See mbus5206.h. */
#include "mbus5206.h"

enum { MADR = 0, MFDR = 4, MBCR = 8, MBSR = 0xC, MBDR = 0x10 };
enum { CONTROL_ENABLE = 0x80, CONTROL_INTERRUPT = 0x40, CONTROL_START = 0x20, CONTROL_SEND = 0x10, CONTROL_RESTART = 4 };
enum { STATUS_DONE = 0x80, STATUS_BUSY = 0x20, STATUS_LOST = 0x10, STATUS_INTERRUPT = 2, STATUS_NO_ANSWER = 1 };
enum { IDLE, STARTED, ADDRESSING, SENDING, RECEIVING };

/* Clock cycles per bit, for each setting of the clock register. */
static const uint16_t dividers[64] = {
    28, 30, 34, 40, 44, 48, 56, 68, 80, 88, 104, 128, 144, 160, 192, 240, 288, 320, 384, 480, 576, 640, 768, 960, 1152, 1280, 1536, 1920, 2304, 2560, 3072, 3840,
    20, 22, 24, 26, 28, 32, 36, 40, 48, 56, 64, 72, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 448, 512, 640, 768, 896, 1024, 1280, 1536, 1792, 2048
};
static int32_t byte_time(uint8_t clock) { return dividers[clock & 63] * 8; }

void mbus5206_reset(Mbus5206 *m) {
    m->address = m->clock = m->control = m->data = 0; m->status = STATUS_DONE | STATUS_NO_ANSWER;
    m->unknown_1e = m->index = m->state = m->enabled = m->reading = m->stopping = 0; m->left = 0; m->byte_time = byte_time(0);
}

static void write_control(Mbus5206 *m, const MbusHost *host, uint8_t value) {
    if (value & CONTROL_ENABLE) m->enabled = 1;
    else {
        if (m->enabled) { m->enabled = 0; if (m->state == IDLE) m->left = 0; }
        m->state = IDLE; m->status = STATUS_DONE | STATUS_NO_ANSWER;
    }
    if ((m->control ^ value) & CONTROL_START) {
        if (value & CONTROL_START) { m->status |= STATUS_BUSY; m->state = STARTED; host->start(m->machine); }
        else {
            if (m->state != STARTED && m->state != IDLE) host->stop(m->machine, m->chip, m->reading);
            if (m->left > 0) m->stopping = 1; else { m->status &= ~STATUS_BUSY; m->state = IDLE; }
        }
    } else if (value & CONTROL_RESTART) m->state = STARTED;
    m->control = value;
    if (value & CONTROL_INTERRUPT) chip_message("MBUS interrupt enabled");
}

static void write_data(Mbus5206 *m, uint8_t value) {
    m->data = value;
    if (!(m->control & (CONTROL_START | CONTROL_SEND))) return;
    m->status = (uint8_t)((m->status & ~STATUS_DONE) | STATUS_BUSY | STATUS_NO_ANSWER); m->left = m->byte_time;
    if (m->state == STARTED) { m->chip = m->index = value & 0xFE; m->reading = value & 1; m->state = ADDRESSING; }
    else if (m->state == SENDING) m->value = value;
}

void mbus5206_write(Mbus5206 *m, const MbusHost *host, uint32_t address, uint8_t value) {
    switch (address) {
    case MADR: m->address = value; break;
    case MFDR: m->clock = value; m->byte_time = byte_time(value); break;
    case MBCR: write_control(m, host, value); break;
    case MBSR: m->status &= value | ~(STATUS_INTERRUPT | STATUS_LOST); break;
    case MBDR: write_data(m, value); break;
    default: break;
    }
}

uint8_t mbus5206_read(Mbus5206 *m, uint32_t address) {
    switch (address) {
    case MADR: return m->address;
    case MFDR: return m->clock;
    case MBCR: return m->control & ~CONTROL_RESTART;
    case MBSR: return m->status;
    case MBDR: m->status &= ~STATUS_DONE; m->left = m->byte_time; return m->value;      /* the next byte is on its way */
    default: return 0;
    }
}

void mbus5206_run(Mbus5206 *m, const MbusHost *host, int32_t cycles) {
    if (!m->left || (m->left -= cycles) > 0) return;
    m->left = 0; m->status |= STATUS_DONE | STATUS_INTERRUPT;
    if (m->state == ADDRESSING) {
        uint8_t ack = 1; m->state = m->reading ? RECEIVING : SENDING; host->address(m->machine, m->chip & 0xFE, m->reading, &ack);
        if (ack) m->status &= ~STATUS_NO_ANSWER; else m->status |= STATUS_NO_ANSWER;
    } else if (m->state == SENDING) { host->send(m->machine, m->chip, m->index, m->value); m->index++; m->status &= ~STATUS_NO_ANSWER; }
    else if (m->state == RECEIVING) { host->receive(m->machine, m->chip, m->index, &m->value); m->index++; m->status &= ~STATUS_NO_ANSWER; }
    if (m->stopping) { m->state = IDLE; m->stopping = 0; m->status &= ~STATUS_BUSY; }
}
