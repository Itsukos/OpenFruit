/* Every pixel is divided into 16 lines of 16 steps. For each line we note where the outline crosses it. What is between the crossings is inside. */
#include "polygon.h"
enum { FINE = 16, SHIFT = 4 };
typedef struct { int x, direction, next; } Crossing;                         /* next: the number of the next one on this line, sorted by x. 0 ends it, so the first is never used */
typedef struct { Crossing *all; int used, room, *line, top, bottom, left, right; } Outline;

Point point_at(double x, double y) {
    double v[2] = { x * 65536, y * 65536 }; int r[2];
    for (int i = 0; i < 2; i++) { int whole = (int)v[i]; double rest = v[i] - whole; r[i] = rest > .5 || (rest == .5 && whole & 1) ? whole + 1 : rest < -.5 || (rest == -.5 && whole & 1) ? whole - 1 : whole; }
    return (Point){ r[0], r[1] };
}
static int fine(int v) { return (v + 0x7FF) >> 12; }
static int within(int v, int low, int high) { return v < low ? low : v > high ? high : v; }
static void cross(Outline *o, int x, int y, int direction) {
    if (y < o->top || y > o->bottom || o->used == o->room) return;
    x = within(x, o->left, o->right); int *at = &o->line[y - o->top]; while (*at && o->all[*at].x < x) at = &o->all[*at].next;
    o->all[o->used] = (Crossing){ x, direction, *at }; *at = o->used++;
}
/* The last line, y2, is left to the next edge. */
static int edge(Outline *o, int x, int y, int x2, int y2) {
    int across = x2 > x ? x2 - x : x - x2, down = y2 > y ? y2 - y : y - y2, step = x2 > x ? 1 : -1, direction = y2 > y ? 1 : -1, error = down ? across % down >> 1 : 0;
    for (int i = 0; i < down; i++) {
        cross(o, x, y, direction); y += direction; error += across;
        for (int part = 0; part < 3 && error > down; part++) { int n = part < 2 ? 1 : (error + down - 1) / down; x += step * n; error -= down * n; }
    }
    return direction;
}
static void outline(Outline *o, const Point *p, int count) {
    if (count < 3) return;
    int x = fine(p[0].x), y = fine(p[0].y), last = 0; for (int i = count; --i > 0 && !last;) { int from = fine(p[i].y); last = (y > from) - (y < from); }
    for (int i = 1; i <= count; i++) {
        int x2 = fine(p[i % count].x), y2 = fine(p[i % count].y);
        if (y2 != y) { int direction = y2 > y ? 1 : -1; if (direction != last) { cross(o, x, y, -direction); last = direction; } edge(o, x, y, x2, y2); }      /* a corner where the outline turns back */
        x = x2; y = y2;
    }
}
/* Calls 'paint' for every row of pixels with how much of each is covered, 0 to 255. */
typedef struct { Bitmap *to; uint32_t colour, *row; int mode; } Paint;
static void rows(const Bitmap *to, const Point *points, const int *count, int shapes, void (*paint)(const Paint *, int x, int y, int n, const int *covered), Paint *how) {
    int top = 0x7FFFFFFF, bottom = -top, length = 0, total = 0;
    for (int s = 0; s < shapes; s++) { const Point *p = points + total; total += count[s]; if (count[s] > 2) for (int i = 0; i < count[s]; i++) { int y = fine(p[i].y); if (y < top) top = y; if (y > bottom) bottom = y; } }
    int low = to->clip.top * FINE, high = to->clip.bottom * FINE - 1; if (total < 3 || to->clip.right <= to->clip.left) return;
    top = within(top, low, high); bottom = within(bottom, low, high); if (bottom <= top) return;
    int lines = bottom - top + 1, p = 0;
    for (int i = 0, s = 0, first = 0; s < shapes; first += count[s++]) for (i = 0; i < count[s]; i++) { int d = fine(points[first + i].y) - fine(points[first + (i + 1) % count[s]].y); length += within(d < 0 ? -d : d, 0, 1 << 20) + 2; }
    uint32_t bytes = (uint32_t)(length + 1) * (uint32_t)sizeof(Crossing), line_bytes = (uint32_t)lines * 4; int width = to->clip.right - to->clip.left + 2; char *memory = draw_memory(bytes + line_bytes + (uint32_t)width * 8); if (!memory) return;
    Outline o = { (Crossing *)memory, 1, length + 1, (int *)(memory + bytes), top, bottom, to->clip.left * FINE, to->clip.right * FINE - 1 }; int *covered = o.line + lines; how->row = (uint32_t *)(covered + width);
    for (int i = 0; i < lines; i++) o.line[i] = 0;
    for (int s = 0; s < shapes; p += count[s++]) outline(&o, points + p, count[s]);
    for (int y = top >> SHIFT; y <= bottom >> SHIFT; y++) {
        int first = o.right, last = -1; for (int i = 0; i < width; i++) covered[i] = 0;
        for (int l = y * FINE; l < y * FINE + FINE; l++) if (l >= top && l <= bottom) for (int c = o.line[l - top], inside = 0; c; c = o.all[c].next) {
            int before = inside, x = o.all[c].x, at = (x >> SHIFT) - to->clip.left, part = x & (FINE - 1), sign = 0; inside += o.all[c].direction;
            if (!before) sign = 1; else if (!inside) sign = -1;
            if (x < first) first = x; if (x > last) last = x;
            covered[at] += sign * (FINE - 1 - part); covered[at + 1] += sign * part;
        }
        if (last < first) continue;
        first >>= SHIFT; int n = (last >> SHIFT) - first + 1; if (n > to->clip.right - first) n = to->clip.right - first;
        for (int i = 0, sum = 0, *c = covered + first - to->clip.left; i < n; i++) { sum += c[i]; c[i] = sum * 273 >> 8 & 255; }
        paint(how, first, y, n, covered + first - to->clip.left);
    }
    draw_free(memory);
}
static void mix_row(const Paint *p, int x, int y, int n, const int *covered) {
    for (int i = 0; i < n; i++) p->row[i] = (uint32_t)covered[i] << 24 | (p->colour & 0xFFFFFF);
    row_mix_faded(p->mode, p->row, &p->to->pixels[y * p->to->width + x], n, p->colour >> 24);
}
static void set_row(const Paint *p, int x, int y, int n, const int *covered) { uint32_t *to = &p->to->pixels[y * p->to->width + x]; for (int i = 0; i < n; i++) if (covered[i] > 3) to[i] = p->colour; }
void polygon_fill(Bitmap *to, const Point *points, const int *count, int shapes, int mode, uint32_t colour) { Paint p = { to, colour, 0, mode }; rows(to, points, count, shapes, mix_row, &p); }
void polygon_replace(Bitmap *to, const Point *points, int count, uint32_t colour) { Paint p = { to, colour, 0, 0 }; rows(to, points, &count, 1, set_row, &p); }
