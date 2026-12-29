#include "lamps.h"
uint8_t lamp_fade(uint8_t shown, uint8_t wanted) {
    return (uint8_t)(wanted > shown ? (wanted - shown) * 255 / (255 - shown) : wanted < shown ? (shown - wanted) * 255 / shown : 255);
}
static void draw(Bitmap *to, const LampPlace *l, Rect part, uint8_t opacity) { Picture p = *l->picture; p.style.opacity = opacity; picture_stretch(to, l->place, &p, part); }
void lamp_off(Bitmap *to, const LampPlace *l) { draw(to, l, l->off, 255); }
void lamp_change(Bitmap *to, const LampPlace *l, uint8_t shown, uint8_t wanted) {
    if (wanted == shown) lamp_off(to, l);
    draw(to, l, wanted < shown ? l->off : l->lit, wanted == shown ? wanted : lamp_fade(shown, wanted));
}

void button_draw(Bitmap *screen, const Picture *states, const Rect parts[3], unsigned lit, const uint8_t brightness[2], uint8_t shown[2], int from_nothing) {
    LampPlace l = { states, { 0, 0, parts[0].right - parts[0].left, parts[0].bottom - parts[0].top }, parts[0], parts[0] };
    if (!lit || from_nothing) { lamp_off(screen, &l); shown[0] = shown[1] = 0; }
    for (int i = 0; i < 2; i++) if (lit >> i & 1) { l.lit = parts[i + 1]; lamp_change(screen, &l, shown[i], brightness[i]); shown[i] = brightness[i]; }
}

/* The picture gets lower and lower towards one side, one column of the picture at a time. Upright: narrower, one row at a time. */
static void lean(Bitmap *to, const Picture *from, const Prism *p, int other, uint32_t outside) {
    int w = from->bitmap.width, h = from->bitmap.height, n = p->upright ? h : w, across = p->upright ? w : h, edge = p->upright ? p->edge_x : p->edge_y; float size = (float)across, less = (float)(p->narrow / 4. / 100 * size), step = (float)(less * 2. / n);
    Bitmap layer = { draw_memory((uint32_t)(w * h) * 4), w, h, { 0, 0, w, h } }; if (!layer.pixels) return;
    float low = (float)(other ? edge - (double)less : edge + (double)less), high = (float)(other ? across - edge + (double)less : across - edge - (double)less); const DrawStyle mix = { DRAW_MIX, MIX_BLEND, 255, 0, 0, 0 };
    for (int i = 0; i < n; i++) {
        float a = (float)i, b = (float)(i + 1); Transform t = p->upright ? (Transform){ .left = 0, .top = a, .right = size, .bottom = b, .perspective = 1, .x = { low, high, high, low }, .y = { a, a, b, b } }
            : (Transform){ .left = a, .top = 0, .right = b, .bottom = size, .perspective = 1, .x = { a, b, b, a }, .y = { low, low, high, high } };
        bitmap_fill(&layer, layer.clip, 0); bitmap_transform(&layer, from, &t, outside); bitmap_put(to, 0, 0, to->clip, &layer, layer.clip, &mix);
        low = (float)(other ? low + (double)step : low - (double)step); high = (float)(other ? high - (double)step : high + (double)step);
    }
    draw_free(layer.pixels);
}
static Rect half(const Prism *p, int top, int far) { int w = p->width, h = p->height, x = p->upright ? 0 : w / 2, y = p->upright ? h / 2 : 0; return far ? (Rect){ x, top + y, w, top + h } : (Rect){ 0, top, p->upright ? w : x, top + (p->upright ? y : h) }; }
void prism_pictures(Bitmap *strip, const Prism *p, const Picture *off, const Picture *const picture[2], const uint32_t *outside, Rect *parts) {
    int w = p->width, h = p->height, last_w = w, last_h = h; bitmap_fill(strip, bitmap_all(strip), 0xFF000000); if (off) picture_stretch(strip, (Rect){ 0, 0, w, h }, off, off->bitmap.clip);
    for (int i = 0; i < 3; i++) {
        int top = i * h; const Picture *from = i ? picture[i - 1] : 0; parts[i] = (Rect){ 0, top, w, top + h };
        if (from) {
            int fw = from->bitmap.width, fh = from->bitmap.height; parts[i == 1 ? PRISM_FIRST_FAR : PRISM_SECOND_FAR] = half(p, top, 1); parts[i == 1 ? PRISM_FIRST_NEAR : PRISM_SECOND_NEAR] = half(p, top, 0);
            Picture leaning = { { draw_memory((uint32_t)(fw * fh) * 4), fw, fh, { 0, 0, fw, fh } }, { DRAW_COPY, MIX_BLEND, 255, SCALE_LINEAR, 0, 0 } }; if (!leaning.bitmap.pixels) return;
            /* MFME only cleared this to black if the size stayed the same as before. It hardly shows. */
            bitmap_fill(&leaning.bitmap, leaning.bitmap.clip, fw == last_w && fh == last_h ? 0xFF000000 : 0); last_w = fw; last_h = fh; lean(&leaning.bitmap, from, p, i == 1 ? p->swapped : !p->swapped, outside[i - 1]);
            int dx = p->upright ? 0 : p->edge_x, dy = p->upright ? p->edge_y : 0; picture_stretch(strip, (Rect){ dx, top + dy, w - dx, top + h - dy }, &leaning, leaning.bitmap.clip); draw_free(leaning.bitmap.pixels);
        }
        if (p->line && p->upright) bitmap_horizontal(strip, 0, top + h / 2, w - 1, 0xFF000000); else if (p->line) bitmap_vertical(strip, w / 2, top, top + h, 0xFF000000);
    }
    parts[PRISM_NEAR] = half(p, 0, 0); parts[PRISM_FAR] = half(p, 0, 1);
}
typedef struct { Bitmap *screen; const Prism *p; Picture strip; const Rect *parts; } PrismDrawing;
static void prism_half(PrismDrawing *d, int part, int far, int opacity, const Picture *cover) {
    int x = far && !d->p->upright ? d->p->width / 2 : 0, y = far && d->p->upright ? d->p->height / 2 : 0; d->strip.style.opacity = (uint32_t)opacity; picture_put_part(d->screen, x, y, &d->strip, d->parts[part]); if (cover) picture_put_part(d->screen, x, y, cover, d->parts[far ? PRISM_FAR : PRISM_NEAR]);
}
void prism_draw(Bitmap *screen, const Prism *p, const Picture *strip, const Picture *near_cover, const Picture *far_cover, const Rect *parts, int lit, const uint8_t *brightness, uint8_t *shown) {
    PrismDrawing d = { screen, p, *strip, parts }; int swapped = p->swapped != 0; d.strip.style.opacity = 255; picture_put_part(screen, 0, 0, &d.strip, parts[PRISM_OFF]);
    if (!lit) shown[0] = shown[1] = 0;
    else if (lit == 1 || lit == 2) {
        int n = lit - 1; const Picture *cover = n == swapped ? far_cover : near_cover; d.strip.style.opacity = brightness[n]; picture_put_part(screen, 0, 0, &d.strip, parts[PRISM_FIRST + n]); if (cover) picture_put(screen, 0, 0, cover); shown[n] = brightness[n];
    } else if (lit == 3) {                                                    /* which bulb is behind the far half */
        int far = swapped; const int part[2][2] = { { PRISM_FIRST_NEAR, PRISM_FIRST_FAR }, { PRISM_SECOND_NEAR, PRISM_SECOND_FAR } };
        for (int n = 0; n < 2; n++) { int side = n == far; prism_half(&d, part[n][side], side, brightness[n], side ? far_cover : near_cover); }
        for (int n = 0; n < 2; n++) prism_half(&d, part[n ^ swapped][n], n, brightness[n] / 3, 0);
    }
}
