// What Bell-Fruit's Scorpion 4 and 5 have in common.
#pragma once
#include "machine.h"
#include <algorithm>
#include <ctime>
constexpr uint8_t bcd(int v) { return (uint8_t)(v / 10 << 4 | v % 10); }
inline std::tm time_now() { std::time_t t = std::time(nullptr); std::tm r{}; if (const std::tm *l = std::localtime(&t)) r = *l; r.tm_sec = std::min(r.tm_sec, 59); return r; }

// Answers sixteen bytes with eight that only a machine with the right key can calculate.
struct SecurityChip {
    std::array<uint8_t, 16> key{}, question{}; std::array<uint8_t, 8> answer{};
    void write(int at, uint8_t v) {
        if (at < 0 || at > 15) return;
        question[(size_t)at] = v; if (at != 15) return;
        answer = {}; size_t n = 0;
        for (size_t i = 0; i <= 0x72; i++) {
            const uint8_t b = question[std::min<size_t>(i, 15)]; answer[n] ^= b; unsigned w = answer[n]; if (w & 1) w |= 0x100;
            n = (n + 1) % 8; answer[n] ^= (uint8_t)((b >> 4 | b << 4) + key[w >> 1 & 15] + key[w >> 5]);
        }
    }
};

// Lamps and digits in sixteen rows of sixteen. A row has two bytes, and a level for those of its lamps that are to be dim. Digits can be used as lamps too: those are 'lights'.
class RowLights {
public:
    static constexpr int LIGHTS = 1024;
    RowLights(Outputs &o, int digit_order) : out(o), order(digit_order) { out.lights = LIGHTS; }
    void lamps(size_t k, uint8_t v) { lamp_bits[k] = v; for (size_t i = 0; i < 8; i++) { const uint8_t bit = (uint8_t)(1 << i); out.lamp[k * 8 + i] = v & bit ? lamp_dim.of(k, bit) : 0; } }
    void lamp_level(size_t row, uint8_t v) { lamp_dim.level[row] = v; for (size_t k = row * 2; k < row * 2 + 2; k++) lamps(k, lamp_bits[k]); }
    void light_level(size_t row, uint8_t v) { light_dim.level[row] = v; for (size_t k = row * 2; k < row * 2 + 2; k++) lights(k); }
    // Which ones are dim: registers 0 to 3. Their row is the one that is lit now, or the next one.
    void lamp_which(size_t n, size_t row, uint8_t v) { if (int k = place(n, row); k >= 0) lamp_dim.which[(size_t)k] = v; }
    void light_which(size_t n, size_t row, uint8_t v) { if (int k = place(n, row); k >= 0) { light_dim.which[(size_t)k] = v; lights((size_t)k); } }
    void digit(size_t k, uint8_t v, bool plain, bool also = false) {
        const uint8_t turned = (uint8_t)(v >> 1 | v << 7);
        if (order == 1) {                                                               // two bytes for three digits, as numbers
            if (also) { out.digit[0x28 + (k & 15)] = turned; out.digit_light[0x28 + (k & 15)] = 255; }
            if (!(k & 1)) digit_low[k >> 1] = v;
            else { static constexpr uint8_t numbers[10] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F }; const unsigned w = (unsigned)(v << 8 | digit_low[k >> 1]); for (unsigned i = 0; i < 3; i++) { const unsigned c = w >> (10 - 5 * i) & 31; const size_t to = (k >> 1) * 3 + i; out.digit[to] = !(v & 0x80) ? 0u : (c >> 1 > 9 ? 0u : numbers[c >> 1]) | (c & 1) << 7; out.digit_light[to] = 255; } }
        } else if (plain) { const unsigned u = v >> 1; out.digit[k] = order == 2 ? v : order == 3 ? (uint8_t)((u & 7) << 3 | (u & 8) >> 3 | (u & 0x10) >> 3 | (u & 0x20) >> 3 | (u & 0xC0) | (unsigned)v << 7) : turned; }
        light_bits[k] = v; lights(k);
    }
    void upper_digit(size_t n, uint8_t v) { digit(16 + n, v, n < 8 || order != 1, n >= 8); }
private:
    struct Dim { std::array<uint8_t, 32> which{}; std::array<uint8_t, 16> level{}; uint8_t of(size_t k, uint8_t bit) const { return which[k] & bit ? level[k >> 1] : 255; } } lamp_dim, light_dim;
    static int place(size_t n, size_t row) { const size_t r = row * 2; if (n < 2) return row & 1 ? -1 : (int)(r + n); return (int)((row & 1 ? r + n - 2 : r + n) & 31); }
    void lights(size_t k) {
        const uint8_t v = light_bits[k]; for (size_t i = 0; i < 8; i++) { const uint8_t bit = (uint8_t)(1 << i); out.lamp[LIGHTS + k * 8 + i] = v & bit ? light_dim.of(k, bit) : 0; }
        out.digit_light[k] = light_dim.which[k] ? light_dim.level[k >> 1] : 255;
    }
    Outputs &out; int order; std::array<uint8_t, 32> lamp_bits{}, light_bits{}; std::array<uint8_t, 16> digit_low{};
};
