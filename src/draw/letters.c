#include "letters.h"
#include "displays.h"
#include "polygon.h"
static Rect part(const Bitmap *strip, int width, int n) { return (Rect){ width * n, 0, width * n + width, strip->height }; }
static void put_letter(Bitmap *to, const Picture *strip, int width, int place, int n) { if (width * (n + 1) <= strip->bitmap.width) picture_put_part(to, width * place, 0, strip, part(&strip->bitmap, width, n)); }
static int place_of(const LetterLine *l, int i) { return l->reversed ? l->columns - 1 - i : i; }
static int has_mark(uint32_t c) { return (c & 0xFF00) == LETTER_COMMA || (c & 0xFF00) == LETTER_DOT; }
#define EACH_PIXEL(b) for (uint32_t *p = (b)->pixels, *end = p + (b)->width * (b)->height; p < end; p++)
static void colour_white(Bitmap *b, uint32_t colour) { EACH_PIXEL(b) if ((*p & 0xFFFFFF) == 0xFFFFFF) *p = colour; }
static void only_white(Bitmap *b) { EACH_PIXEL(b) if ((*p & 0xFFFFFF) != 0xFFFFFF) *p &= 0xFFFFFF; }
static int darker(uint32_t p, uint32_t than) { return (p & 0xFF) < than && (p >> 8 & 0xFF) < than && (p >> 16 & 0xFF) < than; }
static Bitmap scratch(int width, int height) { Bitmap b = { draw_memory((uint32_t)(width * height) * 4), width, height, { 0, 0, width, height } }; if (b.pixels) bitmap_fill(&b, b.clip, 0); return b; }

/* The unlit display is made from the space, where the segments are faintly visible. */
void alpha_prepare(Bitmap *strip, const Picture *drawn, Bitmap *dark, const LetterLine *l, uint32_t colour) {
    bitmap_fill(dark, bitmap_all(dark), 0xFF000000); if (l->width <= 0 || strip->height <= 0) return;
    Picture one = { scratch(l->width, strip->height), { DRAW_COPY, 0, 255, 0, 0, 0 } }; if (!one.bitmap.pixels) return;
    picture_put_part(&one.bitmap, 0, 0, drawn, part(strip, l->width, ' ' - 1));
    EACH_PIXEL(&one.bitmap) if (!darker(*p, 0x1A)) *p = 0xFFFFFFFF;
    for (int i = 0; i < l->columns; i++) picture_put(dark, i * l->width, 0, &one);
    draw_free(one.bitmap.pixels); colour_white(dark, colour);
    EACH_PIXEL(strip) if (darker(*p, 100)) *p &= 0xFFFFFF;
    colour_white(strip, colour);
}
void alpha_draw(Bitmap *to, const Picture *strip, const LetterLine *l, const uint32_t *text, uint32_t *shown) {
    bitmap_fill(to, bitmap_all(to), 0);
    for (int i = 0; i < l->columns; i++) {
        uint32_t c = (!text[i] || text[i] & 0x10000 ? ' ' : text[i]) - 1; int place = place_of(l, i);
        put_letter(to, strip, l->width, place, c & 63); if (has_mark(c)) put_letter(to, strip, l->width, place, (int)(c >> 8 & 0xFF) - 1);
        shown[i] = c;
    }
}

/* Which parts of the picture make a letter, as this display does it. Bit 0 is the first part. Part 8 is not used by any letter, and never drawn on the unlit display. */
static const uint16_t bfm_letters[STRIP_LETTERS] = {
    0xA626, 0xE027, 0x462E, 0x2205, 0x062E, 0xA205, 0xA005, 0x6225, 0xE023, 0x060C, 0x2222, 0xA881, 0x2201, 0x20E3, 0x2863, 0x2227,
    0xE007, 0x2A27, 0xE807, 0xC225, 0x040C, 0x2223, 0x2091, 0x2833, 0x08D0, 0x04C0, 0x0294, 0x2205, 0x0840, 0x0226, 0x0810, 0x0200,
    0x0000, 0xC290, 0x0009, 0xC62A, 0xC62D, 0x0000, 0x0000, 0x0080, 0x0880, 0x0050, 0xCCD8, 0xC408, 0x1000, 0xC000, 0x1000, 0x0090,
    0x22B7, 0x0408, 0xE206, 0xC226, 0xC023, 0xC225, 0xE225, 0x0026, 0xE227, 0xC227, 0x0000, 0x0000, 0x0290, 0xC200, 0x0A40, 0x4406 };
enum { UNUSED_PART = 8 };
void bfm_prepare(Bitmap *strip, Picture *parts, Bitmap *dark, const LetterLine *l, uint32_t colour, uint32_t off_brightness) {
    int w = l->width; bitmap_fill(strip, bitmap_all(strip), 0); bitmap_fill(dark, bitmap_all(dark), 0xFF000000); if (w <= 0 || strip->height <= 0) return;
    Picture one = { scratch(w, parts->bitmap.height), { DRAW_MIX, MIX_BLEND, off_brightness, 0, 0, 0 } }; if (!one.bitmap.pixels) return;
    only_white(&parts->bitmap);
    for (int i = 0; i < LETTER_PARTS; i++) if (i != UNUSED_PART) picture_put_part(&one.bitmap, 0, 0, parts, part(&parts->bitmap, w, i));
    EACH_PIXEL(&one.bitmap) if (*p & 0xFFFFFF) *p = colour;
    for (int i = 0; i < l->columns; i++) picture_put(dark, i * w, 0, &one);
    one.style.opacity = 255;
    for (int n = 0; n < STRIP_LETTERS; n++) {
        bitmap_fill(&one.bitmap, one.bitmap.clip, 0);
        for (int i = 0; i < LETTER_PARTS; i++) if (bfm_letters[n] >> i & 1) picture_put_part(&one.bitmap, 0, 0, parts, part(&parts->bitmap, w, i));
        picture_put(strip, n * w, 0, &one);
    }
    draw_free(one.bitmap.pixels); only_white(strip); EACH_PIXEL(strip) if (*p & 0xFFFFFF) *p = colour;
    EACH_PIXEL(&parts->bitmap) *p = (*p & 0xFFFFFF) == 0xFFFFFF ? colour : 0;
}
void bfm_draw(Bitmap *to, const Picture *strip, const Picture *parts, const LetterLine *l, const uint32_t *text) {
    bitmap_fill(to, bitmap_all(to), 0);
    for (int i = 0; i < l->columns; i++) {
        uint32_t c = text[i]; int place = place_of(l, i);
        if (c & 0x10000) {                                                   /* a letter the machine made itself: one bit for every part */
            put_letter(to, strip, l->width, place, ' ');
            for (int n = 0; n < LETTER_PARTS; n++) if (c >> n & 1) picture_put_part(to, place * l->width, 0, parts, part(&parts->bitmap, l->width, n));
            continue;
        }
        if (!c || c & 0x60000) c = ' ';
        put_letter(to, strip, l->width, place, c & 63); if (has_mark(c)) put_letter(to, strip, l->width, place, (int)(c >> 8 & 0xFF));
    }
}

static void box(Bitmap *to, int x, int y, int width, int height, uint32_t colour) { bitmap_fill_clipped(to, (Rect){ x, y, x + width, y + height }, colour); }
static void dots(Bitmap *strip, const DotLetters *d, int n, const uint8_t *font, uint32_t off) {
    int across = d->width + d->space, down = d->height + d->space;
    for (int c = 0; c < 5; c++) for (int r = 0; r < 7; r++) box(strip, (6 * n + c) * across, r * down, d->width, d->height, font[c] >> r & 1 ? d->on : off);
}
void dot_letter_dots(Bitmap *strip, const DotLetters *d, int n, const uint8_t *font) { dots(strip, d, n, font, d->off); }
void dot_letter(Bitmap *strip, const DotLetters *d, int n, const uint8_t *font) {
    int x = (6 * n + 5) * (d->width + d->space), y = 6 * (d->height + d->space) + 1; uint32_t comma = font[5] & 0x80 ? d->on : d->off;
    dots(strip, d, n, font, font[5] ? 0 : d->off); box(strip, x, y, d->width, d->height, font[5] & 0x40 ? d->on : d->off);
    y += d->height; box(strip, x + 1, y, d->width - 1, 1, comma); box(strip, x, y + 1, 1, d->height - 1, comma);                          /* the tail under the dot */
}
static void put_dot_letter(Bitmap *to, const Picture *strip, const DotLetters *d, int place, int n) { int w = (d->width + d->space) * 6; picture_put_part(to, (w + d->between) * place + 3, 3, strip, part(&strip->bitmap, w, n)); }
void dot_letters_draw(Bitmap *to, const Picture *strip, const DotLetters *d, uint32_t *shown, const uint32_t *now) {
    for (int i = 0; i < DOT_COLUMNS; i++) {
        uint32_t c = now ? now[i] : shown[i]; if (now && c == shown[i]) continue;
        if (c & 0x20000) c = ' ';
        put_dot_letter(to, strip, d, i, c & 0xFF); if (has_mark(c)) put_dot_letter(to, strip, d, i, (c & 0xFF00) == LETTER_COMMA ? DOT_LETTER_COMMA : DOT_LETTER_DOT);
        shown[i] = c;
    }
}
void dot_letters_dark(Bitmap *to, const Picture *strip, const DotLetters *d) { for (int i = 0; i < DOT_COLUMNS; i++) put_dot_letter(to, strip, d, i, ' '); }

void columns_strip(Bitmap *strip, const DotColumns *d) {
    bitmap_fill(strip, bitmap_all(strip), 0);
    for (int n = 0; n < 256; n++) for (int r = 0; r < 8; r++) box(strip, n * d->width, r * (d->height + d->space), d->width, d->height, n & 0x80 >> r ? d->on : d->off);
}
void columns_draw(Bitmap *to, const Picture *strip, const DotColumns *d, uint8_t *shown, int first, int last, const uint8_t *now) {
    for (int i = first; i <= last; i++) {
        if (now) { if (now[i] == shown[i]) continue; shown[i] = now[i]; }
        picture_put_part(to, 3 + i * (d->width + d->space), 3, strip, part(&strip->bitmap, d->width, shown[i]));
    }
}

void igt_strip(Bitmap *strip, const IgtDots *d) { for (int n = 0; n < 256; n++) for (int r = 0; r < 8; r++) box(strip, n * d->pitch, r * d->pitch, d->size, d->size, n >> r & 1 ? d->on : d->off); }
void igt_draw(Bitmap *to, const Picture *strip, const IgtDots *d, uint8_t *shown, const uint8_t *now, Rect *changed) {
    int height = 7 * d->pitch + d->size;
    for (int i = 0; i < IGT_BYTES; i++) {
        int n = (i + IGT_BYTES - 2) % IGT_BYTES; uint8_t bits = now ? now[n] : shown[n]; if (now && bits == shown[n]) continue;             /* the last column is sent first */
        int x = d->pitch * (1 + i / 2), y = d->pitch * (i & 1 ? 1 : 9); shown[n] = bits;
        picture_put_part(to, x, y, strip, (Rect){ bits * d->pitch, 0, bits * d->pitch + d->size, height });
        if (x < changed->left) changed->left = x; if (y < changed->top) changed->top = y; if (x + d->size > changed->right) changed->right = x + d->size; if (y + height > changed->bottom) changed->bottom = y + height;
    }
}

/* The shapes, in the order of the bits: the top, then clockwise to the upper left, the two in the middle, six inside clockwise from the upper left, a dot, four halves of the top and bottom for sixteen segments, and the tail of a comma. */
enum { SHAPE_TOP, SHAPE_BOTTOM = 3, SHAPE_DOT = 14, SHAPE_HALVES, SHAPE_TAIL = 19, SHAPES, HALVES = 0x78000 };
static const uint32_t segment_sets[STRIP_LETTERS] = {
    0x105F, 0xF7, 0x128F, 0x39, 0x120F, 0x79, 0x71, 0xBD, 0xF6, 0x1209, 0x1E, 0xC70, 0x38, 0x536, 0x936, 0x3F,
    0xF3, 0x83F, 0x8F3, 0xED, 0x1201, 0x3E, 0x2430, 0x2836, 0x2D00, 0x1500, 0x2409, 0x48039, 0x900, 0x30006, 0x2800, 0x8,
    0x0, 0x48309, 0x220, 0x12CE, 0x12ED, 0x2B6E5, 0x68B5D, 0x400, 0xC00, 0x2100, 0x3FC0, 0x12C0, 0x84000, 0xC0, 0x4000, 0x2400,
    0x243F, 0x1200, 0xDB, 0xCF, 0xE6, 0xED, 0xFD, 0x7, 0xFF, 0xEF, 0x48009, 0xA001, 0x2408, 0xC8, 0x908, 0x1083 };
/* Set 1 is the one above. The others have some different signs. */
static const struct { uint8_t set; char letter; uint32_t shapes; } other_letters[] = {
    { 0, '@', 0x3FFF }, { 0, '[', 0x30 }, { 0, ']', 0x6 }, { 0, '^', 0x12C8 }, { 0, '!', 0x23F }, { 0, '#', 0x24C8 }, { 0, '%', 0x43F }, { 0, '&', 0xBF },
    { 0, ':', 0x103F }, { 0, ';', 0x203F }, { 0, '<', 0x7F }, { 0, '>', 0x13F }, { 2, ']', 0x3000F }, { 2, '!', 0x24C8 }, { 2, '%', 0x0 }, { 2, '&', 0x0 },
    { 2, ':', 0x0 }, { 2, ';', 0x0 } };
static uint32_t shapes_of(int set, int n) {
    for (uint32_t i = 0; i < sizeof other_letters / sizeof *other_letters; i++) if (other_letters[i].set == set && (other_letters[i].letter & 63) == n) return other_letters[i].shapes;
    return segment_sets[n];
}
typedef struct { Point points[10]; int count; double lean, bottom; } Outline;
static void point(Outline *o, double x, double y) { float v = (float)y; o->points[o->count++] = point_at((float)((float)x + (float)((o->bottom - v) * o->lean)), v); }
static void segment_shape(Outline *o, const SegmentLetters *s, int n, const float *f) {
    double L = f[0], T = f[1], R = f[2], B = f[3], t = s->thickness, h = (float)(t / 2), e = (float)(s->space / 2), y = (float)((B + T) / 2), x = (float)((L + R) * s->middle / 100), cut = (float)(s->corner * t / 100), half = (float)(cut / 2); int whole = s->height > 18; o->count = 0;
#define P(a, b) point(o, a, b)
    switch (n) {
    case 0: P(L + e + cut, T); P(L + e + half, T + half); P(L + t + e, T + t); if (whole) { P(x - h - e, T + t); P(x - e, T + h); P(x + e, T + h); P(x + h + e, T + t); } P(R - t - e, T + t); P(R - e - half, T + half); P(R - e - cut, T); break;
    case 1: P(R, y - h - e); P(R - h, y - e); P(R - t, y - h - e); P(R - t, T + t + e); P(R - half, T + e + half); P(R, T + e + cut); break;
    case 2: P(R, B - e - cut); P(R - half, B - e - half); P(R - t, B - t - e); P(R - t, y + h + e); P(R - h, y + e); P(R, y + h + e); break;
    case 3: P(L + t + e, B - t); P(L + e + half, B - half); P(L + e + cut, B); P(R - e - cut, B); P(R - e - half, B - half); P(R - t - e, B - t); if (whole) { P(x + h + e, B - t); P(x + e, B - h); P(x - e, B - h); P(x - h - e, B - t); } break;
    case 4: P(L, y + h + e); P(L + h, y + e); P(L + t, y + h + e); P(L + t, B - t - e); P(L + half, B - e - half); P(L, B - e - cut); break;
    case 5: P(L, T + e + cut); P(L + half, T + e + half); P(L + t, T + t + e); P(L + t, y - h - e); P(L + h, y - e); P(L, y - h - e); break;
    case 6: P(L + h + e, y); P(L + t + e, y - h); P(x - h - e, y - h); P(x - e, y); P(x - h - e, y + h); P(L + t + e, y + h); break;
    case 7: P(x + e, y); P(x + h + e, y - h); P(R - t - e, y - h); P(R - h - e, y); P(R - t - e, y + h); P(x + h + e, y + h); break;
    case 8: P(L + t + e, T + t + e); P(L + t + h + e, T + t + e); P(x - h - e, y - 2 * t - e); P(x - h - e, y - h - e); P(x - t - e, y - h - e); P(L + t + e, T + 2 * t + h + e); break;
    case 9: P(x, h < 1 ? T + t + e : T + h + e); P(x + h, T + t + e); P(x + h, y - h - e); P(x, y - e); P(x - h, y - h - e); P(x - h, T + t + e); break;
    case 10: P(R - t - h - e, T + t + e); P(R - t - e, T + t + e); P(R - t - e, T + 2 * t + h + e); P(x + t + e, y - h - e); P(x + h + e, y - h - e); P(x + h + e, y - 2 * t - e); break;
    case 11: P(x + h + e, y + h + e); P(x + t + e, y + h + e); P(R - t - e, B - 2 * t - h - e); P(R - t - e, B - t - e); P(R - t - h - e, B - t - e); P(x + h + e, y + 2 * t + e); break;
    case 12: P(x, y + e); P(x + h, y + h + e); P(x + h, B - t - e); P(x, h < 1 ? B - t - e : B - h - e); P(x - h, B - t - e); P(x - h, y + h + e); break;
    case 13: P(L + t + e, B - t - e); P(L + t + e, B - 2 * t - h - e); P(x - t - e, y + h + e); P(x - h - e, y + h + e); P(x - h - e, y + 2 * t + e); P(L + t + h + e, B - t - e); break;
    case 15: P(L + e + cut, T); P(L + e + half, T + half); P(L + t + e, T + t); P(x - h - e, T + t); P(x - e, T + h); P(x - e, T); break;
    case 16: P(x + e, T); P(x + e, T + h); P(x + h + e, T + t); P(R - t - e, T + t); P(R - e - half, T + half); P(R - e - cut, T); break;
    case 17: P(x + h + e, B - t); P(x + e, B - h); P(x + e, B); P(R - e - cut, B); P(R - e - half, B - half); P(R - t - e, B - t); break;
    case 18: P(L + t + e, B - t); P(x - h - e, B - t); P(x - e, B - h); P(x - e, B); P(L + e + cut, B); P(L + e + half, B - half); break;
    }
#undef P
}
/* The dot of a letter, and the tail that makes it a comma. A single pixel if the segments are thin. */
static void letter_dot(Bitmap *to, const SegmentLetters *s, const float *f, int tail, uint32_t colour) {
    float t = s->thickness, h = t / 2; if (t > 1) { soft_dot(to, colour, 1, h, tail ? f[2] : f[2] + h, tail ? f[3] : f[3] - h); return; }
    int x = (int)(tail ? f[2] : f[2] + 1), y = (int)(tail ? f[3] : f[3] - 1); if (f[2] + 1 < s->width && x >= 0 && y >= 0 && y < to->height) to->pixels[y * to->width + x] = colour;
}
static void add_light(void *unused, uint32_t from, uint32_t *to, uint32_t opacity) {
    uint32_t p = (*to | from) & 0xFF000000; (void)unused; (void)opacity;
    for (int i = 0; i < 24; i += 8) { uint32_t v = (*to >> i & 0xFF) + (from >> i & 0xFF); p |= (v > 255 ? 255 : v) << i; }
    *to = p;
}
void segment_letters(const SegmentLetters *s, Bitmap *dark, Bitmap *strip, Bitmap *parts) {
    int w = s->width, h = s->height; bitmap_fill(strip, bitmap_all(strip), 0); bitmap_fill(parts, bitmap_all(parts), 0); bitmap_fill(dark, bitmap_all(dark), s->background); if (w <= 0 || h <= 0) return;
    float f[4] = { s->border_x / 2, s->border_y / 2, (float)(w - s->border_x / 2.), (float)((h & 1 ? h : h - 1) - s->border_y / 2.) };
    Outline o = { .bottom = f[3], .lean = draw_sine(s->slope * 3.14159265358979323846 / 180) / draw_cosine(s->slope * 3.14159265358979323846 / 180) };
    Picture one = { scratch(w, h), { DRAW_CUSTOM, 0, 255, 0, add_light, 0 } }; if (!one.bitmap.pixels) return;
    for (int i = 0; i < SHAPES; i++) {
        bitmap_fill(&one.bitmap, one.bitmap.clip, 0);
        if (i == SHAPE_DOT || i == SHAPE_TAIL) { letter_dot(&one.bitmap, s, f, i == SHAPE_TAIL, s->on); letter_dot(dark, s, f, i == SHAPE_TAIL, s->off); }
        else { segment_shape(&o, s, i, f); polygon_fill(&one.bitmap, o.points, &o.count, 1, MIX_BLEND, s->on); polygon_fill(dark, o.points, &o.count, 1, MIX_BLEND, s->off); }
        bitmap_cut_background(&one.bitmap); bitmap_set_alpha(dark, 255); int half = i >= SHAPE_HALVES && i < SHAPE_TAIL; if (half && !s->sixteen) continue;
        for (int n = 0; n < STRIP_LETTERS; n++) {
            uint32_t shapes = shapes_of(s->letters, n); if (s->sixteen && shapes & HALVES && (i == SHAPE_TOP || i == SHAPE_BOTTOM)) continue;                                 /* this letter has the halves instead */
            if (shapes >> i & 1) picture_put(strip, n * w, 0, &one);
        }
        if (i < SHAPE_HALVES) picture_put(parts, i * w, 0, &one);
    }
    draw_free(one.bitmap.pixels);
}
int segment_letters_draw(Bitmap *to, const Bitmap *strip, const Bitmap *parts, const SegmentLine *l, uint32_t *shown, const uint32_t *now) {
    static const uint8_t bit_of[SHAPE_HALVES] = { 2, 1, 5, 9, 13, 0, 15, 14, 6, 3, 7, 11, 10, 4, 12 };                                                                        /* how the machines number the parts */
    const DrawStyle copy = { DRAW_COPY, 0, 255, 0, 0, 0 }, blend = { DRAW_MIX, MIX_BLEND, 255, 0, 0, 0 }; int any = 0, w = l->width;
    for (int i = 0; i < l->columns; i++) {
        uint32_t c = now ? now[i] : shown[i]; if (now && c == shown[i]) continue;
        int x = l->left + (l->reversed ? l->columns - 1 - i : i) * w; shown[i] = c; any = 1;
        if (c & 0x10000) { bitmap_fill_clipped(to, (Rect){ x, 0, x + w, to->height }, 0); for (int n = 0; n < SHAPE_HALVES; n++) if (c >> bit_of[n] & 1) bitmap_put(to, x, 0, to->clip, parts, part(parts, w, n), &blend); continue; }
        if (!c || c & 0x60000) c = ' ';
        bitmap_put(to, x, 0, to->clip, strip, part(strip, w, c & 63), &copy); if (has_mark(c)) bitmap_put(to, x, 0, to->clip, strip, part(strip, w, c >> 8 & 63), &blend);
    }
    return any;
}

void text_lcd_letter(Bitmap *strip, const TextLcd *l, int n, const uint8_t *font) {
    uint32_t off = font[5] ? 0 : l->off;
    for (int c = 0; c < 6; c++) for (int r = 0; r < 7; r++) box(strip, (6 * n + c) * (l->width + l->space), (c == 5) + r * (l->height + l->space), l->width, l->height, font[c] >> r & 1 ? l->on : c < 5 || r == 6 ? off : 0);
}
void text_lcd_own_letter(Bitmap *strip, const TextLcd *l, int n, const uint8_t *bits) {
    for (int c = 0; c < 5; c++) for (int r = 0; r < 7; r++) { int at = r * 5 + c + 3; box(strip, (6 * n + c) * (l->width + l->space), r * (l->height + l->space), l->width, l->height, bits[at / 8] >> at % 8 & 1 ? l->on : l->off); }
}
static Rect lcd_place(const TextLcd *l, int place, int height) { int w = (l->width + l->space) * 6, x = place % 16 * (w + l->between) + 3, y = place / 16 * (l->height * 9 + l->lines) + 3; return (Rect){ x, y, x + w, y + height }; }
void text_lcd_put(Bitmap *to, const Picture *strip, const TextLcd *l, int n, int place) {
    Rect r = lcd_place(l, place, 0); if (n < TEXT_LCD_LETTERS) picture_put_part(to, r.left, r.top, strip, part(&strip->bitmap, r.right - r.left, n));
}
void text_lcd_draw(Bitmap *to, Bitmap *layer, const Picture *layer_picture, const Picture *strip, const TextLcd *l, uint32_t *shown, const uint32_t *now) {
    for (int i = 0; i < TEXT_LCD_PLACES; i++) {
        uint32_t c = now[i]; if (c == shown[i]) continue;
        shown[i] = c; if (!(c & TEXT_LCD_ADD)) text_lcd_put(to, strip, l, ' ', i);
        if ((c & 0xFFFF) == ' ') continue;
        text_lcd_put(layer, strip, l, c & 0xFF, i); if (!(c & TEXT_LCD_HIDDEN)) { Rect r = lcd_place(l, i, strip->bitmap.height); picture_put_part(to, r.left, r.top, layer_picture, r); }
    }
}
