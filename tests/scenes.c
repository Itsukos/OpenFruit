/* Draws random reels and prints a checksum of each. Built as a 32-bit and as a 64-bit program by test_reels.py, which compares the two. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/draw/reels.h"
#include "../src/draw/drum.h"
#include "../src/draw/buttons.h"
#include "../src/draw/lamp_shapes.h"
#include "../src/draw/segments.h"
#include "../src/draw/letters.h"
#include "../src/draw/lamps.h"
#include "../src/draw/shapes.h"
#include "../src/draw/video.h"
void *draw_memory(uint32_t bytes) { return malloc(bytes); }
void draw_free(void *memory) { free(memory); }
static uint32_t seed;
static int below(int n) { seed = seed * 1664525 + 1013904223; return (int)((uint64_t)(seed >> 4) * (uint64_t)n >> 28); }
static uint32_t colour(void) { uint32_t a = (uint32_t)below(3); return (a == 0 ? 0u : a == 1 ? 255u : (uint32_t)below(256)) << 24 | (uint32_t)below(1 << 24); }
static Bitmap paper(int w, int h) { Bitmap b = { malloc((size_t)(w * h) * 4), w, h, { 0, 0, w, h } }; for (int i = 0; i < w * h; i++) b.pixels[i] = colour(); return b; }
static Picture art(int w, int h, int how) { return (Picture){ paper(w, h), { how, 0, 255, below(7), 0, 0 } }; }
static uint32_t sum(uint32_t s, const Bitmap *b) { for (int i = 0; i < b->width * b->height; i++) s = (s ^ b->pixels[i]) * 16777619u; return s; }
static uint32_t digits(uint32_t s) {
    int w = 8 + below(40), h = 8 + below(50); uint8_t light[SEGMENT_PICTURES], shown[48]; for (int i = 0; i < SEGMENT_PICTURES; i++) light[i] = (uint8_t)below(256);
    for (int i = 0; i < 48; i++) shown[i] = below(8) > 0;
    Segments d = { .width = w, .height = h, .thickness = 1 + below(8), .space = below(4), .border_x = below(9), .border_y = below(9), .move = below(5) - 2, .slope = below(30) - 15, .angle = (float)(below(3) ? 0 : below(181) - 90), .shift = 0, .dot_apart = below(2), .corner = below(101), .middle = 30 + below(41),
        .style = below(3), .sixteen = below(2), .dot_left = below(2), .background = colour(), .on = colour(), .off = colour() };
    segments_measure(&d); Bitmap off = paper(w, h), strip = paper(w * SEGMENT_PICTURES, h); segments_pictures(&d, &off, &strip); s = sum(sum(s, &off), &strip);
    Picture p = { strip, { DRAW_MIX, 0, 255, 0, 0, 0 } }; for (int i = 0; i < 4; i++) { segments_draw(&off, &p, d.sixteen ? segments_letter(below(128)) : (uint32_t)below(256), light, below(2)); s = sum(s, &off); }
    SegmentBlock b = { .look = d, .across = 1 + below(5), .down = 1 + below(4), .gap_x = below(2) * below(6), .gap_y = below(4), .narrow = 40 + below(61), .low = 40 + below(61), .digit_width = 5 + below(20), .digit_height = 5 + below(25) }; int size;
    b.look.shift = (float)((below(41) - 20) / 10.); b.look.width = (int)(b.across * b.digit_width) + (b.across - 1) * b.gap_x; b.look.height = (int)(b.down * b.digit_height) + (b.down - 1) * b.gap_y; b.inside = block_middle(&b, &size); b.look.width = b.look.height = size;
    Bitmap all = paper(size, size); block_background(&all, &b, shown); for (int i = 0; i < b.across * b.down; i++) { block_digit(&all, &b, i, (uint32_t)below(1 << 17), (uint32_t)below(1 << 17), below(2)); Rect r = block_place(&b, i, all.clip); s = (s ^ (uint32_t)(r.left * 1000 + r.bottom)) * 16777619u; }
    return sum(s, &all);
}
static uint32_t writing(uint32_t s) {
    int w = 1 + below(9), h = 1 + below(12); LetterLine l = { w, 1 + below(16), below(2) }; uint32_t text[16], shown[16]; uint8_t font[6], now[IGT_BYTES], old[IGT_BYTES]; for (int i = 0; i < 16; i++) text[i] = shown[i] = (uint32_t)below(1 << 19); for (int i = 0; i < 6; i++) font[i] = (uint8_t)below(256); for (int i = 0; i < IGT_BYTES; i++) now[i] = old[i] = (uint8_t)below(256);
    Bitmap line = paper(w * l.columns, h), dark = paper(w * l.columns, h); Picture strip = { paper(w * STRIP_LETTERS, h), { DRAW_MIX, 0, 255, 0, 0, 0 } }, parts = { paper(w * LETTER_PARTS, h), { DRAW_MIX, 0, 255, 0, 0, 0 } };
    alpha_prepare(&strip.bitmap, &strip, &dark, &l, colour()); alpha_draw(&line, &strip, &l, text, shown); s = sum(sum(s, &line), &dark); bfm_prepare(&strip.bitmap, &parts, &dark, &l, colour(), (uint32_t)below(256)); bfm_draw(&line, &strip, &parts, &l, text); s = sum(sum(s, &line), &dark);
    DotLetters d = { 1 + below(3), 1 + below(3), below(3), below(3), colour(), colour() }; Bitmap big = paper(400, 60); Picture dots = { paper((d.width + d.space) * 6 * DOT_LETTERS, (d.height + d.space) * 8 + 2), { DRAW_COPY, 0, 255, 0, 0, 0 } }; for (int i = 0; i < 9; i++) dot_letter(&dots.bitmap, &d, below(DOT_LETTERS), font); dot_letters_draw(&big, &dots, &d, shown, 0); s = sum(s, &big);
    DotColumns c = { 1 + below(3), 1 + below(3), below(3), colour(), colour() }; Picture all = { paper(c.width * 256, (c.height + c.space) * 8), { DRAW_COPY, 0, 255, 0, 0, 0 } }; columns_strip(&all.bitmap, &c); columns_draw(&big, &all, &c, old, 0, MATRIX_COLUMNS - 1, 0); s = sum(s, &big);
    IgtDots g = { 1, 1 + below(2), colour(), colour() }; Picture igt = { paper(g.pitch * 255 + 1, g.pitch * 7 + 1), { DRAW_COPY, 0, 255, 0, 0, 0 } }; Rect r = { 400, 60, 0, 0 }; now[below(IGT_BYTES)] ^= 5; igt_strip(&igt.bitmap, &g); igt_draw(&big, &igt, &g, old, now, &r); return sum(s, &big) ^ (uint32_t)(r.left + r.bottom * 999);
}
static uint32_t drawn_writing(uint32_t s) {
    int w = 3 + below(12), h = 4 + below(30); SegmentLetters l = { w, h, below(2), below(3), (float)below(3), (float)below(6), (float)below(6), (float)(1 + below(3)), (float)below(101), (float)(40 + below(20)), (float)(below(20) - 10), colour(), colour(), colour() };
    Bitmap dark = paper(w, h), strip = paper(w * STRIP_LETTERS, h), parts = paper(w * LETTER_PARTS, h), line = paper(w * 8, h); uint32_t text[8]; for (int i = 0; i < 8; i++) text[i] = (uint32_t)below(1 << 19);
    segment_letters(&l, &dark, &strip, &parts); SegmentLine at = { w, 8, below(2), 0 }; segment_letters_draw(&line, &strip, &parts, &at, text, 0); return sum(sum(sum(sum(s, &dark), &strip), &parts), &line);
}
static uint8_t noise[0x120000];
static uint32_t dots(uint32_t s) {
    uint8_t now[ACE_BYTES * 2], old[ACE_BYTES * 2], light[ACE_ROWS]; uint32_t bright[BFM_LED_GROUPS], again[BFM_LED_GROUPS]; for (int i = 0; i < ACE_BYTES * 2; i++) { now[i] = (uint8_t)below(256); old[i] = (uint8_t)below(256); }
    for (int i = 0; i < ACE_ROWS; i++) light[i] = (uint8_t)below(256);
    for (int i = 0; i < BFM_LED_GROUPS; i++) { bright[i] = (uint32_t)below(256); again[i] = (uint32_t)below(2); }
    int pitch = 1 + below(4), gap = dots_gap(pitch); Bitmap b = paper(260, 260); Picture lights[4] = { art(pitch, pitch, 1), art(pitch, pitch, 1), art(pitch, pitch, 1), art(pitch, pitch, 1) }; Dots d = { pitch, gap, colour(), colour() };
    bfm_leds_draw(&b, lights, pitch, colour(), old, now, bright, again); led_column_draw(&b, &lights[0], &lights[1], below(99), below(99), 7 + below(2), old, now[0]); s = sum(s, &b);
    Picture strip = { paper(pitch * 8, pitch * 256), { DRAW_MIX, 0, 255, 0, 0, 0 } }; astra_strip(&strip.bitmap, &d); astra_draw(&b, &strip, pitch, old, now); s = sum(s, &b);
    AceMatrix m = { d, below(2), below(2), colour() }; Picture ace = { m.upright ? paper(pitch - gap, pitch * 8 * 256) : paper(pitch * 8 * 256, pitch - gap), { DRAW_MIX, 0, 255, 0, 0, 0 } }; ace_strip(&ace.bitmap, &m); s ^= ace_draw(&b, &ace, &m, old, light, 0); return sum(sum(s, &b), &ace.bitmap);
}
static uint32_t layout(uint32_t s, int n) {
    int w = 14 + below(80), h = 9 + below(80); Bitmap b = paper(w, h), other = paper(w, h); LightLook look = { below(3), below(2), below(2) }; light_draw(&b, &look, 1 + below(3), colour(), colour()); frame_draw(&other, below(6), colour(), colour(), colour()); s = sum(sum(s, &b), &other);
    Prism p = { w, h, below(2), below(2), below(2), below(5), below(4), below(100) }; Picture off = art(9, 8, 0), a = art(12, 11, below(2)), c = art(w, h, 1), strip = { paper(w, 3 * h), { DRAW_COPY, 0, 255, 0, 0, 0 } }; a.style.scale = c.style.scale = SCALE_LANCZOS;
    const Picture *both[2] = { &a, &c }; const uint32_t outside[2] = { colour(), colour() }; Rect parts[PRISM_PARTS]; uint8_t bright[2] = { (uint8_t)below(256), (uint8_t)below(256) }, shown[2]; prism_pictures(&strip.bitmap, &p, &off, both, outside, parts); prism_draw(&b, &p, &strip, &c, 0, parts, below(4), bright, shown); s = sum(sum(s, &b), &strip.bitmap);
    if (n % 20) return s;
    for (int i = 0; i < (int)sizeof noise; i++) noise[i] = (uint8_t)below(256);
    int upright = below(2); uint8_t registers[0x14]; for (int i = 0; i < 0x14; i++) registers[i] = (uint8_t)below(256);
    registers[0] |= 8; uint32_t colours[16] = { 0 }; Bitmap screen = upright ? paper(MAYGAY_DOWN, MAYGAY_ACROSS) : paper(MAYGAY_ACROSS, MAYGAY_DOWN); maygay_video_draw(&screen, registers, noise, colours, below(2), upright); s = sum(s, &screen);
    Bitmap small = paper(COINMASTER_ACROSS * 8, COINMASTER_DOWN * 8); coinmaster_video_draw(&small, noise, noise + 0x4000); s = sum(s, &small); free(screen.pixels); free(small.pixels); return s;
}
static uint32_t buttons(uint32_t s) {
    int w = 7 + below(80), h = 12 + below(60); Bitmap strip = paper(w, h * BUTTON_FRAMES), box = paper(w, h); Picture p[3] = { art(9, 8, below(2)), art(12, 11, 1), art(5, 7, 0) }; int kind = below(3);
    ButtonLook b = { below(6), below(2), colour(), colour(), colour(), 0xFFA0A0A0, { kind == 1 ? &p[0] : 0, kind == 1 ? &p[1] : 0 }, kind == 2 ? &p[0] : 0, kind == 2 ? &p[1] : 0, kind == 2 ? &p[2] : 0, { 0, 0, w, h } };
    button_frames(&strip, &b, w, h); button_finish(&strip, b.split, w, h); BoxColours c = { colour(), colour(), colour(), colour(), colour(), colour() }; check_box_draw(&box, &c, below(2), below(2)); s = sum(sum(s, &strip), &box);
    Bitmap look = paper(w, h), shape = paper(w, h); LampShape l = { below(18), below(30), 3 + below(20), below(360), below(100), 1 + below(359), below(360), colour(), colour() }; int x, y; Picture wide = art(2 * w, h, 0); DrawStyle bright = { DRAW_CUSTOM, 0, 255, 0, lamp_brightness, 0 };
    lamp_shape(&shape, &l, &x, &y); lamp_picture(&look, &p[below(3)], lamp_fit((Rect){ 0, 0, w, h }, 9, 8), 0, 1); bitmap_put(&look, 0, 0, look.clip, &shape, shape.clip, &bright); lamp_finish(&shape); s = sum(sum(s, &look), &shape) + (uint32_t)(x * 1000 + y);
    lamp_picture(&look, &wide, look.clip, below(2), 0); return sum(s, &look);
}
typedef struct { uint32_t s; const Bitmap *paper; } Seen;
static void frame_seen(void *context, int i) { Seen *f = context; if (i % 7 == 0) f->s = sum(f->s, f->paper); }
static uint32_t drum(uint32_t s) {
    Drum r = { .sideways = below(2), .width = 8 + below(40), .height = 8 + below(40), .edge = below(5) - 2, .stops = 6 + below(15), .lamps_moved = below(9) - 4 }; r.steps = r.stops * (2 + below(5)); r.view = r.stops * 50;
    Picture given = art(1 + below(9), r.stops * (1 + below(5)), 0); int w, h; if (below(3) == 0) { Bitmap *b = &given.bitmap; int t = b->width; b->width = b->height; b->height = t; b->clip = (Rect){ 0, 0, b->width, b->height }; }
    drum_strip_size(&given.bitmap, r.sideways, r.stops, &w, &h); Picture strip = { paper(w, h), { 0, 0, 255, below(7), 0, 0 } }; drum_strip(&strip.bitmap, &given.bitmap, r.sideways, r.stops); s = sum(s, &strip.bitmap);
    int length = r.sideways ? w : h; drum_measure(&r, length, length + below(length)); Bitmap band = r.sideways ? paper(r.band, r.height) : paper(r.width, r.band), out = paper(r.width, r.height); s += drum_band(&r, &band, &strip, below(2), colour(), colour());
    s = sum(s, &band); drum_rows(&r); for (int i = 0; i <= DRUM_PLACES; i++) s = (s ^ (uint32_t)(r.row[i] + r.inside * 1000)) * 16777619u;
    Seen f = { s, &out }; drum_show_all(&r, &band, r.steps, &out, frame_seen, &f); drum_show(&r, &out, &band, (float)below(1000) * (float)r.steps / 1000); s = sum(f.s, &out);
    Rect place = drum_lamps_part(&r); int e = r.edge > 0 ? 2 * r.edge : 0; Bitmap inside = r.sideways ? paper(r.inside, r.height - e) : paper(r.width - e, r.inside); Picture light[3] = { art(5, 6, 1), art(3, 3, 1), art(7, 2, 1) }; const Picture *lamp[DRUM_LAMPS];
    for (int i = 0; i < DRUM_LAMPS; i++) lamp[i] = &light[i % 3];
    drum_lights(&r, &inside, lamp, (uint32_t)below(1 << 15), colour()); Picture lit = { inside, { DRAW_CUSTOM, 0, 255, 0, drum_glow, 0 } }; picture_stretch(&out, drum_lamps_window(&r), &lit, place); s = sum(sum(s, &inside), &out);
    DrumLines l = { below(6), below(4), below(6), below(3), colour(), colour() }; if (drum_lines(&r, &out, &l)) s = sum(s, &out);
    free(given.bitmap.pixels); free(strip.bitmap.pixels); free(band.pixels); free(out.pixels); free(inside.pixels); return s;
}
int main(void) {
    for (int n = 0; n < 600; n++) {
        seed = (uint32_t)n * 7919; uint32_t s = 2166136261u; uint8_t light[BAND_LAMPS]; for (int i = 0; i < BAND_LAMPS; i++) light[i] = (uint8_t)below(256);
        Picture lamps[4] = { art(5, 6, 1), art(3, 3, 1), art(7, 2, 1), art(4, 4, 1) }; Bitmap screen = paper(30, 26);
        if (n % 3 == 0) {
            BandReel r = { .horizontal = below(2), .stops = 2 + below(11), .steps = 48 + below(200), .visible = 1 + below(10), .margin = below(3) }; int across = 1 + below(9), along = r.stops * (1 + below(6)), side = below(2);
            Picture band = art(side ? along : across, side ? across : along, 0); band_measure(&r, band.bitmap.width, band.bitmap.height); int length = band_strip_length(&r);
            Picture strip = { r.horizontal ? paper(length, r.across) : paper(r.across, length), { 0, 0, 255, SCALE_LINEAR, 0, 0 } }; band_build(&r, &strip.bitmap, &band, below(2), colour()); s = sum(s, &strip.bitmap);
            for (int i = 0; i < 4; i++) { Rect part = band_part(&r, &strip.bitmap, below(r.steps)); picture_stretch(&screen, screen.clip, &strip, part); s = sum(s, &screen); }
            Bitmap window = r.horizontal ? paper(r.window, r.across) : paper(r.across, r.window); uint64_t lit = (uint64_t)below(1 << 24) | (uint64_t)below(1 << 24) << 24; band_lamps(&r, &window, lamps, lit, light, colour()); s = sum(s, &window);
            for (int i = 0; i < 6; i++) { band_lamps_changed(&r, &window, lamps, below(BAND_LAMPS), lit, light, colour()); s = sum(s, &window); }
        } else if (n % 3 == 1) {
            FlipReel r = { .cards = 2 + below(6), .border = below(3) }; r.steps = r.cards * (3 + below(4)); int drop[FLIP_FRAMES], frame, left, right; s += (uint32_t)flip_frames(&r, drop);
            Picture strip = art((30 - 2 * r.border) * r.cards, 26 - 2 * r.border, 0), band = art(5, r.cards * 7 + below(2), 0); flip_build(&r, &strip.bitmap, &band); s = sum(s, &strip.bitmap);
            flip_lamps(&lamps[3].bitmap, lamps, (uint32_t)below(8), light, colour()); flip_position(&r, strip.bitmap.width, below(r.steps), &frame, &left, &right); Picture border = art(30, 26, 1); bitmap_border(&border.bitmap, below(3), colour());
            flip_draw(&r, &screen, &strip, (Rect){ left, 0, right, strip.bitmap.height }, flip_place(&r, 30, 26, drop[frame]), drop[frame], below(2) ? &lamps[3] : 0, (Rect){ r.border, r.border, 30 - r.border, 26 - r.border }, &border);
        } else {
            Picture back = art(9, 8, 0); int steps = 8 + below(90), radius = below(14); bonus_draw(&screen, &back, lamps, radius, bonus_angle(below(steps), steps));
            for (int i = 0; i < 4; i++) { Rect p = bonus_place(30, 26, radius, 5, 6, i); s = (s ^ (uint32_t)(p.left * 1000 + p.top)) * 16777619u; }
        }
        printf("%d %08X\n", n, drum(buttons(layout(dots(drawn_writing(writing(digits(sum(s, &screen))))), n))));
    }
    return 0;
}
