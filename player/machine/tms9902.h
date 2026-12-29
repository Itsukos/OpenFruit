// Texas Instruments TMS9902: a serial line and a timer. Programs reach it one bit at a time.
#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <functional>
#include <span>
class Tms9902 {
public:
    Tms9902() { reset(); }
    std::function<void(uint8_t)> sent;
    bool own_clear_to_send = false;                                                     // the line that allows it to send is connected to its own request
    void reset() {
        chosen = LOAD_ALL; enabled = pending = 0; status = SEND_EMPTY | SHIFT_EMPTY; control = 0; divider = 3; timer_length = timer_left = 0; timer_parts = 0; request = active = test = broken = false; clear = true; sending = receiving_wait = 0; received = 0; queue.clear();
    }
    bool interrupt() const { return pending & enabled; }
    bool read(int bit) const {
        const uint8_t p = pending & enabled;
        switch (bit) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: return received >> bit & 1;
        case 9: return status & 7; case 10: return status & 1; case 11: return status & OVERRUN; case 12: return status & 4;
        case 16: return p & RECEIVED; case 17: return p & SENT; case 19: return p & TIMER; case 20: return p & LINES;
        case 21: return status & FULL; case 22: return status & SEND_EMPTY; case 23: return status & SHIFT_EMPTY; case 24: return status & TIMER_LATE; case 25: return status & TIMER_DONE;
        case 26: return active; case 27: return true; case 28: return clear; case 30: return chosen & LOAD_ALL || broken; case 31: return p;
        }
        return false;
    }
    void write(int bit, bool v) {
        if (v) chosen |= 1 << bit & 0x7FFF; else chosen &= ~(1 << bit);
        auto allow = [&](uint8_t which) { pending &= ~which; if (v) enabled |= which; else enabled &= ~which; };
        switch (bit) {
        case 7:                                                                         // the last bit of a register of eight
            if (chosen & LOAD_CONTROL) { control = (uint8_t)chosen; chosen &= ~LOAD_CONTROL; divider = control & 8 ? 4 : 3; }
            else if (chosen & LOAD_TIMER) { timer_length = timer_left = (uint8_t)chosen; chosen &= ~LOAD_TIMER; }
            else if (!(chosen & (LOAD_IN | LOAD_OUT))) { buffer = (uint8_t)chosen; status &= ~SEND_EMPTY; pending &= ~SENT; begin(); }
            return;
        case 10:
            if (chosen & LOAD_IN) { chosen &= ~LOAD_IN; in_time = character(chosen & 0x7FF); }
            if (chosen & LOAD_OUT) { chosen &= ~LOAD_OUT; out_time = character(chosen & 0x7FF); }
            return;
        case 15: test = v; return;
        case 16: request = v; if (v) active = true; else { if (status & SHIFT_EMPTY && status & SEND_EMPTY) active = false; pending &= ~SENT; } if (own_clear_to_send) clear = active; begin(); return;
        case 17: broken = v; return;
        case 18: allow(RECEIVED); status &= ~FULL; return;
        case 19: allow(SENT); if (v && status & SEND_EMPTY) pending |= SENT; return;
        case 20: allow(TIMER); status &= ~(TIMER_LATE | TIMER_DONE); return;
        case 21: allow(LINES); return;
        case 31: reset(); return;
        }
    }
    void receive(uint8_t v) { status &= ~7u; if (status & FULL) status |= OVERRUN; else status &= ~OVERRUN; received = v; status |= FULL; pending |= RECEIVED; }
    void queue_up(std::span<const uint8_t> m) { if (queue.empty()) receiving_wait = in_time; queue.insert(queue.end(), m.begin(), m.end()); }      // arrives with the speed that the program expects
    void run(int cycles) {
        if (timer_length) for (timer_parts += cycles; timer_parts >= (test ? 2 : 64) * divider;) {
            timer_parts -= (test ? 2 : 64) * divider; if (--timer_left > 0) continue;
            timer_left = timer_length; status |= status & TIMER_DONE ? TIMER_LATE | TIMER_DONE : TIMER_DONE; pending |= TIMER;
        }
        if (sending > 0 && (sending -= cycles) <= 0) {
            sending = 0; const uint8_t v = shifting; status |= SHIFT_EMPTY; if (status & SEND_EMPTY && !request) { active = false; if (own_clear_to_send) clear = false; } if (sent) sent(v); begin();
        }
        if (!queue.empty() && (receiving_wait -= cycles) <= 0) { const uint8_t v = queue.front(); queue.pop_front(); receiving_wait = in_time; receive(v); }
    }
private:
    enum { LOAD_OUT = 0x800, LOAD_IN = 0x1000, LOAD_TIMER = 0x2000, LOAD_CONTROL = 0x4000, LOAD_ALL = 0x7800, RECEIVED = 1, SENT = 2, TIMER = 4, LINES = 8 };
    enum { OVERRUN = 2, FULL = 0x20, SEND_EMPTY = 0x40, SHIFT_EMPTY = 0x80, TIMER_LATE = 0x100, TIMER_DONE = 0x200 };
    void begin() { if (sending > 0 || status & SEND_EMPTY || !active || !clear) return; shifting = buffer; status = (status | SEND_EMPTY) & ~SHIFT_EMPTY; pending |= SENT; sending = out_time; }
    int character(int rate) const { const int bits = 7 + (control & 3) + (control >> 5 & 1); return std::max(100, (rate & 0x3FF) * (rate & 0x400 ? 8 : 1) * 2 * divider * bits); }      // cycles
    int divider = 3, timer_length = 0, timer_left = 0, timer_parts = 0, sending = 0, receiving_wait = 0, in_time = 1000, out_time = 1000; int chosen = LOAD_ALL, status = SEND_EMPTY | SHIFT_EMPTY;
    uint8_t enabled = 0, pending = 0, control = 0, buffer = 0, shifting = 0, received = 0; bool request = false, active = false, clear = true, test = false, broken = false; std::deque<uint8_t> queue;
};
