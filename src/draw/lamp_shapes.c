#include "lamp_shapes.h"
static int lower(int a, int b) { return a < b ? a : b; }
static int whole(long double v) { return (int)v; }
static long double down(double v) { int i = (int)v; return i > v ? i - 1 : i; }
/* MFME calculates with 80 bits, and only keeps the angle in 64. At the edge between two pixels that makes a difference. */
static void star(Bitmap *to, const LampShape *l) {
    int p[LAMP_STAR_POINTS * 2], n = lower(l->points, LAMP_STAR_POINTS), x = to->width / 2, y = to->height / 2, size = lower(x, y) - 3; double inner = (double)((100.0L - l->inner) / 100.0L);
    for (int i = 0; i < n; i++) {
        double angle = (double)((360.0L / l->points * i - l->start) * 3.141592653589793L / 180.0L); long double r = i & 1 ? (long double)inner * size : (long double)size;
        p[2 * i] = whole(down((double)(draw_long_cosine(angle) * r)) + x); p[2 * i + 1] = whole(down((double)(draw_long_sine(angle) * r)) + y);
    }
    if (n > 0) draw_shape(to, SHAPE_POLYGON, p, 2 * n, 1, l->line, l->fill);
}
static void pie(Bitmap *to, const LampShape *l) {
    int x = to->width / 2, y = to->height / 2; float half = (float)x, wide = (float)(l->wide * 3.141592653589793L / 360.0L), turn = (float)(l->turn * 3.141592653589793L / 360.0L); turn = (float)(wide / 2.0L + turn); float back = (float)((long double)turn - wide);
    float fx = (float)(draw_long_sine(turn) * x + x), fy = (float)(y - draw_long_cosine(turn) * y), tx = (float)(draw_long_sine(back) * x + x), ty = (float)(y - draw_long_cosine(back) * y);
    SHAPE(to, SHAPE_PIE, 1, l->line, l->fill, whole((long double)x - half), whole((long double)y - half), whole((long double)x + half), whole((long double)y + half), (int)fx, (int)fy, (int)tx, (int)ty);
}
void lamp_shape(Bitmap *to, const LampShape *l, int *text_x, int *text_y) {
    int w = to->width, h = to->height, x = w / 2, y = h / 2, right = w - 1, bottom = h - 1; bitmap_fill(to, bitmap_all(to), (uint32_t)LAMP_NOTHING); *text_x = x; *text_y = y;
#define LAMP(kind, ...) SHAPE(to, kind, 1, l->line, l->fill, __VA_ARGS__)
    switch (l->kind) {
    case LAMP_BOX: case LAMP_SQUARE: LAMP(SHAPE_OUTLINED, 0, 0, w, h); break;
    case LAMP_ROUND_BOX: case LAMP_ROUND_SQUARE: LAMP(SHAPE_ROUND_BOX, 0, 0, w, h, l->corner, l->corner); break;
    case LAMP_ELLIPSE: case LAMP_CIRCLE: LAMP(SHAPE_ELLIPSE, 0, 0, w, h); break;
    case LAMP_DIAMOND: LAMP(SHAPE_POLYGON, x, 0, right, y, x, bottom, 0, y); break;
    case LAMP_STAR: case LAMP_STAR_SQUARE: star(to, l); break;
    case LAMP_LEFT: LAMP(SHAPE_POLYGON, 0, y, right, 0, right, bottom); *text_x = w * 2 / 3; break;
    case LAMP_RIGHT: LAMP(SHAPE_POLYGON, 0, 0, right, y, 0, bottom); *text_x = w / 3; break;
    case LAMP_UP: LAMP(SHAPE_POLYGON, x, 0, 0, bottom, right, bottom); *text_y = h * 2 / 3; break;
    case LAMP_DOWN: LAMP(SHAPE_POLYGON, 0, 0, x, bottom, right, 0); *text_y = h / 3; break;
    case LAMP_HALF_LEFT: LAMP(SHAPE_CHORD, 0, 0, w, h, x, 0, x, h); *text_x = w / 4; break;
    case LAMP_HALF_RIGHT: LAMP(SHAPE_CHORD, 0, 0, w, h, x, h, x, 0); *text_x = w * 3 / 4; break;
    case LAMP_HALF_TOP: LAMP(SHAPE_CHORD, 0, 0, w, h, w, y, 0, y); *text_y = h / 4; break;
    case LAMP_HALF_BOTTOM: LAMP(SHAPE_CHORD, 0, 0, w, h, 0, y, w, y); *text_y = h * 3 / 4; break;
    case LAMP_PIE: pie(to, l); break;
    }
    bitmap_set_alpha(to, 255);
}
Rect lamp_fit(Rect r, int width, int height) {
    float shape = (float)((long double)width / height); int w = r.right, h = whole((long double)w * shape);                  /* the wrong way around for pictures that are not square, as in MFME */
    if (r.bottom < h) { h = r.bottom; w = whole((long double)h / shape); }
    if (w < r.right) { r.left = (r.right - w) / 2; r.right = (r.right + w) / 2; } else r.right = w;
    if (h < r.bottom) { r.top = (r.bottom - h) / 2; r.bottom = (r.bottom + h) / 2; } else r.bottom = h;
    return r;
}
void lamp_picture(Bitmap *paper, const Picture *p, Rect place, int pressed, int clear) {
    const Bitmap *b = &p->bitmap; int w = paper->width; if (clear) bitmap_fill(paper, bitmap_all(paper), b->pixels[(b->height - 1) * b->width]);
    if (b->width != 2 * w || b->height != paper->height) { picture_stretch(paper, place, p, bitmap_all(b)); return; }
    if (pressed) { place.left += w; place.right += w; }
    picture_put_part(paper, 0, 0, p, place);
}
void lamp_finish(Bitmap *strip) { bitmap_cut_out(strip, (uint32_t)LAMP_NOTHING); for (int i = 0; i < strip->width * strip->height; i++) if (!(strip->pixels[i] >> 24)) strip->pixels[i] = 0; }
void lamp_brightness(void *context, uint32_t from, uint32_t *to, uint32_t opacity) {
    (void)context; (void)opacity; if (*to >> 24) *to = ((from >> 16 & 0xFF) * 61 + (from >> 8 & 0xFF) * 174 + (from & 0xFF) * 21) >> 8 << 24 | (*to & 0xFFFFFF);
}
