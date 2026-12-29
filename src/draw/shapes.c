#include "shapes.h"
static int lower(int a, int b) { return a < b ? a : b; }
static int higher(int a, int b) { return a > b ? a : b; }
static Rect ordered(Rect r) { return (Rect){ lower(r.left, r.right), lower(r.top, r.bottom), higher(r.left, r.right), higher(r.top, r.bottom) }; }
void shape_box(Bitmap *to, Rect r, uint32_t fill) { r = ordered(r); if (r.left < r.right && r.top < r.bottom) bitmap_fill_clipped(to, r, fill); }
static void square(Bitmap *to, int x, int y, int x2, int y2, uint32_t c) { bitmap_line(to, x, y, x2, y, c, 0); bitmap_line(to, x2, y, x2, y2, c, 0); bitmap_line(to, x2, y2, x, y2, c, 0); bitmap_line(to, x, y2, x, y, c, 0); }        /* also inside out, for very small lights */
enum { MOST_UNITS = 6 };
int light_unit(int width) { return higher(1, lower(width / 17, MOST_UNITS)); }
void light_draw(Bitmap *to, const LightLook *look, int pen, uint32_t empty, uint32_t fill) {
    const uint32_t black = 0xFF000000, dark = 0xFF808080, pale = 0xFFC0C0C0, white = 0xFFFFFFFF; int w = to->width, h = to->height, u = light_unit(w); Rect all = { 0, 0, w, h };
    bitmap_fill(to, bitmap_all(to), empty);
    if (look->shape == LIGHT_ROUND) {
        SHAPE(to, SHAPE_ELLIPSE, pen, look->no_line ? fill : black, fill, 0, 0, w, h); if (look->no_shine) return;
        int a = 4 * u, right = w - a, bottom = h - a; pen = higher(1, u / 2);
        SHAPE(to, SHAPE_ARC, pen, dark, 0, a, a, right, bottom, w - 4 * u, h - 2 * u, w - 4 * u, h - 9 * u); SHAPE(to, SHAPE_ARC, pen, white, 0, a, a, right, bottom, 8 * u, 0, 7 * u, 9 * u); SHAPE(to, SHAPE_ARC, pen, pale, 0, a, a, right, bottom, 8 * u, 0, 7 * u, 8 * u);
    } else if (look->shape == LIGHT_KEY) {
        shape_box(to, all, fill); square(to, u - 1, u - 1, w - 1, h - 1, black);
        if (!look->no_line) {
            int in = 2 * u - 1, right = w - u - 1, bottom = h - u - 1; square(to, 3 * u - 1, 3 * u - 1, w - 1 - 2 * u, h - 1 - 2 * u, black);
            bitmap_line(to, in, bottom, in, in, pale, 0); bitmap_line(to, in, in, w - 2 * u + 1, in, pale, 0); bitmap_line(to, right, 3 * u - 1, right, bottom, dark, 0); bitmap_line(to, right, bottom, in, bottom, dark, 0);
        }
        shape_box(to, (Rect){ w - 6 * u, h - 5 * u, w - 4 * u, h - 4 * u }, dark); shape_box(to, (Rect){ w - 9 * u, h - 5 * u, w - 7 * u, h - 4 * u }, dark);
        shape_box(to, (Rect){ 4 * u, 4 * u, 6 * u, 5 * u }, white); shape_box(to, (Rect){ 7 * u, 4 * u, 9 * u, 5 * u }, pale);
    } else if (look->shape == LIGHT_FRAME) { shape_box(to, all, look->no_line ? fill : black); shape_box(to, (Rect){ u, u, w - u, h - u }, fill); }
}

void frame_draw(Bitmap *to, int kind, uint32_t empty, uint32_t first, uint32_t second) {
    int right = to->width - 1, bottom = to->height - 1; bitmap_fill(to, bitmap_all(to), empty);
    switch (kind) {                                                          /* the last pixel of a line is left out */
    case FRAME_BOX: bitmap_line(to, 0, bottom, 0, 0, first, 0); bitmap_line(to, 0, 0, right, 0, first, 0); bitmap_line(to, right, 0, right, bottom, second, 0); bitmap_line(to, right, bottom, 0, bottom, second, 0); break;
    case FRAME_GROOVE: square(to, 1, 1, right, bottom, second); square(to, 0, 0, right - 1, bottom - 1, first); break;
    case FRAME_TOP: case FRAME_BOTTOM: { int y = kind == FRAME_TOP ? 0 : bottom - 1; bitmap_line(to, 0, y, right, y, first, 0); bitmap_line(to, 0, y + 1, right, y + 1, second, 0); break; }
    case FRAME_LEFT: case FRAME_RIGHT: { int x = kind == FRAME_LEFT ? 0 : right - 1; bitmap_line(to, x, 0, x, bottom, first, 0); bitmap_line(to, x + 1, 0, x + 1, bottom, second, 0); break; }
    }
}
