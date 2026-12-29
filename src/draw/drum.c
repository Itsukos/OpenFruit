/* The normal reel. MFME calculates with 80 bits and rounds in between: every (float) and (int) here is a place where it does. */
#include "drum.h"
#include "shapes.h"
#define PI 3.14159265358979323846
static int more(int a, int b) { return a > b ? a : b; }
static int along(const Drum *r) { return r->sideways ? r->width : r->height; }
static int across(const Drum *r) { return r->sideways ? r->height : r->width; }
/* A part along the drum, from side to side. */
static Rect strip_of(const Drum *r, int from, int to, int first, int last) { return r->sideways ? (Rect){ from, first, to, last } : (Rect){ first, from, last, to }; }

void drum_strip_size(const Bitmap *b, int sideways, int stops, int *width, int *height) {
    int level = b->width > b->height; *width = b->width; *height = b->height;
    if (level && !sideways) { *width = b->height; *height = b->width; }
    if (!level && sideways) { *width = b->width * stops; *height = b->height / stops; }
}
void drum_strip(Bitmap *to, const Bitmap *b, int sideways, int stops) {
    int level = b->width > b->height, w = b->width, h = b->height;
    if (level == !!sideways) { for (int i = 0; i < w * h; i++) to->pixels[i] = b->pixels[i]; return; }
    if (level) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) to->pixels[x * to->width + h - 1 - y] = b->pixels[y * w + x]; return; }
    for (int i = 0; i < stops; i++) for (int y = 0; y < h / stops; y++) for (int x = 0; x < w; x++) to->pixels[y * to->width + i * w + x] = b->pixels[(i * (h / stops) + y) * w + x];      /* the symbols stay upright */
}
uint32_t drum_band(const Drum *r, Bitmap *band, const Picture *strip, int cut, uint32_t beside, uint32_t no_light) {
    Picture p = *strip; uint32_t *pixels = 0, background = 255; int size = p.bitmap.width * p.bitmap.height; bitmap_fill(band, bitmap_all(band), beside); if (size <= 0) return background;
    if (cut && (pixels = draw_memory((uint32_t)size * 4))) {
        for (int i = 0; i < size; i++) pixels[i] = p.bitmap.pixels[i];
        p.bitmap.pixels = pixels; uint32_t corner = pixels[size - 1], colour = pixel_multiply(corner | 0xFF000000, no_light) & 0xFFFFFF; bitmap_set_alpha(&p.bitmap, 255); bitmap_cut_out(&p.bitmap, corner);
        for (int i = 0; i < size; i++) if (!(pixels[i] >> 24)) pixels[i] = colour;
        bitmap_set_alpha(&p.bitmap, 255); background = pixels[size - 1];
    }
    picture_stretch(band, strip_of(r, 0, r->band, r->edge, across(r) - r->edge), &p, bitmap_all(&p.bitmap)); if (pixels) draw_free(pixels);
    return background;
}

void drum_measure(Drum *r, int strip_length, int size) {
    int seen = along(r); r->band = strip_length * 4;
    if (size && r->band) {
        float wide = (float)((long double)r->band / PI), angle = (float)((long double)size / wide), chord = (float)(draw_long_sine(angle) * wide);
        if (chord > 0 && (long double)chord / 100 <= r->stops / 2) r->view = (int)((long double)chord * 2);
    }
    long double s = draw_long_sine((double)((long double)PI / r->stops * ((long double)r->view / 100))); if (s <= 0) s = 1;
    r->radius = (float)((long double)seen / 2 / s); r->inside = (int)(seen / s);
}
/* How far a line of the picture is around a drum with this radius, seen from the middle of the front, in the length of half a turn. */
static double around(double middle, int y, double radius) { return (double)draw_long_arc_cosine((double)((middle - y) / (long double)radius)); }
void drum_rows(Drum *r) {
    int symbol = r->band / r->stops, n = 0; double half = r->inside / 2., turn = r->band / 2.; for (int i = 0; i <= DRUM_PLACES; i++) r->row[i] = 0;
    int next = (int)(-((long double)symbol / 2 + 2 * symbol)); next = (int)(next - (long double)r->lamps_moved * symbol / (r->steps / r->stops));
    for (int y = 0; y <= r->inside && n <= DRUM_PLACES; y++) if ((float)((around(half, y, half) / (long double)PI - .5) * turn + .5) >= next) { next += symbol; r->row[n++] = y; }
}
Rect drum_lamps_window(const Drum *r) { int e = more(r->edge, 0); return strip_of(r, 0, along(r), e, across(r) - e); }
Rect drum_lamps_part(const Drum *r) { int e = more(r->edge, 0); return strip_of(r, (r->inside - along(r)) / 2, (r->inside + along(r)) / 2, e, across(r) - 2 * e - e); }
static int row_after(const Drum *r, int i) { return i < DRUM_PLACES ? r->row[i + 1] : r->sideways ? r->row[0] : 0; }
Rect drum_lamp(const Drum *r, int i) { return strip_of(r, r->row[i], row_after(r, i), 0, across(r) - 2 * more(r->edge, 0)); }
Rect drum_symbol(const Drum *r, int i) {
    int e = more(r->edge, 0), move = (along(r) >> 1) - (r->inside >> 1); Rect p = strip_of(r, r->row[i] + move, row_after(r, i) + move, e, across(r) - e); if (r->sideways) p.bottom -= e; return p;
}

static float first_position(const Drum *r) { int symbol = r->band / r->stops; return (float)((long double)symbol / 2 - (long double)r->stops * symbol / 4); }
static void table_of(const Drum *r, float *table) { double middle = along(r) / 2., turn = r->band / 2.; for (int y = 0; y < along(r); y++) table[y] = (float)(around(middle, y, r->radius) / (long double)PI * turn); }
static int down(double v) { int n = (int)v; return n > v ? n - 1 : n; }
static void show(const Drum *r, Bitmap *to, const Bitmap *band, const float *table, float position, int rough) {
    int rows = along(r), wide = across(r), all = r->band;
    for (int y = 0; y < rows; y++) {
        long double v = (long double)table[y] + position + .5f; int from = down(rough ? (float)v : (double)v);
        if (from < 0) from += all; else if (from >= all) from -= all;
        if (from >= all) from -= all;
        if (from < 0 || from >= all) continue;
        if (r->sideways) for (int x = 0; x < wide; x++) to->pixels[x * to->width + y] = band->pixels[x * band->width + from];
        else for (int x = 0; x < wide; x++) to->pixels[y * to->width + x] = band->pixels[from * band->width + x];
    }
}
void drum_show(const Drum *r, Bitmap *to, const Bitmap *band, float position) {
    float *table = r->band && along(r) > 0 ? draw_memory((uint32_t)along(r) * 4) : 0; if (!table) return;
    float moved = (float)((long double)r->band / r->steps * position); int symbol = r->band / r->stops;
    table_of(r, table); show(r, to, band, table, (float)((long double)symbol / 2 - (long double)r->stops * symbol / 4 + moved), 0); draw_free(table);
}
void drum_show_all(const Drum *r, const Bitmap *band, int frames, Bitmap *to, void (*shown)(void *, int), void *context) {
    float *table = along(r) > 0 ? draw_memory((uint32_t)along(r) * 4) : 0; if (!table) return;
    float position = first_position(r), step = (float)((long double)r->band / r->steps); table_of(r, table);
    for (int i = 0; i < frames; i++) { if (r->band) show(r, to, band, table, position, 1); shown(context, i); position = (float)((long double)step + position); }
    draw_free(table);
}
void drum_lights(const Drum *r, Bitmap *to, const Picture *const lamp[DRUM_LAMPS], uint32_t lit, uint32_t no_light) {
    bitmap_fill(to, bitmap_all(to), no_light); for (int i = 0; i < DRUM_LAMPS; i++) if (lit >> i & 1) picture_stretch(to, drum_lamp(r, i % DRUM_PLACES), lamp[i], lamp[i]->bitmap.clip);
}
void drum_glow(void *context, uint32_t from, uint32_t *to, uint32_t opacity) { (void)context; (void)opacity; *to = (pixel_add(from, *to) & 0xFFFFFF) | ((from | *to) & 0xFF000000); }

int drum_lines(const Drum *r, Bitmap *to, const DrumLines *l) {
    int w = to->width, h = to->height, lines = l->pen ? l->lines : 0; if (!lines && !l->border) return 0;
    bitmap_fill(to, bitmap_all(to), CUT_COLOUR);
#define LINE(...) SHAPE(to, SHAPE_LINE, l->pen, l->line, 0, __VA_ARGS__)
    if (lines) for (int i = 0, n = l->reel; i < 3; i++) {
        Rect p = drum_symbol(r, i + 1); int top = p.top + 2, bottom = p.bottom - 2;
        if (i == 1 || (i == 0 && lines > 2) || (i == 2 && lines > 1)) {
            if (r->sideways) { int x = (p.left + p.right) / 2; LINE(x, 0, x, h); } else { int y = (p.top + p.bottom) / 2; LINE(0, y, w, y); }
        }
        if (lines < 4 || r->sideways) continue;
        if (n % 3 == i) LINE(0, top, w, bottom);
        if (lines > 5 && n - 4 == i) LINE(0, top, w, bottom);
        if (n % 3 == 2 - i) LINE(0, bottom, w, top);
        if (lines > 5 && 6 - n == i) LINE(0, bottom, w, top);
    }
    for (int i = 0; i < l->border && w > 2 * i && h > 2 * i; i++) bitmap_frame(to, (Rect){ i, i, w - i, h - i }, l->frame | 0xFF000000);
    bitmap_set_alpha(to, 255); bitmap_cut_out(to, CUT_COLOUR); return 1;
}
