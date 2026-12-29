// The commands are those that MFME knows. Display memory that a program writes dot by dot (A6, A7, AE) is not here: no game was seen to use it.
#include "bd1.h"
#include "dot_font.h"
namespace {
constexpr uint8_t DOT = 1, COMMA = 2;                                                   // in the sixth column
constexpr uint8_t turned(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) r = (uint8_t)(r << 1 | (v >> i & 1)); return r; }
// The sixteen parts of a letter in dots, for letters that the program sends as parts. Columns, the lowest bit on top.
constexpr uint8_t PARTS[16][5] = { { 0x0F, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0x0F }, { 1, 1, 1, 1, 1 }, { 0, 0, 0x0F, 0, 0 }, { 0x40, 0x20, 0x10, 0, 0 }, { 0, 0, 0, 0, 0x78 }, { 1, 2, 4, 0, 0 }, { 0, 0, 4, 2, 1 },
    {}, { 0x40, 0x40, 0x40, 0x40, 0x40 }, { 0, 0, 0x78, 0, 0 }, { 0, 0, 0x10, 0x20, 0x40 }, {}, { 0x78, 0, 0, 0, 0 }, { 0, 0, 8, 8, 8 }, { 8, 8, 8, 0, 0 } };
}
void Bd1::reset() { line = false; cell.fill({}); own_made.reset(); at = last = from = 0; to = 15; mode = 0; speed = left = wants = own_left = raw_left = 0; off_now = false; shown.brightness = 31; show(); }
Bd1::Cell Bd1::cell_of(uint8_t c) const {
    Cell k; k.text = c; if (c < own.size() && own_made[c]) { k.dots = own[c]; return k; }
    if (c >= 0x20) for (size_t i = 0; i < 5; i++) k.dots[i] = turned(DOT_FONT[c - 0x20][i]); else k.text = c + 0x40u;                   // a display with segments has 64 letters, and ignores the upper bits
    return k;
}
void Bd1::show() {
    for (size_t i = 0; i < 16; i++) { const Cell &c = cell[i]; bool dark = c.blank || (c.blinks && off_now); shown.text[i] = dark ? ' ' : c.text; for (size_t k = 0; k < 6; k++) shown.dots[i * 6 + k] = dark ? 0 : c.dots[k]; }
    shown.has_dots = true; changed = true;
}
void Bd1::run(int cycles) { if (speed && (left -= cycles) <= 0) { left = speed * unit; off_now = !off_now; for (const Cell &c : cell) if (c.blinks) { show(); break; } } }
void Bd1::put(const Cell &c) {
    last = at;
    if (mode < 2) { bool blank = cell[at].blank; cell[at] = c; cell[at].blank = blank; at = (at + (mode ? 15 : 1)) & 15; }
    else {                                                                              // the window moves once the cursor has reached its end
        bool left_way = mode == 2; size_t end = left_way ? to : from;
        if (left_way ? at < to : at > from) { cell[at] = c; at = (at + (left_way ? 1 : 15)) & 15; if (at == end) edge = false; }
        else { if (edge) { if (left_way) for (size_t i = from; i < to; i++) cell[i] = cell[i + 1]; else for (size_t i = to; i > from; i--) cell[i] = cell[i - 1]; } cell[end] = c; last = end; edge = true; }
    }
    show();
}
void Bd1::letter(uint8_t v) {
    if (raw_left) {
        raw |= (uint32_t)v << (raw_left == 2 ? 0 : 8); if (--raw_left) return;
        Cell c; c.text = raw | 0x10000; for (size_t n = 0; n < 16; n++) if (raw >> n & 1) for (size_t k = 0; k < 5; k++) c.dots[k] |= turned(PARTS[n][k]);
        if (raw >> 12 & 1) c.dots[5] |= DOT; put(c); return;
    }
    switch (v) {
    case ':': raw_left = 2; raw = 0; return;
    case '%': cell[at].blinks = true; show(); return;
    case '.': case ',': { Cell &c = cell[last]; c.text = c.text & 0x10000 ? c.text | 0x1000 : (c.text & 0xFF) | (uint32_t)v << 8; c.dots[5] = v == '.' ? DOT : COMMA; show(); return; }
    }
    put(cell_of(v));
}
void Bd1::command(uint8_t v) {
    enum { NOTHING, BRIGHTNESS, OUTSIDE }; auto each = [&](auto &&f) { for (size_t i = 0; i < 16; i++) f(cell[i], inside(i)); show(); };
    switch (v & 0xF0) {
    case 0x80: switch (v) { case 0x80: each([](Cell &c, bool) { c.blank = true; }); break; case 0x81: each([](Cell &c, bool in) { if (!in) c.blank = true; }); break; case 0x82: each([](Cell &c, bool in) { if (in) c.blank = true; }); break;
        case 0x83: each([](Cell &c, bool) { c.blank = false; }); break; case 0x84: wants = BRIGHTNESS; break; } break;
    case 0x90: at = last = v & 15; edge = (mode == 2 && at >= to) || (mode == 3 && at <= from); break;
    case 0xA0: if (v < 0xA4) { mode = v & 3; edge = false; } else if (v == 0xA8) { own_left = 7; own_bits = 0; } break;
    case 0xB0: switch (v) { case 0xB0: case 0xB3: each([](Cell &c, bool) { c = {}; }); break; case 0xB1: each([](Cell &c, bool in) { if (in) c = {}; }); break; case 0xB2: each([](Cell &c, bool in) { if (!in) c = {}; }); break; case 0xB8: wants = OUTSIDE; break; } break;
    case 0xC0: speed = v & 15; left = speed * unit; if (!speed && off_now) { off_now = false; show(); } break;
    case 0xD0: switch (v & 15) { case 0: each([](Cell &c, bool) { c.blinks = false; }); break; case 1: each([](Cell &c, bool in) { c.blinks = in; }); break; case 2: each([](Cell &c, bool in) { c.blinks = !in; }); break; case 3: each([](Cell &c, bool) { c.blinks = true; }); break;
        case 8: cell[at].blinks = true; show(); break; case 9: for (size_t i = 0; i < 16; i++) if (i != at) cell[i].blinks = true; show(); break; } break;
    case 0xE0: from = v & 15; break;
    case 0xF0: to = v & 15; break;
    }
}
void Bd1::byte(uint8_t v) {
    if (wants) {
        if (wants == 1) { shown.brightness = ((8 - (v & 7)) * 4 - 1) & 31; changed = true; } else { Cell c = v < 0x80 ? cell_of(v) : Cell{}; for (size_t i = 0; i < 16; i++) if (!inside(i)) cell[i] = c; show(); }
        wants = 0; return;
    }
    if (own_left) {                                                                     // a letter of the program's own: which, and 35 dots in rows. (The first byte is a number for a set of letters)
        own_left--; if (own_left == 6) return; if (own_left == 5) { own_letter = v & 0x7F; return; }
        own_bits |= (uint64_t)v << 8 * (4 - own_left); if (own_left) return;
        auto &c = own[own_letter]; c = {}; for (int r = 0; r < 7; r++) for (size_t k = 0; k < 5; k++) if (own_bits >> (3 + r * 5 + (int)k) & 1) c[k] |= (uint8_t)(0x80 >> r);
        own_made.set(own_letter); return;
    }
    if (v & 0x80 && !raw_left) command(v); else letter(v);
}
void show_as_digits(const Letters &letters, Outputs &out) {
    static constexpr uint8_t shapes[10] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F }, parts[16] = { 0x20, 2, 1, 0, 0, 4, 0, 0, 0, 8, 0, 0, 0x80, 0x10, 0, 0x40 };
    for (size_t i = 0; i < 16; i++) {
        const uint32_t c = letters.text[i]; uint8_t v = 0; if (c & 0x10000) { for (size_t k = 0; k < 16; k++) if (c >> k & 1) v |= parts[k]; } else { const uint8_t n = (uint8_t)((uint8_t)c - '0'); v = (uint8_t)((n < 10 ? shapes[n] : 0) | (c >> 8 & 0xFF ? 0x80 : 0)); }
        out.digit[i] = v; out.digit_light[i] = 255;
    }
}
