#include "reels.h"
#include "shapes.h"
#include "lamps.h"
static Rect moved(Rect r, int dx, int dy) { return (Rect){ r.left + dx, r.top + dy, r.right + dx, r.bottom + dy }; }

/* ---- Band reel ---- */
/* The picture of the band can be drawn in both directions: the symbols are always next to each other along its longest side. */
void band_measure(BandReel *r, int width, int height) {
    int sideways = width > height, stop = (sideways ? width : height) / r->stops, other = sideways ? height : width;
    r->symbol = !r->horizontal == !sideways ? stop : other; r->across = !r->horizontal == !sideways ? other : stop;
    r->window = (r->visible + 2) * r->symbol; r->band = r->stops * r->symbol;
    int from = r->symbol - r->margin, to = r->window - r->symbol + r->margin;
    r->view = r->horizontal ? (Rect){ from, 0, to, r->across } : (Rect){ 0, from, r->across, to };
}
int band_strip_length(const BandReel *r) { return (r->stops + r->visible + 2) * r->symbol; }
Rect band_symbol(const BandReel *r, int number) {
    int at = (number + 1) * r->symbol; return r->horizontal ? (Rect){ at, 0, at + r->symbol, r->across } : (Rect){ 0, at, r->across, at + r->symbol };
}
void band_build(const BandReel *r, Bitmap *strip, const Picture *band, int cut, uint32_t background) {
    Picture p = *band; Bitmap *b = &p.bitmap; int size = b->width * b->height, sideways = b->width > b->height, stop = (sideways ? b->width : b->height) / r->stops; uint32_t *copy = 0;
    if (size <= 0) return;
    if (cut) {
        copy = draw_memory((uint32_t)size * 4); if (!copy) return;
        for (int i = 0; i < size; i++) copy[i] = b->pixels[i] | 0xFF000000;
        b->pixels = copy; uint32_t corner = copy[(b->height - 1) * b->width + (sideways ? b->width - 1 : 0)], colour = pixel_multiply(corner, background) & 0xFFFFFF;
        bitmap_cut_out(b, corner);
        for (int i = 0; i < size; i++) if (!(copy[i] >> 24)) copy[i] = colour;
    }
    for (int i = -1; i < r->stops + r->visible + 1; i++) {
        int from = (i + r->stops) % r->stops * stop;
        picture_stretch(strip, band_symbol(r, i), &p, sideways ? (Rect){ from, 0, from + stop, b->height } : (Rect){ 0, from, b->width, from + stop });
    }
    if (copy) draw_free(copy);
    bitmap_set_alpha(strip, 255);
}
Rect band_part(const BandReel *r, const Bitmap *strip, int position) {
    int64_t twice = 2 * r->steps; int start = (int)(((int64_t)position * r->band * 2 + r->steps + twice * (r->symbol - r->margin)) / twice), end = start + r->visible * r->symbol + 2 * r->margin;
    return strip->width > strip->height ? (Rect){ start, 0, end, strip->height } : (Rect){ 0, start, strip->width, end };
}
static void band_lamp(const BandReel *r, Bitmap *lamps, const Picture picture[3], int lamp, int symbol, const uint8_t *brightness) {
    picture_stretch_faded(lamps, band_symbol(r, symbol), &picture[lamp >= 40 ? 2 : lamp < 24 ? lamp >= 12 : (lamp & 3) >= 2], brightness[lamp]);
}
static int band_lamp_symbol(int lamp) { return lamp < 24 ? lamp % 6 : lamp < 40 ? lamp >> 2 : lamp - 40; }
void band_lamps(const BandReel *r, Bitmap *lamps, const Picture picture[3], uint64_t lit, const uint8_t *brightness, uint32_t background) {
    bitmap_fill(lamps, bitmap_all(lamps), background);
    for (int i = 0; i < BAND_LAMPS; i++) if (lit >> i & 1 && band_lamp_symbol(i) < r->visible) band_lamp(r, lamps, picture, i, band_lamp_symbol(i), brightness);
}
/* Draws the symbol of one lamp again. For lamps 40 and up, MFME draws the light of every lit one of these on this symbol, and so do we. */
void band_lamps_changed(const BandReel *r, Bitmap *lamps, const Picture picture[3], int lamp, uint64_t lit, const uint8_t *brightness, uint32_t background) {
    int symbol = band_lamp_symbol(lamp); if (symbol >= r->visible) return;
    bitmap_fill_clipped(lamps, band_symbol(r, symbol), background);
    int first = lamp < 24 ? symbol : lamp < 40 ? lamp & ~3 : 40, end = lamp < 24 ? 24 : lamp < 40 ? first + 4 : 60;
    for (int i = first; i < end; i += lamp < 24 ? 6 : 1) if (lit >> i & 1) band_lamp(r, lamps, picture, i, symbol, brightness);
}

/* ---- Flip reel ---- */
int flip_frames(const FlipReel *r, int drop[FLIP_FRAMES]) {
    static const int six[6] = { 0, -1, -2, 3, 2, 1 }, four[4] = { 0, -1, 2, 1 }; int n = r->steps / r->cards;
    for (int i = 0; i < FLIP_FRAMES; i++) drop[i] = n == 6 && i < 6 ? six[i] : n == 4 && i < 4 ? four[i] : 0;
    return n;
}
void flip_build(const FlipReel *r, Bitmap *strip, const Picture *band) {
    int width = strip->width / r->cards, height = band->bitmap.height / r->cards;
    for (int i = 0; i < r->cards; i++) picture_stretch(strip, (Rect){ i * width, 0, (i + 1) * width, strip->height }, band, (Rect){ 0, i * height, band->bitmap.width, (i + 1) * height });
    bitmap_set_alpha(strip, 255);
}
Rect flip_place(const FlipReel *r, int width, int height, int drop) { return (Rect){ r->border, r->border + drop, width - r->border, height - 2 * r->border + drop }; }
void flip_position(const FlipReel *r, int strip_width, int position, int *frame, int *left, int *right) {
    int n = r->steps / r->cards, at = (r->steps * 16 + position) % r->steps, width = strip_width / r->cards;
    *left = (n / 2 + at) % r->steps / n * width; *right = *left + width; *frame = at % n;
}
void flip_lamps(Bitmap *lamps, const Picture picture[3], uint32_t lit, const uint8_t *brightness, uint32_t background) {
    bitmap_fill(lamps, bitmap_all(lamps), background);
    for (int i = 0; i < 3; i++) if (lit >> i & 1) {
        if (i) bitmap_fill(lamps, bitmap_all(lamps), 0xFFFFFFFF);
        picture_stretch_faded(lamps, lamps->clip, &picture[i], brightness[i]);
    }
}
void flip_draw(const FlipReel *r, Bitmap *screen, const Picture *strip, Rect card, Rect place, int drop, const Picture *lamps, Rect lamps_place, const Picture *border) {
    bitmap_fill(screen, bitmap_all(screen), 0xFFFFFFFF);
    picture_stretch(screen, place, strip, card);
    if (lamps) picture_stretch(screen, lamps_place, lamps, bitmap_all(&lamps->bitmap));
    bitmap_horizontal(screen, r->border, screen->height / 2 + drop, screen->width - r->border, 0xFF000000);     /* the gap between the two halves */
    if (border) picture_put(screen, 0, 0, border);
}

/* ---- Bonus reel ---- */
#define PI 3.14159265358979323846
float bonus_angle(int position, int steps) { return (float)(2 * PI / steps * position); }
void bonus_draw(Bitmap *screen, const Picture *background, const Picture ball[4], int radius, float angle) {
    float x = (float)(screen->width / 2), y = (float)(screen->height / 2), a = (float)(angle + PI + PI / 2 + PI / 4);
    picture_stretch(screen, screen->clip, background, bitmap_all(&background->bitmap));
    for (int i = 0; i < 4; i++, a = (float)(a + PI / 2)) {
        float bx = (float)(draw_sine(a) * radius + x), by = (float)(y - draw_cosine(a) * radius);
        picture_put(screen, (int)((double)bx - ball[i].bitmap.width / 2), (int)((double)by - ball[i].bitmap.height / 2), &ball[i]);
    }
}
Rect bonus_place(int width, int height, int radius, int ball_width, int ball_height, int number) {
    float a = 5.497787f; for (int i = 0; i < number; i++) a = (float)(a + PI / 2);
    float bx = (float)(draw_sine(a) * radius + width / 2), by = (float)(height / 2 - draw_cosine(a) * radius);
    return moved((Rect){ 0, 0, ball_width, ball_height }, (int)((double)bx - ball_width / 2), (int)((double)by - ball_height / 2));
}

/* ---- Disc reel ---- */
void disc_turn(const DiscReel *r, Bitmap *turned, const Picture *disc, float position, uint32_t outside) {
    Transform t = { .perspective = 0 }; transform_clear(&t); t.right = (float)r->width; t.bottom = (float)r->height;
    transform_turn(&t, (float)((double)position / r->steps * 360 + r->turned), (float)((r->width - 1) / 2.0), (float)((r->height - 1) / 2.0));
    bitmap_fill(turned, bitmap_all(turned), 0); bitmap_transform(turned, disc, &t, outside);
}
int disc_ring_exists(const DiscReel *r, int ring) { return r->ring[ring].outside && (!ring || r->lamps <= DISC_LAMPS / 2); }

static void light_only(void *context, uint32_t from, uint32_t *to, uint32_t opacity) { (void)context; (void)opacity; if (*to & 0xFFFFFF) *to = (*to & 0xFF000000) | (from & 0xFFFFFF); }
int disc_lamp_picture(const DiscReel *r, Bitmap *paper, int ring, int lamp, const Picture *light, uint32_t colour, Rect *place) {
    int cx = (r->width - 1) / 2, cy = (r->height - 1) / 2, outside = r->ring[ring].outside, inside = r->ring[ring].inside, half = r->ring[ring].picture;
    float each = (float)((long double)PI / (r->lamps / 2)), end = (float)((long double)PI / (r->lamps * 2) * 2 + r->twist * 2 * (long double)PI / 360); for (int i = 0; i < lamp; i++) end = each + end;
    float back = (float)((long double)end - each); uint32_t edge = r->no_edge ? 0 : colour;
#define TOWARDS(angle) (int)(float)(draw_long_sine(angle) * cx + cx), (int)(float)(cy - draw_long_cosine(angle) * cy)
    bitmap_fill(paper, bitmap_all(paper), 0xFF000000); SHAPE(paper, SHAPE_PIE, 1, edge, colour, cx - outside, cy - outside, cx + outside, cy + outside, TOWARDS(end), TOWARDS(back));
    SHAPE(paper, SHAPE_ELLIPSE, 1, edge, 0, cx - inside, cy - inside, cx + inside, cy + inside); bitmap_set_alpha(paper, 255);
    double middle = (double)(end - (long double)PI / r->lamps); int from_middle = (outside + inside) / 2, x = (int)(draw_long_sine(middle) * from_middle + cx), y = (int)(cy - draw_long_cosine(middle) * from_middle);
    Picture p = *light; p.style.how = DRAW_CUSTOM; p.style.custom = light_only;
    picture_stretch(paper, (Rect){ x - half, y - half, x + half + 1, y + half + 1 }, &p, bitmap_all(&p.bitmap));
    bitmap_set_alpha(paper, 255); bitmap_cut_out(paper, 0); bitmap_cut_out(paper, colour);
    return bitmap_content(paper, place);
}

static LampPlace disc_place(const DiscLamp *l, int part) { return (LampPlace){ &l->picture, l->place, l->part[DISC_OFF], l->part[part] }; }
void disc_lamps(const DiscReel *r, Bitmap *layer, const DiscLamp lamp[DISC_LAMPS], const uint8_t brightness[DISC_BRIGHTNESS]) {
    int count = r->lamps * 2 > DISC_LAMPS ? r->lamps : r->lamps * 2;
    for (int i = 0; i < count; i++) if (lamp[i].picture.bitmap.pixels) {
        LampPlace l = disc_place(&lamp[i], lamp[i].lit == 2 ? DISC_SECOND : DISC_LIT);
        if (lamp[i].lit) lamp_change(layer, &l, brightness[i], brightness[i]); else lamp_off(layer, &l);
    }
}
int disc_lamp_changed(const DiscReel *r, Bitmap *layer, DiscLamp lamp[DISC_LAMPS], uint8_t brightness[DISC_BRIGHTNESS], int number, int on, uint8_t level) {
    int all = r->lamps * 2, at = number % all, second = number >= all; if (at >= DISC_LAMPS || number >= DISC_BRIGHTNESS) return -1;
    DiscLamp *d = &lamp[at]; if (!d->picture.bitmap.pixels || (r->lamps > DISC_LAMPS / 2 && number >= r->lamps)) return -1;
    LampPlace l = disc_place(d, second ? DISC_SECOND : DISC_LIT); uint32_t bit = second ? 2 : 1;
    d->lit = on ? d->lit | bit : d->lit & ~bit;
    if (!second && on && d->lit & 2) { brightness[number] = level; return -1; }                         /* the second one hides it */
    if (second && d->lit & 1) {
        if (on) { lamp_off(layer, &l); brightness[number - r->lamps] = 0; }                             /* MFME forgets the brightness of another lamp here, and so do we */
        else { brightness[number] = 0; number -= all; level = brightness[number]; on = 1; l = disc_place(d, DISC_LIT); }
    }
    if (on) { lamp_change(layer, &l, brightness[number], level); brightness[number] = level; return at; }
    if (d->lit) return -1;
    lamp_off(layer, &l); brightness[number] = 0; return at;
}
Rect disc_cover(const Picture *cover, Rect place) {
    Rect r = { 0, 0, 0, 0 }; int w = place.right - place.left, h = place.bottom - place.top; if (w <= 0 || h <= 0) return r;
    Bitmap b = { draw_memory((uint32_t)(w * h) * 4), w, h, { 0, 0, w, h } }; if (!b.pixels) return r;
    Picture p = *cover; p.style.mix = MIX_BLEND; bitmap_fill(&b, b.clip, 0); picture_stretch(&b, b.clip, &p, place);
    if (bitmap_content(&b, &r)) r = moved(r, place.left, place.top);
    draw_free(b.pixels); return r;
}
