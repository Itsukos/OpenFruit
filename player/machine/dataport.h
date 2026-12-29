// The far end of the data port: a recorder that arcades connect to a machine to log what it does. Machines send events and some refuse to play when nobody answers.
#pragma once
#include <cstdint>
class DataPort {
public:
    void reset() { *this = {}; }
    // One character from the machine. Short commands have a code and a checksum. Those from 0x60 on also have a length and data.
    void receive(uint8_t v, int64_t now, int32_t clock) {
        if (count && now - last > clock / 40) count = 0;                                // half a message: what was missing never came
        last = now; if (!count) { if (!v) return; sum = 0; length = 2; code = v & 0x7F; } else if (count == 1 && code >= 0x60) length = v + 3;
        if (++count < length) { sum += v; return; }
        count = 0; if (v == sum) answer_at = now + REPLY_CYCLES;
    }
    // True when the acknowledgement is due.
    bool answers(int64_t now) { if (answer_at < 0 || now < answer_at) return false; answer_at = -1; return true; }
    static constexpr uint8_t ACKNOWLEDGE = 6;
private:
    static constexpr int REPLY_CYCLES = 50000; int count = 0, length = 0; uint8_t code = 0, sum = 0; int64_t last = 0, answer_at = -1;
};
// A serial line that a program works by itself, a bit at a time: a start bit, eight bits from the lowest on, odd parity and a stop bit.
class WireSerial {
public:
    void reset(int cycles_per_bit) { *this = {}; bit = cycles_per_bit; }
    bool level = true;                                                                  // of the line to the machine
    void send(uint8_t v) { int ones = 0; for (int i = 0; i < 8; i++) ones += v >> i & 1; frame = 0x400u | (ones & 1 ? 0u : 0x200u) | (uint32_t)v << 1; to_go = 11; out_wait = bit; }
    void machine_line(bool high) { if (line && !high && !in_count) { in_count = 1; in_wait = bit / 2; } line = high; }
    // The character from the machine that is complete now, or -1.
    int run(int cycles) {
        if (to_go && (out_wait -= cycles) <= 0) { out_wait += bit; level = frame & 1; frame >>= 1; to_go--; }
        if (!in_count || (in_wait -= cycles) > 0) return -1;
        in_wait += bit; const int n = in_count++;
        if (n == 1) { if (line) in_count = 0; return -1; }                              // too short for a start bit
        if (n <= 9) { value = (uint8_t)(value >> 1 | (line ? 0x80 : 0)); return -1; }
        if (n == 10) return -1;
        in_count = 0; return value;
    }
private:
    int bit = 1433, to_go = 0, out_wait = 0, in_count = 0, in_wait = 0; uint32_t frame = 0; uint8_t value = 0; bool line = true;
};
