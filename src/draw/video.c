#include "video.h"
static unsigned word(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
static void set_word(uint8_t *p, unsigned v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

/* A line is made of bytes with two pixels each, the lower four bits first. */
enum { LINE = 0x200 };
static void put_two(uint8_t *line, int at, unsigned two, unsigned low, unsigned high, int cut) {        /* low, high: whether this pixel is there, for strips with holes */
    if (at < 0 || at >= LINE) return;
    unsigned keep = cut ? (low ? 0 : 0x0F) | (high ? 0 : 0xF0) : 0; line[at] = (uint8_t)((line[at] & keep) | (two & ~keep));
}
static void strip(uint8_t *line, uint8_t *s, const uint8_t *memory, int end) {
    unsigned flags = word(s), place = word(s + 2), depth = flags >> 9 & 3; int x = (int)(place & 0x3FF), width = (int)(place >> 10) * 8, at, cut = flags >> 2 & 1; if (x & 0x200) x -= 0x400;
    const uint8_t *from = memory + ((flags & 0xC0) << 10 | word(s + 6)) * 2; set_word(s + 6, word(s + 6) + (unsigned)width / 2); if (x + width < end) end = x + width;
    if (depth == 3) for (at = x; x < end; x++, at++, from++) put_two(line, at, *from, *from & 0x0F, *from & 0xF0, cut);
    else if (depth == 2) {                                                   /* two bits per pixel, the others are the same for the whole strip. The place still counts bytes of the picture, which are four pixels here */
        unsigned more = (flags & 3) * 0x44;
        for (at = x; x < end; x++, from++) if (x >= 0) {
            unsigned b = *from; put_two(line, at++, (b & 3) | (b & 0x0C) << 2 | more, b & 3, b & 0x0C, cut); b >>= 4; put_two(line, at++, (b & 3) | (b & 0x0C) << 2 | more, b & 3, b & 0x0C, cut);
        }
    }
}
void maygay_video_draw(Bitmap *to, const uint8_t *registers, uint8_t *memory, uint32_t *colours, int blink, int upright) {
    enum { SCREEN_ON = 8, STRIP_BYTES = 8, OFF = 0x810, BLINKS = 0x20 };
    if (!(registers[0] & SCREEN_ON)) { bitmap_fill(to, bitmap_all(to), 0xFF000000); return; }
    uint8_t *strips = memory + (word(registers + 0xE) & 0xFFC0) * 2, line[LINE]; const uint8_t *colour = memory + word(registers + 0x12) * 2, *change = memory + word(registers + 0x10) * 2; int end = (int)((word(registers + 6) & 0x3F8) | 7); unsigned off = 0xFFFF;
    for (int i = 0; i < 16; i++) {
        unsigned c = word(colour + 2 * i); colours[c & 15] = 0xFF000000 | (c & 0xF0) | (c & 0xF00) << 4 | (c & 0xF000) << 8;
        uint8_t *s = strips + STRIP_BYTES * i; set_word(s + 6, word(s + 4));                       /* every strip starts at its first line */
    }
    if (to->width < (upright ? MAYGAY_DOWN : MAYGAY_ACROSS) || to->height < (upright ? MAYGAY_ACROSS : MAYGAY_DOWN)) return;
    for (int y = 0; y < MAYGAY_DOWN; y++) {
        off ^= word(change + 2 * y) ^ 0xFFFF; for (int i = 0; i < LINE; i++) line[i] = 0x22;
        for (int i = 0; i < MAYGAY_STRIPS; i++) { uint8_t *s = strips + STRIP_BYTES * i; unsigned flags = word(s); if (!(off >> i & 1) && !(flags & OFF) && (blink || !(flags & BLINKS))) strip(line, s, memory, end); }
        uint32_t *p = upright ? to->pixels + MAYGAY_DOWN - 1 - y : to->pixels + y * to->width; int step = upright ? to->width : 1;
        for (int x = 0; x < MAYGAY_ACROSS; x++, p += step) *p = colours[line[x / 2] >> (x & 1) * 4 & 15];
    }
}

static uint32_t eight(unsigned c) { return 0xFF000000 | (c & 1 ? 0xFF : 0) | (c & 2 ? 0xFF00 : 0) | (c & 4 ? 0xFF0000 : 0); }
void coinmaster_video_draw(Bitmap *to, const uint8_t *screen, const uint8_t *characters) {
    if (to->width < COINMASTER_ACROSS * 8 || to->height < COINMASTER_DOWN * 8) return;
    for (int i = 0; i < COINMASTER_ACROSS * COINMASTER_DOWN; i++) {
        unsigned a = screen[i + 0x800], b = screen[i + 0x1000]; const uint8_t *c = characters + (screen[i] | (a & 0x80) << 1 | (b & 0x80) << 2) * 8; const uint32_t colour[4] = { eight(b >> 3), eight(b), eight(a >> 3), eight(a) };
        uint32_t *p = to->pixels + i / COINMASTER_ACROSS * 8 * to->width + i % COINMASTER_ACROSS * 8;
        for (int y = 0; y < 8; y++, p += to->width) for (int x = 0; x < 8; x++) p[x] = colour[(c[y] >> (7 - x) & 1) | (c[y + 0x2000] >> (7 - x) & 1) << 1];
    }
}
