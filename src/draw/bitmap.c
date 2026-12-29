/* Drawing on pictures in memory. Same results as the version of Graphics32 inside MFME 20.1, except where a comment says otherwise. */
#include "bitmap.h"

static inline int least(int a, int b) { return a < b ? a : b; }
static inline int most(int a, int b) { return a > b ? a : b; }
static inline int size(int v) { return v < 0 ? -v : v; }
static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
static inline uint32_t *at(const Bitmap *b, int x, int y) { return b->pixels + (intptr_t)y * b->width + x; }

int rect_empty(const Rect *r) { return r->right <= r->left || r->bottom <= r->top; }
Rect rect_overlap(Rect a, Rect b) {
    Rect r = { most(a.left, b.left), most(a.top, b.top), least(a.right, b.right), least(a.bottom, b.bottom) };
    if (rect_empty(&r)) r = (Rect){ 0, 0, 0, 0 };
    return r;
}
static Rect bounds(const Bitmap *b) { return (Rect){ 0, 0, b->width, b->height }; }
static Rect moved(Rect r, int dx, int dy) { return (Rect){ r.left + dx, r.top + dy, r.right + dx, r.bottom + dy }; }

void bitmap_set_alpha(Bitmap *b, uint8_t alpha) {
    int count = b->width * b->height;
    for (int i = 0; i < count; i++) b->pixels[i] = (b->pixels[i] & 0xFFFFFF) | (uint32_t)alpha << 24;
}
void bitmap_fill(Bitmap *b, Rect r, uint32_t colour) { for (int y = r.top; y < r.bottom; y++) row_fill(at(b, r.left, y), r.right - r.left, colour); }

static int outside(const Bitmap *b, Rect r) {
    return rect_empty(&r) || r.left >= b->clip.right || r.top >= b->clip.bottom || r.right <= b->clip.left || r.bottom <= b->clip.top;
}
int bitmap_fill_clipped(Bitmap *b, Rect r, uint32_t colour) {
    if (outside(b, r)) return 0;
    bitmap_fill(b, (Rect){ most(r.left, b->clip.left), most(r.top, b->clip.top), least(r.right, b->clip.right), least(r.bottom, b->clip.bottom) }, colour);
    return 1;
}
void bitmap_horizontal(Bitmap *b, int x1, int y, int x2, uint32_t colour) {
    if (y < b->clip.top || y >= b->clip.bottom) return;
    if (x1 > x2) swap(&x1, &x2);
    x1 = most(x1, b->clip.left); x2 = least(x2, b->clip.right - 1);
    if (x1 <= x2) row_fill(at(b, x1, y), x2 - x1 + 1, colour);
}
void bitmap_vertical(Bitmap *b, int x, int y1, int y2, uint32_t colour) {
    if (x < b->clip.left || x >= b->clip.right) return;
    if (y1 > y2) swap(&y1, &y2);
    y1 = most(y1, b->clip.top); y2 = least(y2, b->clip.bottom - 1);
    for (int y = y1; y <= y2; y++) *at(b, x, y) = colour;
}
static void clipped_pixel(Bitmap *b, int x, int y, uint32_t colour) {
    if (x >= b->clip.left && x < b->clip.right && y >= b->clip.top && y < b->clip.bottom) *at(b, x, y) = colour;
}
int bitmap_frame(Bitmap *b, Rect r, uint32_t colour) {
    if (outside(b, r)) return 0;
    int right = r.right - 1, bottom = r.bottom - 1;
    bitmap_horizontal(b, r.left, r.top, right, colour);
    if (r.top < bottom) bitmap_horizontal(b, r.left, bottom, right, colour);
    if (r.top + 1 < bottom) {
        bitmap_vertical(b, r.left, r.top + 1, bottom - 1, colour);
        if (r.left < right) bitmap_vertical(b, right, r.top + 1, bottom - 1, colour);
    }
    return 1;
}

/* Bresenham's line. Clipping calculates where the line enters, so the visible part has exactly the pixels of the full line.
   Works in coordinates where the line goes right and down and is wider than high; 'xy' and the signs undo that at the end. */
int bitmap_line(Bitmap *b, int x1, int y1, int x2, int y2, uint32_t colour, int last_pixel) {
    int dx = x2 - x1, dy = y2 - y1, sx = 1, sy = 1, left = b->clip.left, right = b->clip.right - 1, top = b->clip.top, bottom = b->clip.bottom - 1;
    if (!dx || !dy) {
        if (!dx) { if (dy > 0) bitmap_vertical(b, x1, y1, y2 - 1, colour); else if (dy < 0) bitmap_vertical(b, x1, y2 + 1, y1, colour); }
        else if (dx > 0) bitmap_horizontal(b, x1, y1, x2 - 1, colour); else bitmap_horizontal(b, x2 + 1, y1, x1, colour);
        if (last_pixel) clipped_pixel(b, x2, y2, colour);
        return 1;
    }
    if (dx > 0) { if (x1 > right || x2 < left) return 0; }
    else {
        if (x2 > right || x1 < left) return 0;
        sx = -1; x1 = -x1; x2 = -x2; dx = -dx; left = -left; right = -right; swap(&left, &right);
    }
    if (dy > 0) { if (y1 > bottom || y2 < top) return 0; }
    else {
        if (y2 > bottom || y1 < top) return 0;
        sy = -1; y1 = -y1; y2 = -y2; dy = -dy; top = -top; bottom = -bottom; swap(&top, &bottom);
    }
    if (!last_pixel) { if (dy < dx) { dx--; x2--; } else { dy--; y2--; } }
    if (!dx || !dy) return 0;                                                /* a line of 1 by 1 without its last pixel */
    int steep = dy > dx;
    if (steep) { swap(&x1, &y1); swap(&x2, &y2); swap(&dx, &dy); swap(&left, &top); swap(&right, &bottom); swap(&sx, &sy); }
    int dx2 = dx * 2, dy2 = dy * 2, error = dy2 - dx, x = x1, y = y1, end = x2, found = 0;
    if (y1 < top) {
        int t = (top - y1) * dx2 - dx, rest = t % dy2;
        x = x1 + t / dy2;
        if (x > right) return 0;
        if (x + 1 >= left) {
            y = top; error -= rest + dx; found = 1;
            if (rest > 0) { x++; error += dy2; }
        }
    }
    if (!found && x1 < left) {
        int t = (left - x1) * dy2, rest = t % dx2;
        y += t / dx2;
        if (y > bottom || (y == bottom && rest >= dx)) return 0;
        x = left; error += rest;
        if (rest >= dx) { y++; error -= dx2; }
    }
    if (y2 > bottom) {
        int t = (bottom - y1) * dx2 + dx;
        end = x1 + t / dy2;
        if (t % dy2 == 0) end--;
    }
    end = least(end, right) + 1;
    if (sy < 0) y = -y;
    if (sx < 0) { x = -x; end = -end; }
    intptr_t along = steep ? (intptr_t)b->width * sx : sx, across = steep ? sy : (intptr_t)b->width * sy;
    uint32_t *p = steep ? at(b, y, x) : at(b, x, y);
    for (; x != end; x += sx) {
        *p = colour; p += along;
        if (error < 0) error += dy2; else { p += across; error += dy2 - dx2; }
    }
    return 1;
}

/* Moves the whole picture. What moves out on one side is lost, or with fill off, stays behind on the other side. */
int bitmap_roll(Bitmap *b, int dx, int dy, int fill, uint32_t colour) {
    if (!dx && !dy) return 0;
    if (size(dx) >= b->width || size(dy) >= b->height) { if (fill) bitmap_fill(b, bounds(b), colour); return fill; }
    int shift = b->width * dy + dx, count = b->width * b->height - size(shift);
    if (shift > 0) for (int i = count - 1; i >= 0; i--) b->pixels[i + shift] = b->pixels[i];
    else for (int i = 0; i < count; i++) b->pixels[i] = b->pixels[i - shift];
    if (fill) {
        Rect kept = rect_overlap(moved(bounds(b), dx, dy), bounds(b));
        if (kept.top > 0) bitmap_fill(b, (Rect){ 0, 0, b->width, kept.top }, colour);
        else if (kept.top == 0) bitmap_fill(b, (Rect){ 0, kept.bottom, b->width, b->height }, colour);
        if (kept.left > 0) bitmap_fill(b, (Rect){ 0, kept.top, kept.left, kept.bottom }, colour);
        else if (kept.left == 0) bitmap_fill(b, (Rect){ kept.right, kept.top, b->width, kept.bottom }, colour);
    }
    return 1;
}

/* ---- Putting one picture on another ---- */
static void put_row(const uint32_t *from, uint32_t *to, int count, const DrawStyle *s) {
    if (s->how == DRAW_COPY) for (int i = 0; i < count; i++) to[i] = from[i];
    else if (s->how == DRAW_CUSTOM) for (int i = 0; i < count; i++) s->custom(s->context, from[i], &to[i], s->opacity);
    else if (s->opacity == 255) row_mix(s->mix, from, to, count);
    else row_mix_faded(s->mix, from, to, count, s->opacity);
}
static inline void put_pixel(uint32_t from, uint32_t *to, const DrawStyle *s) {
    if (s->how == DRAW_COPY) *to = from;
    else if (s->how == DRAW_CUSTOM) s->custom(s->context, from, to, s->opacity);
    else pixel_mix_faded(s->mix, from, to, s->opacity);
}
static void copy_block(Bitmap *to, Rect clip, const Bitmap *from, int x, int y, const DrawStyle *s) {
    for (int row = clip.top; row < clip.bottom; row++, y++) put_row(at(from, x, y), at(to, clip.left, row), clip.right - clip.left, s);
}
static int nothing_to_see(const DrawStyle *s) { return s->how == DRAW_MIX && !s->opacity; }

void bitmap_put(Bitmap *to, int x, int y, Rect clip, const Bitmap *from, Rect part, const DrawStyle *style) {
    if (nothing_to_see(style)) return;
    int dx = x - part.left, dy = y - part.top;
    clip = rect_overlap(moved(rect_overlap(part, bounds(from)), dx, dy), rect_overlap(clip, bounds(to)));
    if (!rect_empty(&clip)) copy_block(to, clip, from, clip.left - dx, clip.top - dy, style);
}

/* Which pixel of the source belongs to a pixel of the destination: from + (n + half) * scale. Intermediate values fit a double exactly. */
static int whole(double v) { int i = (int)v; return i > v ? i - 1 : i; }              /* rounds down */
static int nearest(double v) { int i = whole(v); double rest = v - i; return rest > .5 || (rest == .5 && (i & 1)) ? i + 1 : i; }

static void scale_nearest(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, const DrawStyle *s) {
    int width = clip.right - clip.left, pw = place.right - place.left, ph = place.bottom - place.top, last = -1;
    DrawStyle solid = *s; if (s->opacity > 255) { solid.opacity = 255; s = &solid; }
    int *columns = draw_memory((uint32_t)width * 8); uint32_t *row = (uint32_t *)(columns + width);
    float sx = (float)((double)(part.right - part.left) / pw), sy = (float)((double)(part.bottom - part.top) / ph);
    /* MFME stops with an error if rounding ends up one pixel too far, so the limits only matter in that case. */
    for (int i = 0; i < width; i++) columns[i] = pw > 1 ? least((int)(part.left + (double)(i + clip.left - place.left) * sx), part.right - 1) : (part.left + part.right - 1) / 2;
    for (int y = clip.top; y < clip.bottom; y++) {
        int line = ph > 1 ? least((int)(part.top + (double)(y - place.top) * sy), part.bottom - 1) : (part.top + part.bottom - 1) / 2;
        if (line != last) { const uint32_t *p = at(from, 0, line); for (int i = 0; i < width; i++) row[i] = p[columns[i]]; last = line; }
        put_row(row, at(to, clip.left, y), width, s);
    }
    draw_free(columns);
}

/* Enlarging: between the four nearest pixels. */
typedef struct { int place, weight; } Tap;                                   /* one source pixel and its share, 0 to 256 */
static void linear_taps(Tap *t, int count, int skip, int from, int until, int limit, int length) {
    float scale = (float)((double)(until - from) / length);
    for (int i = 0; i < count; i++) {
        float v = (float)(from - .5 + (i + skip + .5) * scale);
        if (v < 0) v = 0; else if (v > (float)(limit - 1)) v = (float)(limit - 1);
        t[i].place = whole(v); t[i].weight = 256 - nearest((double)(v - (float)t[i].place) * 256);
    }
    for (int i = count - 1; i >= 0 && t[i].place == until - 1; i--) { t[i].place--; t[i].weight = 0; }
}
static inline uint32_t between(uint32_t a, uint32_t b, uint32_t weight) {     /* the share of a, not rounded */
    uint32_t rest = 256 - weight;
    return (((a & 0xFF00FF) * weight + (b & 0xFF00FF) * rest) >> 8 & 0xFF00FF) | (((a >> 8 & 0xFF00FF) * weight + (b >> 8 & 0xFF00FF) * rest) & 0xFF00FF00u);
}
static void scale_linear(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, const DrawStyle *s) {
    int width = clip.right - clip.left, height = clip.bottom - clip.top;
    Tap *across = draw_memory((uint32_t)(width + height) * sizeof(Tap)), *down = across + width;
    linear_taps(across, width, clip.left - place.left, part.left, part.right, from->width, place.right - place.left);
    linear_taps(down, height, clip.top - place.top, part.top, part.bottom, from->height, place.bottom - place.top);
    for (int y = 0; y < height; y++) {
        const uint32_t *line = at(from, 0, down[y].place); uint32_t *out = at(to, clip.left, clip.top + y);
        for (int x = 0; x < width; x++) {
            const uint32_t *p = line + across[x].place, *q = p + from->width; uint32_t w = (uint32_t)across[x].weight;
            put_pixel(between(between(p[0], p[1], w), between(q[0], q[1], w), (uint32_t)down[y].weight), &out[x], s);
        }
    }
    draw_free(across);
}

/* Shrinking: every destination pixel is the average of a block of whole source pixels. */
static uint32_t average(const uint32_t *p, int width, int height, int stride) {
    uint32_t sum[4] = { 0, 0, 0, 0 }, share = 0x1000000 / (uint32_t)(width * height), out = 0;
    for (int y = 0; y < height; y++, p += stride) for (int x = 0; x < width; x++) for (int c = 0; c < 4; c++) sum[c] += p[x] >> 8 * c & 255;
    for (int c = 0; c < 4; c++) out |= sum[c] * share >> 24 << 8 * c;
    return out;
}
static void shrink_fast(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, const DrawStyle *s) {
    float sx = (float)((double)(part.right - part.left) / (place.right - place.left)), sy = (float)((double)(part.bottom - part.top) / (place.bottom - place.top));
    uint32_t step_x = (uint32_t)(int)(sx * 65536.0), step_y = (uint32_t)(int)(sy * 65536.0);
    const uint32_t *line = at(from, part.left + (int)((double)(clip.left - place.left) * sx), part.top + (int)((double)(clip.top - place.top) * sy));
    int row = 0, next_row = (int)sy, width = clip.right - clip.left;
    for (int y = 0; y < clip.bottom - clip.top; y++) {
        int rows = next_row - row, column = 0, next = (int)sx; const uint32_t *p = line; uint32_t *out = at(to, clip.left, clip.top + y);
        row = next_row; next_row = (int)((uint32_t)(y + 2) * step_y >> 16);
        for (int x = 0; x < width; x++) {
            int columns = next - column; column = next; next = (int)((uint32_t)(x + 2) * step_x >> 16);
            put_pixel(average(p, columns, rows, from->width), &out[x], s); p += columns;
        }
        line += (intptr_t)rows * from->width;
    }
}

/* Any size, with a choice of filters. Rows first, then columns. */
double draw_sine(double x) {                                                    /* there is no maths library */
    const double PI = 3.14159265358979323846; int turns = nearest(x / PI); double r = x - turns * PI, term = r, sum = r;
    for (int n = 2; n < 24; n += 2) { term *= -r * r / (n * (n + 1)); sum += term; }
    return turns & 1 ? -sum : sum;
}
static float ripple(float x) { if (x == 0) return 1; x = (float)(3.14159265358979323846 * x); return (float)(draw_sine(x) / x); }
static const float reach[7] = { 1, 1, 1, 1, 2, 3, 2 };
static float filter(int kind, float x) {
    float a = x < 0 ? -x : x, a2 = a * a, a3 = a2 * a;
    switch (kind) {
    case SCALE_NEAREST: return x > -.5f && x <= .5f;
    case SCALE_COSINE: return a < 1 ? (float)((draw_sine(3.14159265358979323846 * (x + .5)) + 1) / 2) : 0;
    case SCALE_SPLINE:
        if (a < 1) return (float)(.5 * a2 * a - a2 + 2.0 / 3);
        a = 2 - a; return a > 0 ? (float)((double)a * a * (1.0 / 6) * a) : 0;
    case SCALE_LANCZOS: return a < 3 ? (float)((double)ripple(a / 3) * ripple(a)) : 0;
    case SCALE_MITCHELL:
        if (a < 1) return (float)((7.0 * a3 - 12.0 * a2 + 16.0 / 3) / 6);
        return a < 2 ? (float)((-7.0 / 3 * a3 + 12.0 * a2 - 20.0 * a + 32.0 / 3) / 6) : 0;
    default: return a < 1 ? 1 - a : 0;
    }
}
/* The taps for each destination pixel, up to 'room' of them, in one block: counts first. */
typedef struct { int *counts; Tap *taps; int room; } Taps;
static Taps make_taps(int kind, int count, int skip, int from, int until, int length) {
    int source = until - from; float grow = (float)((double)length / source), step = (float)(1.0 / grow), wide = reach[kind], shrink = grow < 1 ? grow : 1;
    if (grow < 1) wide = (float)((double)wide * step);
    Taps t; t.room = (int)(wide * 2) + 4; t.counts = draw_memory((uint32_t)count * (4 + (uint32_t)t.room * sizeof(Tap))); t.taps = (Tap *)(t.counts + count);
    for (int i = 0, n = 0; i < count; i++) {
        Tap *out = t.taps + (intptr_t)i * t.room;
        if (source == 1) { out[0] = (Tap){ 0, 256 }; t.counts[i] = 1; continue; }     /* always the first pixel of the whole picture, as in MFME */
        float centre = (float)(from - .5 + (i + skip + .5) * step); int missing = -256, right = -whole(-((double)centre + wide));
        n = 0;
        for (int p = whole((double)centre - wide); p <= right; p++) {
            int w = nearest((double)filter(kind, (float)(((double)centre - p) * shrink)) * 256 * shrink);
            if (w) { missing += w; out[n++] = (Tap){ least(most(p, from), until - 1), w }; }
        }
        if (!n) { out[n++] = (Tap){ whole(centre), 256 }; missing = 0; }
        out[(n - 1) / 2].weight -= missing;                                 /* the shares must add up to exactly 256 */
        t.counts[i] = n;
    }
    return t;
}
static void scale_filtered(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, int kind, const DrawStyle *s) {
    int width = clip.right - clip.left, height = clip.bottom - clip.top, limit = kind == SCALE_LANCZOS || kind == SCALE_MITCHELL;
    Taps across = make_taps(kind, width, clip.left - place.left, part.left, part.right, place.right - place.left);
    Taps down = make_taps(kind, height, clip.top - place.top, part.top, part.bottom, place.bottom - place.top);
    int first = across.taps[0].place, last = across.taps[(intptr_t)(width - 1) * across.room + across.counts[width - 1] - 1].place;
    int (*sums)[4] = draw_memory((uint32_t)(last - first + 1) * sizeof *sums);
    for (int y = 0; y < height; y++) {
        const Tap *rows = down.taps + (intptr_t)y * down.room; uint32_t *out = at(to, clip.left, clip.top + y);
        for (int x = first; x <= last; x++) for (int c = 0; c < 4; c++) {
            int sum = 0; for (int i = 0; i < down.counts[y]; i++) sum += (int)(*at(from, x, rows[i].place) >> 8 * c & 255) * rows[i].weight;
            sums[x - first][c] = sum;
        }
        for (int x = 0; x < width; x++) {
            const Tap *t = across.taps + (intptr_t)x * across.room; uint32_t colour = 0;
            for (int c = 0; c < 4; c++) {
                int sum = 0; for (int i = 0; i < across.counts[x]; i++) sum += sums[t[i].place - first][c] * t[i].weight;
                if (limit) sum = sum < 0 ? 0 : least(sum, 0xFF0000);
                colour |= ((uint32_t)sum >> 16 & 255) << 8 * c;
            }
            put_pixel(colour, &out[x], s);
        }
    }
    draw_free(sums); draw_free(down.counts); draw_free(across.counts);
}

void bitmap_stretch(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, const DrawStyle *s) {
    clip = rect_overlap(rect_overlap(clip, bounds(to)), place);
    if (rect_empty(&clip) || nothing_to_see(s)) return;
    int pw = place.right - place.left, ph = place.bottom - place.top, w = part.right - part.left, h = part.bottom - part.top;
    if (pw == w && ph == h) copy_block(to, clip, from, part.left + clip.left - place.left, part.top + clip.top - place.top, s);
    else if (s->scale == SCALE_NEAREST) scale_nearest(to, place, clip, from, part, s);
    else if (s->scale == SCALE_FAST && w >= pw && h >= ph) shrink_fast(to, place, clip, from, part, s);
    else if (s->scale == SCALE_FAST ? w > 1 && h > 1 : s->scale == SCALE_LINEAR && pw > w && ph > h && w > 1 && h > 1) scale_linear(to, place, clip, from, part, s);
    else scale_filtered(to, place, clip, from, part, s->scale == SCALE_FAST ? SCALE_LINEAR : s->scale, s);
}
double draw_cosine(double x) { return draw_sine(x + 3.14159265358979323846 / 2); }

Rect bitmap_all(const Bitmap *b) { return (Rect){ 0, 0, b->width, b->height }; }
static int missing(const Bitmap *b) { return !b->pixels || b->width <= 0 || b->height <= 0; }
void picture_put_part(Bitmap *to, int x, int y, const Picture *p, Rect part) { if (!missing(to) && !missing(&p->bitmap)) bitmap_put(to, x, y, to->clip, &p->bitmap, part, &p->style); }
void picture_put(Bitmap *to, int x, int y, const Picture *p) { picture_put_part(to, x, y, p, bitmap_all(&p->bitmap)); }
void picture_stretch(Bitmap *to, Rect place, const Picture *p, Rect part) {
    if (missing(to) || missing(&p->bitmap) || part.left < 0 || part.top < 0 || part.right > p->bitmap.width || part.bottom > p->bitmap.height || rect_empty(&part)) return;
    bitmap_stretch(to, place, to->clip, &p->bitmap, part, &p->style);
}
void picture_stretch_faded(Bitmap *to, Rect place, const Picture *p, uint8_t brightness) { Picture q = *p; q.style.opacity = brightness; picture_stretch(to, place, &q, bitmap_all(&p->bitmap)); }

void bitmap_border(Bitmap *b, int width, uint32_t colour) {
    bitmap_fill(b, bitmap_all(b), 0);
    for (int i = 0; i < width; i++) bitmap_frame(b, (Rect){ i, i, b->width - i, b->height - i }, colour);
}
void bitmap_cut_out(Bitmap *b, uint32_t colour) { for (int i = 0; i < b->width * b->height; i++) if (!((b->pixels[i] ^ colour) & 0xFFFFFF)) b->pixels[i] &= 0xFFFFFF; }

void bitmap_cut_background(Bitmap *b) { uint32_t colour = b->pixels[(b->height - 1) * b->width]; bitmap_set_alpha(b, 255); bitmap_cut_out(b, colour); }
int bitmap_content(const Bitmap *b, Rect *r) {
    Rect c = { b->width, b->height, 0, 0 };
    for (int y = 0; y < b->height; y++) for (int x = 0; x < b->width; x++) if (b->pixels[y * b->width + x] >> 24) {
        if (x < c.left) c.left = x;
        if (x >= c.right) c.right = x + 1;
        if (y < c.top) c.top = y;
        c.bottom = y + 1;
    }
    if (!c.bottom) return 0;
    *r = c; return 1;
}

/* ---- Turning ---- */
static void combine(Transform *t, const float a[3][3]) {
    float m[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) m[i][j] = (float)((double)a[0][j] * t->m[i][0] + (double)a[1][j] * t->m[i][1] + (double)a[2][j] * t->m[i][2]);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t->m[i][j] = m[i][j];
}
void transform_clear(Transform *t) { for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t->m[i][j] = i == j; }
void transform_move(Transform *t, float dx, float dy) { const float a[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { dx, dy, 1 } }; combine(t, a); }
void transform_turn(Transform *t, float degrees, float x, float y) {
    float angle = (float)(3.14159265358979323846 / 180 * degrees), s = (float)draw_sine(angle), c = (float)draw_cosine(angle); const float a[3][3] = { { c, -s, 0 }, { s, c, 0 }, { 0, 0, 1 } };
    if (x != 0 || y != 0) transform_move(t, -x, -y);
    combine(t, a);
    if (x != 0 || y != 0) transform_move(t, x, y);
}
static float minor(const float m[3][3], int i, int j) {                      /* what is left without row i and column j */
    int a = !i, b = i == 2 ? 1 : 2, c = !j, d = j == 2 ? 1 : 2; return (float)((double)m[a][c] * m[b][d] - (double)m[a][d] * m[b][c]);
}
static void invert(float out[3][3], const float m[3][3]) {
    double d = ((double)m[0][0] * m[1][1] - (double)m[0][1] * m[1][0]) * m[2][2] - ((double)m[0][0] * m[2][1] - (double)m[0][1] * m[2][0]) * m[1][2] + ((double)m[1][0] * m[2][1] - (double)m[1][1] * m[2][0]) * m[0][2];
    float size = (float)d, share = 1 / (size ? size : 1); int flat = size < 1e-5 && size > -1e-5;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) out[i][j] = flat ? (float)(i == j) : ((i + j) & 1 ? -minor(m, j, i) : minor(m, j, i)) * share;
}
/* The weights are not linear. This is (i / 255) to the power of 0.7: it makes the edges of turned pictures look better. */
static const uint8_t soft[256] = {
    0, 5, 9, 11, 14, 16, 18, 21, 23, 25, 26, 28, 30, 32, 33, 35, 37, 38, 40, 41, 43, 44, 46, 47, 49, 50, 52, 53, 54, 56, 57, 58,
    60, 61, 62, 64, 65, 66, 67, 69, 70, 71, 72, 73, 75, 76, 77, 78, 79, 80, 82, 83, 84, 85, 86, 87, 88, 89, 90, 92, 93, 94, 95, 96,
    97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128,
    129, 130, 131, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 142, 143, 144, 145, 146, 147, 148, 149, 150, 150, 151, 152, 153, 154, 155, 156, 157,
    157, 158, 159, 160, 161, 162, 163, 163, 164, 165, 166, 167, 168, 168, 169, 170, 171, 172, 173, 173, 174, 175, 176, 177, 178, 178, 179, 180, 181, 182, 182, 183,
    184, 185, 186, 186, 187, 188, 189, 190, 190, 191, 192, 193, 194, 194, 195, 196, 197, 197, 198, 199, 200, 201, 201, 202, 203, 204, 204, 205, 206, 207, 208, 208,
    209, 210, 211, 211, 212, 213, 214, 214, 215, 216, 217, 217, 218, 219, 220, 220, 221, 222, 223, 223, 224, 225, 226, 226, 227, 228, 228, 229, 230, 231, 231, 232,
    233, 234, 234, 235, 236, 237, 237, 238, 239, 239, 240, 241, 242, 242, 243, 244, 244, 245, 246, 247, 247, 248, 249, 249, 250, 251, 251, 252, 253, 254, 254, 255 };
/* The matrix that brings the corners of the part to x and y. Its last column is what every point must be divided by, for things further away to be smaller. */
static void perspective_matrix(float out[3][3], const Transform *t) {
    const float *x = t->x, *y = t->y; float m[3][3] = { { 0 } }, bend_x = (float)((double)x[0] - x[1] + x[2] - x[3]), bend_y = (float)((double)y[0] - y[1] + y[2] - y[3]);
    if (bend_x == 0 && bend_y == 0) {
        m[0][0] = x[1] - x[0]; m[1][0] = x[2] - x[1]; m[2][0] = x[0]; m[0][1] = y[1] - y[0]; m[1][1] = y[2] - y[1]; m[2][1] = y[0]; m[2][2] = 1;
    } else {
        float x1 = x[1] - x[2], x3 = x[3] - x[2], y1 = y[1] - y[2], y3 = y[3] - y[2], size = (float)((double)x1 * y3 - (double)x3 * y1);
        if (size != 0) {
            float g = (float)(((double)bend_x * y3 - (double)bend_y * x3) / size), h = (float)(((double)x1 * bend_y - (double)y1 * bend_x) / size);
            m[0][0] = (float)((double)x[1] - x[0] + (double)g * x[1]); m[1][0] = (float)((double)x[3] - x[0] + (double)h * x[3]); m[2][0] = x[0];
            m[0][1] = (float)((double)y[1] - y[0] + (double)g * y[1]); m[1][1] = (float)((double)y[3] - y[0] + (double)h * y[3]); m[2][1] = y[0]; m[0][2] = g; m[1][2] = h; m[2][2] = 1;
        }
    }
    float across = (float)(1 / ((double)t->right - t->left)), down = (float)(1 / ((double)t->bottom - t->top));
    for (int j = 0; j < 3; j++) { out[0][j] = across * m[0][j]; out[1][j] = down * m[1][j]; out[2][j] = (float)((double)m[2][j] - (double)out[1][j] * t->top - (double)out[0][j] * t->left); }
}
static uint32_t pixel_or(const Bitmap *b, int x, int y, uint32_t outside) { return x < b->clip.left || x >= b->clip.right || y < b->clip.top || y >= b->clip.bottom ? outside : *at(b, x, y); }
int bitmap_transform(Bitmap *to, const Picture *from, const Transform *t, uint32_t outside) {
    const Bitmap *b = &from->bitmap; float back[3][3], m[3][3]; int fixed[3][2] = { { 0 } }, across = 0, down = 0; Rect part = { nearest(t->left), nearest(t->top), nearest(t->right), nearest(t->bottom) };
    if (missing(to) || missing(b)) return 0;
    if (t->perspective) { perspective_matrix(m, t); invert(back, m); }
    else { invert(back, t->m); for (int i = 0; i < 3; i++) for (int j = 0; j < 2; j++) fixed[i][j] = nearest((double)back[i][j] * 4096); }
    part = rect_overlap(part, (Rect){ 0, 0, b->width - 1, b->height - 1 });
    /* The smallest rectangle around the turned picture. */
    float low[2], high[2];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) {
        double x = i & 1 ? t->right : t->left, y = i & 2 ? t->bottom : t->top; float v = t->perspective ? j ? t->y[i] : t->x[i] : (float)(x * t->m[0][j] + y * t->m[1][j] + t->m[2][j]);
        if (!i || v < low[j]) low[j] = v;
        if (!i || v > high[j]) high[j] = v;
    }
    Rect area = rect_overlap((Rect){ nearest(low[0] - .5), nearest(low[1] - .5), nearest(high[0] + .5), nearest(high[1] + .5) }, (Rect){ to->clip.left, to->clip.top, to->clip.right - 1, to->clip.bottom - 1 });
    if (area.right < area.left || area.bottom < area.top) return 0;
    for (int row = area.top; row <= area.bottom; row++) for (int column = area.left; column <= area.right; column++) {
        uint32_t *out = at(to, column, row);                               /* across and down: in 4096ths of a pixel, or with perspective in 256ths, or in pixels without a filter */
        if (t->perspective) {
            float far = (float)((double)back[0][2] * column + (double)back[1][2] * row + back[2][2]);
            if (far != 0) { float share = 1 / far; double scale = from->style.scale == SCALE_NEAREST ? share : 256.0 * share; across = nearest(((double)back[0][0] * column + (double)back[1][0] * row + back[2][0]) * scale); down = nearest(((double)back[0][1] * column + (double)back[1][1] * row + back[2][1]) * scale); }
        } else { across = fixed[0][0] * column + fixed[1][0] * row + fixed[2][0]; down = fixed[0][1] * column + fixed[1][1] * row + fixed[2][1]; }
        if (from->style.scale == SCALE_NEAREST) {
            int x = t->perspective ? across : (across + 0x7FF) >> 12, y = t->perspective ? down : (down + 0x7FF) >> 12;
            if (x >= part.left && x <= part.right && y >= part.top && y <= part.bottom) put_pixel(*at(b, x, y), out, &from->style);
            continue;
        }
        if (!t->perspective) { across = (across + 7) >> 4; down = (down + 7) >> 4; }
        int x = across >> 8, y = down >> 8; uint32_t wx = (uint32_t)((across & 255) ^ 255), wy = (uint32_t)((down & 255) ^ 255);
        if (x > part.left && x < part.right - 1 && y > part.top && y < part.bottom - 1) {
            const uint32_t *p = at(b, x, y), *q = p + b->width; put_pixel(between(between(p[0], p[1], soft[wx]), between(q[0], q[1], soft[wx]), soft[wy]), out, &from->style);
        } else if (x >= part.left - 1 && y >= part.top - 1 && x <= part.right && y <= part.bottom) {
            uint32_t high_row = pixel_combine(pixel_or(b, x, y, outside), pixel_or(b, x + 1, y, outside), wx), low_row = pixel_combine(pixel_or(b, x, y + 1, outside), pixel_or(b, x + 1, y + 1, outside), wx);
            put_pixel(pixel_combine(high_row, low_row, wy), out, &from->style);
        }
    }
    return 1;
}
/* A lamp exactly beside or above the middle of its disc is on one pixel or the next depending on the last bit, so use what MFME uses: the processor's own. */
#if defined(__i386__) || defined(__x86_64__)
long double draw_long_sine(long double x) { __asm__("fsin" : "+t"(x)); return x; }
long double draw_long_cosine(long double x) { __asm__("fcos" : "+t"(x)); return x; }
#else
long double draw_long_sine(long double x) {
    const long double PI = 3.14159265358979323846L; long double t = x / PI; int turns = (int)(t < 0 ? t - .5L : t + .5L); long double r = x - turns * PI, term = r, sum = r;
    for (int n = 2; n < 28; n += 2) { term *= -r * r / (n * (n + 1)); sum += term; }
    return turns & 1 ? -sum : sum;
}
long double draw_long_cosine(long double x) { return draw_long_sine(x + 1.57079632679489661923L); }
#endif
long double draw_long_arc_cosine(long double x) {
    if (x >= 1) return 0;
    if (x <= -1) return 3.14159265358979323846L;
    long double t = __builtin_sqrtl((1 - x) / (1 + x)), whole = t > 1 ? 1.57079632679489661923L : 0; if (t > 1) t = 1 / t;       /* twice the angle with this tangent. Halved twice, the series ends quickly */
    for (int i = 0; i < 2; i++) t /= 1 + __builtin_sqrtl(1 + t * t);
    long double power = t, sum = t; for (int n = 3; n < 34; n += 2) { power *= -t * t; sum += power / n; }
    return 2 * (whole ? whole - 4 * sum : 4 * sum);
}
