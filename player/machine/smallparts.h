// Small parts of the boards with a 68340: speech, a memory on two wires, and a display of letters made of dots.
#pragma once
#include "dot_font.h"
#include <algorithm>
#include <array>
#include <cstdint>
constexpr uint8_t turned(int v) { uint8_t r = 0; for (int i = 0; i < 8; i++) r = (uint8_t)(r << 1 | (v >> i & 1)); return r; }

// ADPCM as Oki's chips have it, one sample for each four bits.
class Speech {
public:
    void reset() { signal = -2; step = 0; }
    int next(uint8_t v) {
        static constexpr std::array<int16_t, 49> sizes{ 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552 };
        static constexpr int change[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
        const int size = sizes[(size_t)step]; int d = size / 8 + (v & 1 ? size / 4 : 0) + (v & 2 ? size / 2 : 0) + (v & 4 ? size : 0);
        signal = std::clamp(signal + (v & 8 ? -d : d), -2048, 2047); step = std::clamp(step + change[v & 7], 0, 48); return signal;
    }
private:
    int signal = -2, step = 0;
};

// A memory of 512 bytes on two wires, such as the 24C04.
class SmallMemory {
public:
    explicit SmallMemory(uint8_t address_bits = 0xF0) : mask(address_bits) {}            // which bits of the first byte it compares with its own address
    bool answer = true; std::array<uint8_t, 512> bytes{};                               // what it keeps without power
    void reset() { const auto kept = bytes; *this = SmallMemory(mask); bytes = kept; }
    void lines(bool clock, bool data) {
        if (clock && clock_line && data != data_line) { state = data ? IDLE : ADDRESS; count = shift = 0; answer = true; }       // stop and start
        else if (clock && !clock_line) rise(data); else if (!clock && clock_line && done) { done = false; count = shift = 0; }
        clock_line = clock; data_line = data;
    }
private:
    enum State { IDLE, ADDRESS, PLACE, WRITING, READING } state = IDLE;
    void rise(bool data) {
        if (state == IDLE) return;
        if (count == 8) {                                                               // the ninth bit says that the byte was understood
            done = true; if (state == READING) { answer = true; if (data && !fresh) state = IDLE; fresh = false; } else answer = false; return;
        }
        if (state == READING) { if (!count) out = bytes[at]; answer = out >> (7 - count) & 1; if (++count == 8) at = (at + 1) & 511; return; }
        shift = (uint8_t)(shift << 1 | data); if (++count < 8) return;
        switch (state) {
        case ADDRESS: if ((shift & mask) != 0xA0) { state = IDLE; answer = true; return; } at = (at & 0xFF) | (shift & 2) << 7; if (shift & 1) { state = READING; fresh = true; } else state = PLACE; break;
        case PLACE: at = (at & 0x100) | shift; state = WRITING; break;
        case WRITING: bytes[at] = shift; at = (at & 0x1E0) | ((at + 1) & 0x1F); break;
        default: break;
        }
    }
    uint8_t mask; size_t at = 0; int count = 0; uint8_t shift = 0, out = 0; bool clock_line = true, data_line = true, done = false, fresh = false;
};

// A display of sixteen letters of 5 by 7 dots, on the same lines as the one with segments. Later layouts have this one.
class DotLetters {
public:
    std::array<uint8_t, 96> dots{};
    DotLetters() { for (size_t c = 0x20; c < 0x80; c++) for (size_t i = 0; i < 5; i++) font[c][i] = turned(DOT_FONT[c - 0x20][i]); reset(); }
    void reset() { dots = {}; at = 0; count = 0; mode = 0; left = 0; place = 0; }
    void reset_line(bool high) { if (!high) { reset(); level = true; } running = high; }
    void clock(bool now, bool data) { if (level && !now && running) { shift = (uint8_t)(shift << 1 | data); if (++count == 8) { count = 0; byte(shift); } } level = now; }
private:
    void byte(uint8_t v) {
        if (mode) {
            switch (mode) {
            case 0xB1: if (!left) { letter = (uint8_t)(0x80 | (v & 15)); left = 6; } else { font[letter][6 - (size_t)left] = turned(v); if (!--left) mode = 0; } return;      // a letter of the program's own
            case 0xB2: place = v; mode = 0; return;
            case 0xB4: if (!left) { left = v; return; } [[fallthrough]];
            case 0xB3: if (place < dots.size()) dots[place] = v; place++; if (!--left) mode = 0; return;
            default: if (place < dots.size()) dots[place] = v; mode = 0; return;
            }
        }
        switch (v >> 4) {
        case 9: case 0xC: case 0xD: case 0xE: case 0xF: return;
        case 0xA: at = v & 15; return;
        case 0xB: switch (v) {
            case 0xB1: case 0xB2: case 0xB4: mode = v; break;
            case 0xB3: mode = v; left = 96; place = 0; break;
            case 0xB5: mode = v; std::copy(dots.begin() + 1, dots.end(), dots.begin()); place = 95; break;                  // one column to the left
            case 0xB6: mode = v; std::copy_backward(dots.begin(), dots.end() - 1, dots.end()); place = 0; break;
            case 0xB7: std::copy(dots.begin() + 6, dots.end(), dots.begin()); at = 14; break;
            case 0xB8: dots = {}; at = 15; break;
            } return;
        }
        if (v == '.' || v == ',') { dots[at * 6 + 5] = v == '.' ? 1 : 2; return; }
        at = (at + 1) & 15; std::copy(font[v].begin(), font[v].end(), dots.begin() + (ptrdiff_t)(at * 6));
    }
    std::array<std::array<uint8_t, 6>, 256> font{}; size_t at = 0, place = 0; int count = 0, left = 0; uint8_t shift = 0, mode = 0, letter = 0; bool level = true, running = false;
};
