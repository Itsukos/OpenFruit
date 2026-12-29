#include "buttons.h"
#include "shapes.h"
static int size(int a) { return a < 0 ? -a : a; }
static void dot(Bitmap *to, int x, int y, uint32_t c) { if (x >= to->clip.left && x < to->clip.right && y >= to->clip.top && y < to->clip.bottom) to->pixels[y * to->width + x] = c; }
static int divide_down(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }                     /* b is positive */
static int divide_up(int a, int b) { return -divide_down(-a, b); }
void shape_line(Bitmap *to, int x1, int y1, int x2, int y2, uint32_t colour) {
    int dx = x2 - x1, dy = y2 - y1, flat = size(dx) >= size(dy), length = flat ? size(dx) : size(dy), rise = flat ? dy : dx;
    for (int i = 0; i < length; i++) {
        int side = divide_down(2 * rise * i + length - 1, 2 * length);
        if (flat) dot(to, x1 + (dx > 0 ? i : -i), y1 + side, colour); else dot(to, x1 + side, y1 + (dy > 0 ? i : -i), colour);
    }
}
void shape_triangle(Bitmap *to, const int x[3], const int y[3], uint32_t line, uint32_t fill) {
    int top = y[0], bottom = y[0]; for (int i = 1; i < 3; i++) { if (y[i] < top) top = y[i]; if (y[i] > bottom) bottom = y[i]; }
    for (int row = top; row < bottom; row++) {
        int edge[2], n = 0;
        for (int i = 0; i < 3; i++) {
            int a = i, b = (i + 1) % 3; if (y[a] > y[b]) { a = b; b = i; }
            if (y[a] <= row && row < y[b]) edge[n++] = x[a] + divide_up((x[b] - x[a]) * (row - y[a]), y[b] - y[a]);
        }
        int left = edge[0] < edge[1] ? edge[0] : edge[1], right = edge[0] < edge[1] ? edge[1] : edge[0];  /* every row crosses two sides */
        for (int i = left; i < right; i++) dot(to, i, row, fill);
    }
    for (int i = 0; i < 3; i++) shape_line(to, x[i], y[i], x[(i + 1) % 3], y[(i + 1) % 3], line);
}

enum { NOTHING = (int)0xFFC9B1D3, INSIDE = (int)0xFFFEFEF1 };                /* two colours that mark the places outside of the button, and the ones to fill */
void button_middle(int shape, int width, int height, int *x, int *y) { *x = shape == BUTTON_LEFT ? width * 2 / 3 : shape == BUTTON_RIGHT ? width / 3 : width / 2; *y = height / 2; }
static void path(Bitmap *to, const int (*points)[2], int count, uint32_t colour) { for (int i = 1; i < count; i++) shape_line(to, points[i - 1][0], points[i - 1][1], points[i][0], points[i][1], colour); }
#define PATH(colour, ...) path(to, (const int[][2]){ __VA_ARGS__ }, sizeof((const int[][2]){ __VA_ARGS__ }) / sizeof(int[2]), colour)
#define CORNERS(x1, y1, x2, y2, x3, y3) shape_triangle(to, (const int[3]){ x1, x2, x3 }, (const int[3]){ y1, y2, y3 }, dark, INSIDE)
/* The outline: two lines next to each other, the lower right side dark and the upper left side bright, or the other way around when pressed. */
static void outline(Bitmap *to, int shape, uint32_t shadow, int pressed) {
    int w = to->width, h = to->height, x = w / 2, y = h / 2; uint32_t dark = pressed ? 0xFFFFFFFF : 0xFF000000, bright = pressed ? 0xFF000000 : 0xFFFFFFFF;
    bitmap_fill(to, bitmap_all(to), NOTHING);
    switch (shape) {
    case BUTTON_BOX:
        PATH(shadow, { 0, h - 1 }, { 0, 0 }, { w - 2, 0 }, { w - 2, h - 2 }, { 1, h - 2 }); PATH(dark, { w - 1, 0 }, { w - 1, h - 1 }, { 0, h - 1 }); PATH(bright, { 1, h - 2 }, { 1, 1 }, { w - 2, 1 });
        shape_box(to, (Rect){ 2, 2, w - 2, h - 2 }, INSIDE); break;
    case BUTTON_UP:
        PATH(shadow, { 0, h - 1 }, { x, 0 }); PATH(dark, { x, 0 }, { w - 1, h - 1 }, { 0, h - 1 }); CORNERS(x, 1, 1, h - 2, w - 2, h - 2);
        PATH(shadow, { 1, h - 2 }, { w - 2, h - 2 }, { x, 1 }); PATH(bright, { x, 1 }, { 1, h - 2 }); break;
    case BUTTON_DOWN:
        PATH(shadow, { x, h - 1 }, { 0, 0 }, { w - 1, 0 }); PATH(dark, { w - 1, 0 }, { x, h - 1 }); CORNERS(x, h - 2, 1, 1, w - 2, 1);
        PATH(shadow, { x, h - 2 }, { w - 2, 1 }); PATH(bright, { w - 2, 1 }, { 1, 1 }, { x, h - 2 }); break;
    case BUTTON_LEFT:
        PATH(shadow, { 0, y }, { w - 1, 0 }); PATH(dark, { w - 1, 0 }, { w - 1, h - 1 }, { 0, y }); CORNERS(1, y, w - 2, 1, w - 2, h - 2);
        PATH(shadow, { w - 2, 1 }, { w - 2, h - 2 }, { 1, y }); PATH(bright, { 1, y }, { w - 2, 1 }); break;
    case BUTTON_RIGHT:
        PATH(shadow, { 0, h - 1 }, { 0, 0 }, { w - 1, y }); PATH(dark, { w - 1, y }, { 0, h - 1 }); CORNERS(1, 1, w - 2, y, 1, h - 2);
        PATH(shadow, { 1, h - 2 }, { w - 2, y }); PATH(bright, { w - 2, y }, { 1, 1 }, { 1, h - 2 }); break;
    case BUTTON_ROUND: {
        int low = w * 30 / 100, high = w * 70 / 100; SHAPE(to, SHAPE_ARC, 1, shadow, 0, 0, 0, w, h, high, 0, low, h); SHAPE(to, SHAPE_ARC, 1, dark, 0, 0, 0, w, h, low, h, high, 0); SHAPE(to, SHAPE_ELLIPSE, 1, dark, INSIDE, 1, 1, w - 1, h - 1);
        SHAPE(to, SHAPE_ARC, 1, bright, 0, 1, 1, w - 1, h - 1, high, 0, low, h); SHAPE(to, SHAPE_ARC, 1, shadow, 0, 1, 1, w - 1, h - 1, low, h, high, 0); }
    }
    bitmap_set_alpha(to, 255);
}
static void into_button(void *context, uint32_t from, uint32_t *to, uint32_t opacity) { (void)context; (void)opacity; if ((*to & 0xFFFFFF) == (INSIDE & 0xFFFFFF) && from >> 24) *to = from; }
/* Which frames show what, as bits. */
enum { OFF = 1 << 0 | 1 << 4, FIRST = 1 << 1 | 1 << 5, SECOND = 1 << 2 | 1 << 6, BOTH = 1 << 3 | 1 << 7 };
static void stamp(Bitmap *strip, const Bitmap *paper, int frames, int down) {                           /* down: how much lower when the button is pressed */
    Picture p = { *paper, { DRAW_CUSTOM, 0, 255, 0, into_button, 0 } };
    for (int i = 0; i < BUTTON_FRAMES; i++) if (frames >> i & 1) picture_put(strip, 0, paper->height * i + (i >= BUTTON_FRAMES / 2 ? down : 0), &p);
}
static void clear(Bitmap *b, uint32_t colour) { bitmap_fill(b, bitmap_all(b), colour); }
static void stretch(Bitmap *paper, Rect place, const Picture *p) { if (p) picture_stretch(paper, place, p, bitmap_all(&p->bitmap)); }
void button_frames(Bitmap *strip, const ButtonLook *b, int width, int height) {
    Bitmap paper = { draw_memory((uint32_t)width * (uint32_t)height * 4), width, height, { 0, 0, width, height } }; Picture whole = { paper, { DRAW_COPY, 0, 255, 0, 0, 0 } };
    Rect all = { 0, 0, width, height }, upper = { 0, 0, width, height / 2 }, lower = { 0, height / 2, width, height };
    for (int i = 0; i < BUTTON_FRAMES; i++) { if (i % 4 == 0) outline(&paper, b->shape, b->shadow, i >= 4); picture_put(strip, 0, height * i, &whole); }
    const Picture *first = b->first_picture, *second = b->second_picture;
    if (b->off_picture) {
        clear(&paper, b->split ? b->off : (uint32_t)NOTHING); stretch(&paper, b->place, b->off_picture); stamp(strip, &paper, OFF, 1);
        clear(&paper, NOTHING); if (b->split) picture_stretch(&paper, upper, first, (Rect){ 0, 0, first->bitmap.width, first->bitmap.height / 2 }); else stretch(&paper, b->place, first);
        stamp(strip, &paper, b->split ? FIRST : FIRST | BOTH, 1);
        clear(&paper, NOTHING); if (b->split) picture_stretch(&paper, lower, second, (Rect){ 0, second->bitmap.height / 2, second->bitmap.width, second->bitmap.height }); else stretch(&paper, b->place, second);
        stamp(strip, &paper, b->split ? SECOND : SECOND | BOTH, 1);
    } else {
        clear(&paper, b->off); stamp(strip, &paper, OFF, 0);
        if (b->split) bitmap_fill(&paper, upper, b->first); else clear(&paper, b->first);
        stretch(&paper, b->split ? upper : all, b->cover[0]); stamp(strip, &paper, b->split ? FIRST : FIRST | BOTH, 0);
        clear(&paper, b->off); if (b->split) bitmap_fill(&paper, lower, b->second); else clear(&paper, b->second);
        stretch(&paper, b->split ? lower : all, b->cover[1]); stamp(strip, &paper, b->split ? SECOND : SECOND | BOTH, 0);
        if (b->split) { clear(&paper, b->second); stamp(strip, &paper, BOTH, 0); }                            /* as MFME does. Not used when drawing: each bulb has its own half */
    }
    draw_free(paper.pixels);
}
void button_finish(Bitmap *strip, int split, int width, int height) {
    bitmap_set_alpha(strip, 255); bitmap_cut_out(strip, NOTHING); if (!split) return;
    for (int i = 0; i < BUTTON_FRAMES; i++) if ((FIRST | SECOND) >> i & 1) {                              /* only the half with the light. The rest is shown by the frame without light */
        int second = SECOND >> i & 1, y = height * i; bitmap_fill_clipped(strip, (Rect){ 0, y + (second ? 0 : height / 2), width, y + (second ? height / 2 : height) }, 0);
    }
}

void check_box_draw(Bitmap *to, const BoxColours *c, int ticked, int grey) {
    int y = (to->height - 12) / 2; static const uint8_t tick[] = { 5, 6, 7, 6, 5, 4, 3 };
    PATH(c->shadow, { 0, y + 12 }, { 0, y }, { 13, y }); PATH(c->white, { 13, y }, { 13, y + 14 }); PATH(c->white, { 0, y + 13 }, { 14, y + 13 });
    PATH(c->dark, { 1, y + 11 }, { 1, y + 1 }, { 12, y + 1 }); PATH(c->pale, { 12, y + 1 }, { 12, y + 12 }, { 0, y + 12 });
    bitmap_fill_clipped(to, (Rect){ 2, y + 2, 12, y + 12 }, grey ? c->face : c->white);
    if (ticked) for (int i = 0; i < 7; i++) shape_line(to, 3 + i, y + tick[i], 3 + i, y + tick[i] + 3, c->black);
}
