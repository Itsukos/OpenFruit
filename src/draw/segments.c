#include "segments.h"
#define DEGREE (3.14159265358979323846 / 180)
typedef struct { const Segments *s; Point points[6]; int count, still; double lean, c, d, x, y; } Shape;         /* still: not turned at all, not even rounded. Only the blocks have this */

/* The digit leans over, then turns around the middle of the picture. */
static Point turned(const Shape *a, double px, double py) {
    if (a->still || (px == a->x && py == a->y)) return point_at((float)px, (float)py);
    double x = (float)(px - a->x), y = (float)(py - a->y), length = __builtin_sqrt(x * x + y * y), k = (float)length / length;      /* all distances are rounded, as in MFME: a dot exactly between two pixels depends on it */
    return point_at((float)(a->x + (x * a->c - y * a->d) * k), (float)(a->y + (y * a->c + x * a->d) * k));
}
static Shape start(const Segments *s) { return (Shape){ .s = s, .lean = draw_sine(s->slope * DEGREE) / draw_cosine(s->slope * DEGREE), .c = draw_cosine(s->angle * DEGREE), .d = draw_sine(s->angle * DEGREE), .x = s->width / 2.f, .y = s->height / 2.f }; }
static void add(Shape *a, double x, double y) { a->points[a->count++] = turned(a, (float)(x + (float)((a->s->digit[3] - (float)y) * a->lean) + a->s->shift), (float)y); }

void segments_measure(Segments *s) {
    double w = s->width, h = s->height, a = (s->angle < 0 ? -s->angle : s->angle) * DEGREE, size = w / (w * draw_cosine(a) + h * draw_sine(a)), x = (float)(w * size), y = (float)(h * size), in = s->border_x / 2.f, down = s->border_y / 2.f;
    float *f = s->frame; f[0] = (float)((w - x) / 2); f[1] = (float)((h - y) / 2); f[2] = (float)((w + x) / 2); f[3] = (float)((h + y) / 2);
    s->digit[0] = (float)(f[0] + s->move + in); s->digit[1] = (float)(f[1] + down); s->digit[2] = (float)(f[2] + s->move - in); s->digit[3] = (float)(f[3] - down);
}

/* Upright segments along the side. 'x' is the outer edge, 'in' points to the middle of the digit. 'outer' is the end at the corner of the digit, 'inner' the end at the middle line, 'to' points from outer to inner. */
typedef struct { double thick, half, space, cut, cut_half, point; } Sizes;
static void side(Shape *a, const Sizes *z, double x, int in, double outer, double inner, int to, int inner_first) {
    double p[6][2]; int n;
    if (a->s->style == ENDS_SQUARE && !a->s->sixteen) {
        double e = outer + to * z->cut_half, m = inner - to * z->space; n = 4;
        p[0][0] = x; p[0][1] = m; p[1][0] = x + in * z->thick; p[1][1] = m; p[2][0] = x + in * z->thick; p[2][1] = e; p[3][0] = x; p[3][1] = e;
    } else {
        double m = inner - to * z->space, e = outer + to * z->space; n = 6;
        p[0][0] = x; p[0][1] = m - to * z->point; p[1][0] = x + in * z->half; p[1][1] = m; p[2][0] = x + in * z->thick; p[2][1] = m - to * z->half;
        p[3][0] = x + in * z->thick; p[3][1] = e + to * z->thick; p[4][0] = x + in * z->cut_half; p[4][1] = e + to * z->cut_half; p[5][0] = x; p[5][1] = e + to * z->cut;
    }
    for (int i = 0; i < n; i++) { int k = inner_first ? i : n - 1 - i; add(a, p[k][0], p[k][1]); }
}
/* Level segments, given from left to right. The corners of the digit are cut off, the ends in the middle are points. */
static void level(Shape *a, const Sizes *z, double y, int in, double left, double right, int corners) {
    double l = left + z->space, r = right - z->space, t = z->thick;
    if (a->s->style == ENDS_SQUARE && !a->s->sixteen) { add(a, l + t, y); add(a, l + t, y + in * t); add(a, r - t, y + in * t); add(a, r - t, y); return; }
    double p[6][2] = { { l + (corners & 1 ? z->cut : z->point), y }, { l + (corners & 1 ? z->cut_half : 0), y + in * (corners & 1 ? z->cut_half : z->half) }, { l + (corners & 1 ? t : z->half), y + in * t },
        { r - (corners & 2 ? t : z->half), y + in * t }, { r - (corners & 2 ? z->cut_half : 0), y + in * (corners & 2 ? z->cut_half : z->half) }, { r - (corners & 2 ? z->cut : z->point), y } };
    int bottom = a->s->sixteen && in < 0, way = bottom && corners == 2 ? -1 : 1; for (int i = 0; i < 6; i++) { int k = (2 * bottom + way * i + 6) % 6; add(a, p[k][0], p[k][1]); }
}
static void bar(Shape *a, const Sizes *z, double left, double right, double y, double tip_left, double tip_right) { add(a, tip_left, y); add(a, left, y - z->half); add(a, right, y - z->half); add(a, tip_right, y); add(a, right, y + z->half); add(a, left, y + z->half); }
/* From a corner of a quarter of the digit to the middle. */
static void slanted(Shape *a, const Sizes *z, double x, int in, double y, int down, double middle_x, double middle_y, int first, int way) {
    double t = z->thick, h = z->half, s = z->space, l = x + in * (t + s), k = y + down * (t + s), r = middle_x - in * (h + s), b = middle_y - down * (h + s);
    double p[6][2] = { { l, k }, { l + in * h, k }, { r, middle_y - down * (2 * t + s) }, { r, b }, { middle_x - in * (t + s), b }, { l, k + down * (t + h) } };
    for (int i = 0; i < 6; i++) { int q = (first + way * i + 6) % 6; add(a, p[q][0], p[q][1]); }
}
static int shape(Shape *a, int n) {                                          /* 0 for the dot */
    const Segments *s = a->s; double L = s->digit[0], T = s->digit[1], R = s->digit[2], B = s->digit[3], y = (float)((T + B) / 2), x = (float)((L + R) * s->middle / 100), t = s->thickness;
    Sizes z = { t, t / 2, s->space / 2.f, (float)(t * s->corner / 100), (float)(t * s->corner / 100) / 2, s->style == ENDS_POINTED ? t / 2 : 0 }; double h = z.half, e = z.space; a->count = 0;
    if (!s->sixteen) switch (n) {
        case 0: level(a, &z, T, 1, L, R, 3); return 1;
        case 1: side(a, &z, R, -1, T, y, 1, 1); return 1;
        case 2: side(a, &z, R, -1, B, y, -1, 0); return 1;
        case 3: level(a, &z, B, -1, L, R, 3); return 1;
        case 4: side(a, &z, L, 1, B, y, -1, 1); return 1;
        case 5: side(a, &z, L, 1, T, y, 1, 0); return 1;
        case 6:
            if (s->style == ENDS_SQUARE) { add(a, L + e + t, y - h); add(a, R - e - t, y - h); add(a, R - e - t, y + h); add(a, L + e + t, y + h); } else bar(a, &z, L + e + t, R - e - t, y, L + e + h, R - e - h);
            return 1;
        default: return 0;
    }
    switch (n) {
    case 0: level(a, &z, T, 1, L, x, 1); return 1;
    case 1: level(a, &z, T, 1, x, R, 2); return 1;
    case 2: side(a, &z, R, -1, T, y, 1, 1); return 1;
    case 3: side(a, &z, R, -1, B, y, -1, 0); return 1;
    case 4: level(a, &z, B, -1, x, R, 2); return 1;
    case 5: level(a, &z, B, -1, L, x, 1); return 1;
    case 6: side(a, &z, L, 1, B, y, -1, 1); return 1;
    case 7: side(a, &z, L, 1, T, y, 1, 0); return 1;
    case 8: bar(a, &z, L + t + e, x - h - e, y, L + h + e, x - e); return 1;
    case 9: bar(a, &z, x + h + e, R - t - e, y, x + e, R - h - e); return 1;
    case 10: slanted(a, &z, L, 1, T, 1, x, y, 0, 1); return 1;
    case 11: add(a, x, T + h + e); add(a, x + h, T + t + e); add(a, x + h, y - h - e); add(a, x, y - e); add(a, x - h, y - h - e); add(a, x - h, T + t + e); return 1;
    case 12: slanted(a, &z, R, -1, T, 1, x, y, 1, -1); return 1;
    case 13: slanted(a, &z, R, -1, B, -1, x, y, 3, 1); return 1;
    case 14: add(a, x, y + e); add(a, x + h, y + h + e); add(a, x + h, B - t - e); add(a, x, B - h - e); add(a, x - h, B - t - e); add(a, x - h, y + h + e); return 1;
    case 15: slanted(a, &z, L, 1, B, -1, x, y, 0, -1); return 1;
    default: return 0;
    }
}
static void dot_at(const Shape *a, Bitmap *to, uint32_t colour) {
    const Segments *s = a->s; double r = s->thickness / 2.f, beside = r + (s->dot_apart ? s->thickness / 4.f : 0);
    Point p = turned(a, (float)((s->dot_left ? s->digit[0] - beside : s->digit[2] + beside) + s->shift), s->digit[3] - r); soft_dot(to, colour, 1, (float)r, (float)p.x / 65536, (float)p.y / 65536);
}
void segments_pictures(const Segments *s, Bitmap *off, Bitmap *strip) {
    int w = s->width, h = s->height, dot = s->sixteen ? 16 : 7; Rect all = { 0, 0, w, h }; if (w <= 0 || h <= 0) return;
    uint32_t *memory = draw_memory((uint32_t)(w * h) * 8); if (!memory) return;
    Shape a = start(s);
    Bitmap lit = { memory, w, h, all }, dark = { memory + w * h, w, h, all }; const DrawStyle blend = { DRAW_MIX, MIX_BLEND, 255, 0, 0, 0 };
    bitmap_fill(off, bitmap_all(off), s->angle ? s->background & 0xFFFFFF : s->background); bitmap_fill(strip, bitmap_all(strip), 0); bitmap_fill(&dark, all, s->background & 0xFFFFFF);
    if (s->angle) { const float *f = s->frame; Point p[4] = { turned(&a, f[0], f[1]), turned(&a, f[2], f[1]), turned(&a, f[2], f[3]), turned(&a, f[0], f[3]) }; int n = 4; polygon_fill(off, p, &n, 1, MIX_BLEND, s->background); }
    for (int i = 0; i <= dot; i++) {
        bitmap_fill(&lit, all, s->background);
        if (shape(&a, i)) { polygon_fill(&lit, a.points, &a.count, 1, MIX_BLEND, s->on); polygon_fill(&dark, a.points, &a.count, 1, MIX_BLEND, s->off); }
        else { dot_at(&a, &lit, s->on); dot_at(&a, &dark, s->off); }
        bitmap_cut_background(&lit); bitmap_cut_background(&dark); bitmap_put(strip, i * w, 0, strip->clip, &lit, all, &blend);
    }
    bitmap_put(off, 0, 0, off->clip, &dark, all, &blend); draw_free(memory);
}
void segments_draw(Bitmap *to, const Picture *strip, uint32_t lit, const uint8_t *brightness, int same) {
    int w = strip->bitmap.width / SEGMENT_PICTURES, h = strip->bitmap.height; Picture p = *strip; if (!lit || w <= 0 || h <= 0) return;
    if (same) {
        uint32_t *memory = draw_memory((uint32_t)(w * h) * 4); if (!memory) return;
        Picture digit = { { memory, w, h, { 0, 0, w, h } }, strip->style }; bitmap_fill(&digit.bitmap, digit.bitmap.clip, 0); p.style.opacity = 255;
        for (int i = 0; i < SEGMENT_PICTURES; i++) if (lit >> i & 1) picture_put_part(&digit.bitmap, 0, 0, &p, (Rect){ i * w, 0, i * w + w, h });
        digit.style.opacity = brightness[0]; picture_put(to, 0, 0, &digit); draw_free(memory);
    } else for (int i = 0; i < SEGMENT_PICTURES; i++) if (lit >> i & 1) { p.style.opacity = brightness[i]; picture_put_part(to, 0, 0, &p, (Rect){ i * w, 0, i * w + w, h }); }
}
/* Which segments make a letter: bit 0 and 1 on top, then around the digit to the upper left (7), 8 and 9 in the middle, 10 to 15 inside, clockwise from the upper left. The first 32 are parts of letters. */
static const uint16_t letters[128] = {
    0x0000, 0x0002, 0x0080, 0x0400, 0x0800, 0x1000, 0x0004, 0x0100, 0x0200, 0x0040, 0x8000, 0x4000, 0x2000, 0x0008, 0x0020, 0x0010,
    0x0003, 0x0006, 0x000C, 0x0018, 0x0030, 0x0060, 0x00C0, 0x0081, 0x0180, 0x0204, 0x0140, 0x0208, 0x2400, 0x4800, 0x9000, 0x0300,
    0x0000, 0x2800, 0x1800, 0x4BFF, 0x4BBB, 0x9011, 0x3573, 0x1002, 0x00E1, 0x001E, 0xFF00, 0x4B00, 0x2010, 0x0300, 0x4160, 0x9000,
    0x90FF, 0x000C, 0x0377, 0x033F, 0x038C, 0x03BB, 0x03FB, 0x000F, 0x03FF, 0x038F, 0x0012, 0x001A, 0x3000, 0x0330, 0x8400, 0x0347,
    0x12F7, 0x03CF, 0x4A3F, 0x00F3, 0x483F, 0x03F3, 0x03C3, 0x02FB, 0x03CC, 0x4833, 0x4823, 0x31C0, 0x00F0, 0x14CC, 0x24CC, 0x00FF,
    0x03C7, 0x20FF, 0x23C7, 0x03BB, 0x4803, 0x00FC, 0x90C0, 0xA0CC, 0xB400, 0x5400, 0x9033, 0x00F3, 0x2400, 0x003F, 0x0480, 0x0030,
    0x0401, 0x4971, 0x41E0, 0x00E1, 0x4970, 0x09E1, 0x01C1, 0x49A1, 0x41C0, 0x4800, 0x4820, 0x31C0, 0x00E0, 0x14CC, 0x48C1, 0x48E1,
    0x09C1, 0x4991, 0x00C1, 0x41A1, 0x01E0, 0x48E0, 0x88C0, 0xA0CC, 0xB400, 0x49A0, 0x8821, 0x01F1, 0x4800, 0x4921, 0x1C00, 0xA030 };
uint32_t segments_letter(int letter) { return letters[letter & 127]; }

Rect block_middle(const SegmentBlock *b, int *size) {
    int w = b->look.width, h = b->look.height; double x = w / 2.f, y = h / 2.f; int s = (int)((__builtin_sqrt(x * x + y * y) + 5) * 2), left = s / 2 - w / 2, top = s / 2 - h / 2; *size = s; return (Rect){ left, top, left + w, top + h };
}
static Segments one(const SegmentBlock *b, int n) {
    Segments s = b->look; int left = (int)((b->gap_x + b->digit_width) * (n % b->across) + b->inside.left), top = (int)((b->gap_y + b->digit_height) * (n / b->across) + b->inside.top), right = (int)(left + b->digit_width), bottom = (int)(top + b->digit_height);
    float x = (float)((float)((100 - b->narrow) * b->digit_width / 100) / 2.), y = (float)((float)((100 - b->low) * b->digit_height / 100) / 2.); s.digit[0] = left + x; s.digit[1] = top + y; s.digit[2] = right - x; s.digit[3] = bottom - y; return s;
}
Rect block_place(const SegmentBlock *b, int digit, Rect clip) {
    Segments s = one(b, digit); Shape a = start(&s); a.still = !s.angle; double dot = s.thickness, l = s.digit[0] - (s.dot_left ? dot : 0), r = s.digit[2] + (s.dot_left ? 0 : dot);
    add(&a, l, s.digit[1]); add(&a, r, s.digit[1]); add(&a, r, s.digit[3]); add(&a, l, s.digit[3]); Point low = a.points[0], high = low;
    for (int i = 1; i < 4; i++) { Point p = a.points[i]; if (p.x < low.x) low.x = p.x; if (p.y < low.y) low.y = p.y; if (p.x > high.x) high.x = p.x; if (p.y > high.y) high.y = p.y; }
    return rect_overlap((Rect){ low.x >> 16, low.y >> 16, (high.x + 0xFFFF) >> 16, (high.y + 0xFFFF) >> 16 }, clip);
}
void block_background(Bitmap *to, const SegmentBlock *b, const uint8_t *shown) {
    enum { MOST = 64 }; Point p[4 * MOST]; int count[MOST], n = 0; Shape a = start(&b->look); a.still = !b->look.angle; float w = (float)b->digit_width, h = (float)b->digit_height;
    for (int row = 0; row < b->down; row++) for (int i = 0; i < b->across && n < MOST; i++) if (shown[row * b->across + i]) {
        int last = i; if (!b->gap_x) while (last + 1 < b->across && shown[row * b->across + last + 1]) last++;      /* neighbours become one shape */
        double left = (float)(b->inside.left + (double)i * (b->gap_x + w)), right = (float)(b->inside.left + (double)w + (double)last * (b->gap_x + w)), top = (float)(b->inside.top + (double)row * (b->gap_y + h)), bottom = (float)(b->inside.top + (double)h + (double)row * (b->gap_y + h));
        Point *q = p + 4 * n; q[0] = turned(&a, left, bottom); q[1] = turned(&a, left, top); q[2] = turned(&a, right, top); q[3] = turned(&a, right, bottom); count[n++] = 4; i = last;
    }
    if (n) polygon_fill(to, p, count, n, b->mode, b->look.background);
}
void block_digit(Bitmap *to, const SegmentBlock *b, int digit, uint32_t lit, uint32_t before, int dot) {
    Segments s = one(b, digit); Shape a = start(&s); a.still = !s.angle;
    for (int i = 0; i < (s.sixteen ? 16 : 7); i++) if ((lit ^ before) >> i & 1 && shape(&a, i)) { polygon_replace(to, a.points, a.count, s.background); polygon_fill(to, a.points, &a.count, 1, b->mode, lit >> i & 1 ? s.on : s.off); }
    dot_at(&a, to, s.background); dot_at(&a, to, dot ? s.on : s.off);
}
