#include "adder5.h"
#include <algorithm>
namespace {
constexpr uint16_t swapped(uint32_t v) { return (uint16_t)((v & 0xFF) << 8 | (v >> 8 & 0xFF)); }
constexpr uint16_t SEE_THROUGH = 0x1EF8;                                                // in the upper picture
constexpr int FRAME = 50000, FRAME_BUSY = 1000000, BUSY = 2500;
uint32_t colour(uint32_t v) { return 0xFF000000 | (v & 0xF8) << 16 | (v & 7) << 13 | (v & 0xC000) >> 3 | (v & 0x1F00) >> 5; }
}
void VideoUnit::write(uint32_t a, int size, uint32_t v) {
    need();
    if (a < 0x100 && size > 1) {
        uint32_t *to = (a & ~2u) == 0x30 ? &page : (a & ~2u) == 0x10 ? &over : nullptr; if (!to) return;
        const uint32_t was = *to; if (size == 4) { *to = v & 0x7FFFFFFF; redraw = 0; if (*to != was) dirty = true; } else *to = a & 2 ? (was & 0xFFFF0000) | v : (was & 0xFFFF) | (v & 0x7FFF) << 16;
        return;
    }
    for (int i = 0; i < size; i++) memory[(a + (uint32_t)i) & END] = (uint8_t)(v >> 8 * (size - 1 - i));
}
void VideoUnit::setup(uint32_t a, uint16_t v) {
    switch (a) {
    case 0x68: r.from_y = (int16_t)v; return; case 0x6A: r.from_x = (int16_t)v; return; case 0x6C: r.y = (int16_t)v; return; case 0x6E: r.x = (int16_t)v; return;
    case 0x70: r.height = v; return; case 0x72: r.width = v; return; case 0x82: r.clear = swapped(v); return; case 0x84: r.ink = swapped(v); return; case 0x86: r.paper = swapped(v); return; case 0x8A: r.mode = swapped(v); return;
    }
}
void VideoUnit::command(uint32_t a, uint8_t v) {
    if (a == 0x2B) { enabled = true; return; }
    if (a != 0x8F) return;
    need(); frame_left = FRAME_BUSY;
    switch (v) {
    case 0: fill(); break; case 3: copy(); break;
    case 4: r.at = r.to + (uint32_t)(r.x + r.y * (int)LINE); r.words = 0; return;       // the dots follow
    default: return;
    }
    busy = 1; busy_left = BUSY; drawn();
}
void VideoUnit::order(uint32_t a, uint32_t v) {
    switch (a) {
    case 0x58: if (v & 2) frame = false; return;
    case 0x60: r.from = v & 0x7FFFFFFF; return; case 0x64: r.to = v & 0x7FFFFFFF; return;
    case 0xAC: if (r.words >= r.height * 2u) return;
        need(); if (!(r.words & 1)) { letter(v); r.at += LINE; } if (++r.words == r.height * 2u) drawn(); return;
    }
}
void VideoUnit::fill() { const uint32_t at = r.to + (uint32_t)(r.x + r.y * (int)LINE); for (uint32_t y = 0; y < r.height; y++) for (uint32_t x = 0; x < (r.width >> 2) * 2u; x++) dot(at + y * LINE + x * 2, r.ink); }
void VideoUnit::copy() {
    const uint32_t from = r.from + (uint32_t)(r.from_x + r.from_y * (int)LINE), to = r.to + (uint32_t)(r.x + r.y * (int)LINE);
    const int top = std::max(0, -r.y), bottom = std::min<int>(r.height, 600 - r.y), left = std::max(0, -r.x) >> 1, right = r.x + r.width > (int)LINE ? ((int)LINE - r.x) >> 1 : r.width >> 1;
    for (int y = top; y < bottom; y++) for (int x = left; x < right; x++) { const uint32_t o = (uint32_t)(y * (int)LINE + x * 2); if (uint16_t d = dot(from + o); d != r.clear) dot(to + o, d); }
}
void VideoUnit::letter(uint32_t bits) {
    const uint32_t n = r.width >> 1 & 0xFF; if (r.mode == 4) { for (uint32_t i = 0; i < n; i++) dot(r.at + i * 2, i < 32 && bits >> (31 - i) & 1 ? r.ink : r.paper); return; }
    for (uint32_t i = 0; i < 32; i++) if (bits >> (31 - i) & 1) dot(r.at + i * 2, r.ink);
}
void VideoUnit::drawn() { if (r.to >= page && r.to < page + 0x12C000) redraw = 2000000; else if (r.to >= over && r.to < over + 0x12C000) redraw = 400000; }      // programs draw many things after another. The picture waits until they have finished
void VideoUnit::run(int cycles) {
    if (busy && (busy_left -= cycles) <= 0) busy = 0;
    if (redraw > 0 && (redraw -= cycles) <= 0) { redraw = 0; dirty = true; }
    if (enabled && (frame_left -= cycles) <= 0) { frame = true; frame_left += FRAME; }
}
bool VideoUnit::draw(Video &to) {
    if (!dirty || memory.empty()) return false;
    dirty = false; if (!page) page = 0x10000;
    to.width = width; to.height = height; to.pixels.resize((size_t)width * (size_t)height); uint32_t *p = to.pixels.data(); const bool upright = width < height; to.turn++;
    for (int y = 0; y < height; y++) for (int x = 0; x < width; x++) { const uint32_t o = upright ? (uint32_t)(x * (int)LINE + (height - y) * 2) : (uint32_t)(y * (int)LINE + x * 2); uint16_t d = dot(over + o); if (d == SEE_THROUGH) d = dot(page + o); *p++ = colour(d); }
    return true;
}
