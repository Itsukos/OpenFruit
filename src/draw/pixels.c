/* Mixing of single pixels and rows of pixels. See pixels.h. Results are the same to the last bit as the MMX code they replace. */
#include "pixels.h"

#define LOW 0x00FF00FFu
#define EACH(expression) uint32_t out = 0; for (int s = 0; s < 32; s += 8) { int x = a >> s & 255, y = b >> s & 255; out |= (uint32_t)(expression) << s; } return out

/* Two colour channels at a time: (front * weight + back * (256 - weight) + 128) / 256. The sum never needs more than 16 bits. */
static inline uint32_t mix(uint32_t front, uint32_t back, uint32_t weight) {
    uint32_t rest = 256 - weight;
    uint32_t low = (((front & LOW) * weight + (back & LOW) * rest + 0x00800080u) >> 8) & LOW;
    uint32_t high = ((front >> 8 & LOW) * weight + (back >> 8 & LOW) * rest + 0x00800080u) & ~LOW;
    return low | high;
}
static inline uint32_t multiply(uint32_t a, uint32_t b) {
    return ((a & 255) * (b & 255) >> 8) | ((a >> 8 & 255) * (b >> 8 & 255) & 0xFF00)
        | (((a >> 16 & 255) * (b >> 16 & 255) & 0xFF00) << 8) | (((a >> 24) * (b >> 24) & 0xFF00) << 16);
}
static inline uint32_t fade_alpha(uint32_t p, uint32_t opacity) { return (p >> 24) * opacity / 255 << 24 | (p & 0xFFFFFF); }

uint32_t pixel_combine(uint32_t front, uint32_t back, uint32_t weight) { return mix(front, back, weight); }
uint32_t pixel_blend(uint32_t front, uint32_t back) { return mix(front, back, front >> 24); }
uint32_t pixel_blend_faded(uint32_t front, uint32_t back, uint32_t opacity) { return mix(front, back, (opacity + 1) * (front >> 24) >> 8); }
uint32_t pixel_multiply(uint32_t a, uint32_t b) { return multiply(a, b); }

uint32_t pixel_merge(uint32_t front, uint32_t back) {
    uint32_t fa = front >> 24, ba = back >> 24;
    if (!fa) return back;
    if (!ba || fa == 255) return front;
    uint32_t alpha = fa + ba - fa * ba / 255, scale = 0xFFFF / alpha, out = alpha << 24;
    for (int s = 0; s < 24; s += 8) {
        uint32_t b = (back >> s & 255) * ba >> 8, f = (front >> s & 255) * fa >> 8, both = fa * b >> 8, sum = f + b;
        out |= ((sum > both ? sum - both : 0) * scale & 0xFFFF) >> 8 << s;
    }
    return out;
}
uint32_t pixel_merge_faded(uint32_t front, uint32_t back, uint32_t opacity) { return pixel_merge(fade_alpha(front, opacity), back); }

uint32_t pixel_add(uint32_t a, uint32_t b) { EACH(x + y > 255 ? 255 : x + y); }
uint32_t pixel_subtract(uint32_t a, uint32_t b) { EACH(x > y ? x - y : 0); }
uint32_t pixel_divide(uint32_t a, uint32_t b) { EACH(!x || (y << 8) / x > 255 ? 255 : (y << 8) / x); }
uint32_t pixel_max(uint32_t a, uint32_t b) { EACH(x > y ? x : y); }
uint32_t pixel_min(uint32_t a, uint32_t b) { EACH(x < y ? x : y); }
uint32_t pixel_difference(uint32_t a, uint32_t b) { EACH(x > y ? x - y : y - x); }
uint32_t pixel_exclusion(uint32_t a, uint32_t b) { EACH(x + y - (x * y >> 7)); }

void row_fill(uint32_t *to, int count, uint32_t colour) { while (count-- > 0) *to++ = colour; }

#define ROW(condition, result) for (int i = 0; i < count; i++) { uint32_t f = from[i], t = to[i]; (void)t; if (condition) to[i] = result; } break
void row_mix(int mode, const uint32_t *from, uint32_t *to, int count) {
    switch (mode) {
    case MIX_BLEND: ROW(f >> 24, f >> 24 == 255 ? f : mix(f, t, f >> 24));
    case MIX_MERGE: ROW(1, pixel_merge(f, t));
    case MIX_MULTIPLY: case MIX_MULTIPLY_EXCEPT: ROW(f >> 24 && t >> 24, multiply(f, t));
    /* MFME multiplied half transparent pixels here with a leftover value (part of an address) instead of the picture. */
    case MIX_MULTIPLY_CUT: ROW(f >> 24, f == CUT_COLOUR ? 0 : f >> 24 == 255 ? f : multiply(f, t));
    case MIX_STAMP: ROW(f >> 24, f);
    }
}
void row_mix_faded(int mode, const uint32_t *from, uint32_t *to, int count, uint32_t opacity) {
    switch (mode) {
    case MIX_MERGE: ROW(1, pixel_merge_faded(f, t, opacity));
    case MIX_MULTIPLY: ROW(f >> 24, multiply(f, t));
    case MIX_MULTIPLY_EXCEPT: ROW(t != opacity, multiply(f, t) | 0xFF000000u);
    default: ROW(f >> 24, mix(f, t, ((f >> 24) + 1) * opacity >> 8));
    }
}
void pixel_mix_faded(int mode, uint32_t from, uint32_t *to, uint32_t opacity) {
    if (mode == MIX_MERGE || mode == MIX_MULTIPLY_EXCEPT) *to = pixel_merge_faded(from, *to, opacity);
    else if (from >> 24) *to = mode == MIX_MULTIPLY ? multiply(from, *to) : pixel_blend_faded(from, *to, opacity);
}
