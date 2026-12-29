// The random number boards some countries asked for, on a serial line. One sends four characters when asked, the other never stops.
#pragma once
#include <array>
#include <cstdint>
#include <random>
class ChanceBoard {
public:
    enum Model { NONE, ASKED, STREAM };
    Model model = NONE;
    void ask(uint8_t v) { if (model != ASKED || (v != ' ' && v != 'G')) return; uint8_t a = any(), b = any(); data = { a, b, (uint8_t)~a, (uint8_t)~b }; at = 0; left = 4; }
    bool ready() const { return model == STREAM || (model == ASKED && left > 0); }
    uint8_t next() {
        if (model == ASKED) { left--; return data[at++ & 3]; }
        if (!at) data = { 4, 3, 2, 1, any(), any(), any(), any(), 0 };
        uint8_t v = data[at]; at = (at + 1) % 9; return v;
    }
private:
    uint8_t any() { return (uint8_t)(numbers() >> 8); }
    std::minstd_rand numbers{ std::random_device{}() }; std::array<uint8_t, 9> data{}; size_t at = 0; int left = 0;
};
