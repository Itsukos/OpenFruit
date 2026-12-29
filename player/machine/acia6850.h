// Motorola 6850: one serial line.
#pragma once
#include <cstdint>
class Acia6850 {
public:
    explicit Acia6850(int cycles_per_clock, bool joined = false) : unit(cycles_per_clock), quiet(joined), no_carrier(joined) {}        // joined: the other side starts without a request
    void reset() { *this = Acia6850(unit, quiet); }
    uint8_t status() const { return (uint8_t)((full ? 1 : 0) | (waits || held ? 0 : 2) | (lost ? 0x20 : 0) | (no_carrier || carrier_lost ? 4 : 0) | (interrupt() ? 0x80 : 0)); }
    bool interrupt() const { return (control & 0x80 && (full || lost || carrier_lost)) || ((control & 0x60) == 0x20 && !waits && !held); }
    uint8_t read() { full = lost = carrier_lost = false; return in; }
    void set(uint8_t v) { if ((v & 3) == 3) { bool n = no_carrier, h = held; reset(); no_carrier = n; held = h; } started = true; control = v; }
    bool request() const { return (started || !quiet) && (control & 0x60) != 0x40; }                             // RTS: ready to receive, which the other side sees as the carrier
    void hold(bool on) { held = on; }                                                    // CTS: the other side is not ready for a character
    void carrier(bool there) { if (!there && !no_carrier) carrier_lost = true; no_carrier = !there; }
    void write(uint8_t v) { out = v; waits = true; }
    void receive(uint8_t v) { if (full) lost = true; else { in = v; full = true; } }
    // sent(character) when one has gone out.
    template <class Sent> void run(int cycles, Sent &&sent) {
        if (waits && !busy) { static constexpr uint8_t bits[8] = { 10, 10, 9, 9, 10, 9, 10, 10 }; shift = out; waits = false; busy = bits[control >> 2 & 7] * unit * ((control & 3) == 0 ? 1 : (control & 3) == 1 ? 16 : 64); }
        if (busy && (busy -= cycles) <= 0) { busy = 0; sent(shift); }
    }
private:
    int unit; bool quiet, no_carrier, started = false, carrier_lost = false, held = false; int busy = 0; uint8_t control = 0, in = 0, out = 0, shift = 0; bool full = false, lost = false, waits = false;
};
