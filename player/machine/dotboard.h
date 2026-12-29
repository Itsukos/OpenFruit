// Bell-Fruit's dot matrix board: 65 by 21 lights with a 6809 and a program of its own. The machine sends it characters and hears when it is busy.
#pragma once
#include "machine.h"
#include "../../src/cpu/m6809/m6809.h"
class DotBoard {
public:
    static constexpr int CLOCK = 2000000;
    std::vector<uint8_t> rom; std::array<uint8_t, MATRIX_ROWS * MATRIX_ACROSS> dots{}; bool changed = false, busy = false;
    bool present() const { return !rom.empty(); } bool full() const { return first != last; }
    void reset(); void run(int cycles); void send(uint8_t v) { waiting[last] = v; last = (last + 1) % waiting.size(); }
private:
    uint8_t read(uint16_t a); void write(uint16_t a, uint8_t v); static const M6809Host host;
    M6809Registers cpu{}; uint8_t state = 0, control = 0; std::array<uint8_t, 0x2000> ram{}; std::array<uint8_t, 10> waiting{}; size_t first = 0, last = 0;
    std::array<uint8_t, MATRIX_ROWS * MATRIX_ACROSS> next{}; size_t at = 0; int left = 0, until_tick = 0; bool tick = false, taken = false;
};
