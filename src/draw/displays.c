#include "displays.h"
int dots_gap(int pitch) { return pitch < 5 ? 1 : 2; }
static void box(Bitmap *to, int x, int y, int width, int height, uint32_t colour) { bitmap_fill_clipped(to, (Rect){ x, y, x + width, y + height }, colour); }
void dots_byte(Bitmap *to, int x, int y, const Dots *d, uint8_t bits) {
    int size = d->pitch - d->gap;
    for (int i = 0; i < 8; i++, x += d->pitch) box(to, x, y, size, size, bits & 0x80 >> i ? d->on : d->off);
}
void soft_dot(Bitmap *to, uint32_t colour, float soft, float radius, float x, float y) {
    float inner = (float)(radius - soft / 2.0), outer = (float)(soft / 2.0 + radius); double reach = (double)radius + soft;
    int left = (int)(x - reach > 0 ? x - reach : 0), top = (int)(y - reach > 0 ? y - reach : 0), right = (int)(x + reach < to->width ? x + reach : to->width), bottom = (int)(y + reach < to->height ? y + reach : to->height);
    for (int j = top; j < bottom; j++) for (int i = left; i < right; i++) {
        float dx = (float)((double)i - x), dy = (float)((double)j - y), distance = (float)__builtin_sqrt((double)dx * dx + (double)dy * dy); uint32_t *p = &to->pixels[j * to->width + i];
        if (distance < inner) *p = colour;
        else if (distance < outer) *p = pixel_combine(colour, *p, (uint32_t)(int)(((double)radius - distance) * 2 / soft * 127.5 + 127.5));
    }
}

#define EACH_CHANGE(count) for (int i = 0; i < (count); i++) if (!now || now[i] != shown[i])
#define KEEP if (now) shown[i] = now[i]
int plasma_draw(Bitmap *to, const Dots *d, uint8_t *shown, const uint8_t *now) {
    int any = !now;
    EACH_CHANGE(PLASMA_BYTES) { KEEP; any = 1; dots_byte(to, d->gap + i % 16 * 8 * d->pitch, d->gap + i / 16 * d->pitch, d, shown[i]); }
    return any;
}
int matrix_draw(Bitmap *to, const Dots *d, uint8_t *shown, const uint8_t *now) {
    int any = !now;
    EACH_CHANGE(MATRIX_BYTES) { KEEP; any = 1; dots_byte(to, 1 + i % 9 * 8 * d->pitch, i / 9 * d->pitch, d, shown[i]); }
    return any;
}

/* The board has three rows of lamps for each output, and the outputs are not in order. */
void maygay_draw(Bitmap *to, const Picture *on, const Picture *off, int pitch, uint8_t *shown, const uint8_t *now) {
    static const uint8_t start[7] = { 175, 210, 0, 35, 70, 105, 140 };
    for (int r = 0; r < 7; r++) for (int bit = 7; bit > 0; bit--) if (bit != 4) {
        int block = bit & 3, y = block == 1 ? r - 2 : block == 2 ? r + 5 : r + 12, mask = 1 << bit;
        if (y < 0) { y = r + 19; mask = bit == 1 ? 8 : 0x80; } else if (r < 2) mask >>= 1;
        for (int i = 0; i < 35; i++) {
            uint8_t *old = &shown[start[r] + i]; int wanted = now ? now[start[r] + i] : *old; if (now && !((wanted ^ *old) & mask)) continue;
            picture_put(to, (i + (bit > 4 ? 35 : 0)) * pitch, y * pitch, wanted & mask ? on : off); if (now) *old ^= (uint8_t)mask;
        }
    }
}

static int smaller(int a, int b) { return a < b ? a : b; }
static int larger(int a, int b) { return a > b ? a : b; }
void epoch_draw(Bitmap *to, const Rect *place, const uint32_t *colour, uint8_t *shown, const uint8_t *now, Rect *changed) {
    int at = 0;
    for (int column = 0; column < EPOCH_ACROSS; column++) {
        int group = column / 7, line = group + (column >= 28 ? 12 : 0), bit = column >= 28 ? 3 : 0;          /* the last two groups are elsewhere */
        const uint8_t *from = now + line + column % 7 * 56;
        for (int i = 0; i < EPOCH_DOWN; i++, at++, bit++) {
            if (bit == 8) { bit = 0; from += 4; }
            uint8_t level = (uint8_t)((from[0] >> bit & 1) + (from[0x200] >> bit & 1) * 2); if (level == shown[at]) continue;
            Rect p = place[at]; bitmap_fill_clipped(to, p, colour[level]); shown[at] = level;
            *changed = (Rect){ smaller(changed->left, p.left), smaller(changed->top, p.top), larger(changed->right, p.right), larger(changed->bottom, p.bottom) };
        }
    }
}
void proconn_draw(Bitmap *to, const Dots *d, uint32_t background, const uint8_t (*font)[6], uint8_t *shown, const uint8_t *now) {
    int width = 5 * d->pitch, height = 7 * d->pitch, size = d->pitch - d->gap;
    EACH_CHANGE(PROCONN_LETTERS) {
        KEEP; int x = 2 + i % 20 * (width + d->gap + 1), y = 2 + i / 20 * (height + d->gap + 1); box(to, x, y, width, height, background);
        for (int c = 0; c < 5; c++) for (int r = 0; r < 7; r++) box(to, x + c * d->pitch, y + r * d->pitch, size, size, font[shown[i]][c] >> r & 1 ? d->on : d->off);
    }
}
void lcd_draw(Bitmap *to, const Lcd *l, uint8_t *shown, int first, int last, const uint8_t *now) {
    int down = l->height + l->space;
    for (int i = first; i <= last; i++) {
        if (now) { if (now[i - first] == shown[i]) continue; shown[i] = now[i - first]; }
        int x = (l->width + l->space) * i + 3 + i / 6 * l->between, bits = shown[i];
        if (i % 6 == 5) box(to, x, down * 6 + 4, l->width, l->height, bits & 1 ? l->on : l->off);
        else for (int r = 0; r < 7; r++) box(to, x, 3 + r * down, l->width, l->height, bits & 0x80 >> r ? l->on : l->off);
    }
}
void bfm_leds_draw(Bitmap *to, const Picture *light, int pitch, uint32_t background, uint8_t *shown, const uint8_t *now, const uint32_t *brightness, const uint32_t *again) {
    for (int i = 0; i < BFM_LED_BYTES; i++) {
        int row = i / BFM_LED_GROUPS, group = i % BFM_LED_GROUPS; uint8_t bits = now ? now[i] : shown[i], change = now ? bits ^ shown[i] : 0xFF; shown[i] = bits;
        for (int n = 0; n < 4; n++) {
            int column = group * 4 + n, level = bits >> (6 - 2 * n) & 3, x = 2 + (BFM_LEDS_ACROSS - 1 - column) * pitch, y = 2 + row * pitch;                            /* from right to left */
            if ((!(change >> (6 - 2 * n) & 3) && !again[group]) || (row == BFM_LEDS_DOWN - 1 && column % 6)) continue;
            box(to, x, y, pitch - 2, pitch - 2, background); picture_put(to, x, y, &light[0]);
            if (level) { Picture p = light[level]; p.style.opacity = brightness[group]; picture_put(to, x, y, &p); }
        }
    }
}
void led_column_draw(Bitmap *to, const Picture *on, const Picture *off, int x, int y, int lights, uint8_t *shown, uint8_t change) {
    int w = on->bitmap.width, h = on->bitmap.height;
    for (int i = 0; i < lights; i++) if (change >> i & 1) picture_put(to, i > 6 ? x + w : x, y + i * (h + 1), *shown >> i & 1 ? off : on);
    *shown ^= change;
}
void astra_strip(Bitmap *strip, const Dots *d) {
    int size = d->pitch - d->gap - 1; bitmap_fill(strip, bitmap_all(strip), 0);
    for (int n = 0; n < 256; n++) for (int i = 0; i < 8; i++) box(strip, 1 + i * d->pitch, 1 + n * d->pitch, size, size, n & 0x80 >> i ? d->on : d->off);
}
void astra_draw(Bitmap *to, const Picture *strip, int pitch, uint8_t *shown, const uint8_t *now) {
    for (int i = 0; i < ASTRA_BYTES; i++) {
        uint8_t bits = now ? now[i] : shown[i]; if (i % ASTRA_ROW == ASTRA_ROW - 1 || (now && bits == shown[i])) continue;
        shown[i] = bits; picture_put_part(to, i % ASTRA_ROW * 8 * pitch + 1, i / ASTRA_ROW * pitch, strip, (Rect){ 0, bits * pitch, 8 * pitch, bits * pitch + pitch });
    }
}
void ace_strip(Bitmap *strip, const AceMatrix *m) {
    int pitch = m->dots.pitch, size = pitch - m->dots.gap; bitmap_fill(strip, bitmap_all(strip), m->background);
    for (int n = 0; n < 256; n++) for (int i = 0; i < 8; i++) { int at = (n * 8 + i) * pitch; box(strip, m->upright ? 0 : at, m->upright ? at : 0, size, size, n & (m->backwards ? 0x80 >> i : 1 << i) ? m->dots.on : m->dots.off); }
}
static void ace_put(Bitmap *to, const Picture *strip, const AceMatrix *m, int row, int byte, int bits, uint32_t opacity) {
    int pitch = m->dots.pitch, gap = m->dots.gap, size = pitch - gap, long_way = (m->backwards ? 52 - 8 * byte : 8 * byte) * pitch + gap, other = (m->backwards != m->upright ? ACE_ROWS - 1 - row : row) * pitch + gap, at = bits * 8 * pitch;
    Picture p = *strip; p.style.opacity = opacity;
    if (m->upright) picture_put_part(to, other, long_way, &p, (Rect){ 0, at, size, at + 8 * pitch }); else picture_put_part(to, long_way, other, &p, (Rect){ at, 0, at + 8 * pitch, size });
}
uint32_t ace_draw(Bitmap *to, const Picture *strip, const AceMatrix *m, uint8_t *shown, uint8_t *light, const uint8_t *memory) {
    uint32_t last = strip->style.opacity;
    for (int row = 0; row < ACE_ROWS; row++) {
        if (!memory) { for (int i = 0; i < 8; i++) ace_put(to, strip, m, row, i, shown[row * 8 + i], last); continue; }
        int from = memory[ACE_MEMORY_ROW - row], all; uint8_t opacity = memory[ACE_MEMORY_LIGHT + row] ^ 0xFF; if (from > 30) from = 20;
        all = opacity != light[row]; light[row] = opacity;
        for (int i = 0; i < 8; i++) {
            uint8_t bits = memory[from * 8 + i] & (i == 7 ? 0x0F : 0xFF); if (!all && bits == shown[row * 8 + i]) continue;
            if (opacity != 0xFF) ace_put(to, strip, m, row, i, 0, 255);
            ace_put(to, strip, m, row, i, bits, opacity); shown[row * 8 + i] = bits; last = opacity;
        }
    }
    return last;
}
