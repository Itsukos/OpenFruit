/* What each kind of item looks like. The drawing itself is in src/draw. Which settings an item has, their numbers and what is used when one is missing are MFME's. */
#include "scene.h"
#include "../layout/edit.h"
#include "../machine/dot_font.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <cmath>
extern "C" {
#include "../../src/draw/buttons.h"
#include "../../src/draw/displays.h"
#include "../../src/draw/drum.h"
#include "../../src/draw/lamp_shapes.h"
#include "../../src/draw/lamps.h"
#include "../../src/draw/letters.h"
#include "../../src/draw/reels.h"
#include "../../src/draw/segments.h"
#include "../../src/draw/shapes.h"
void *draw_memory(uint32_t bytes) { return malloc(bytes); }
void draw_free(void *memory) { free(memory); }
}
namespace {
void put(Bitmap to, const Paint &p, int x = 0, int y = 0) { if (!p) return; Picture q = p.picture(); picture_put(&to, x, y, &q); }
void put_part(Bitmap to, const Paint &p, Rect part, uint32_t opacity = 255) { if (!p) return; Picture q = p.picture(); q.style.opacity = opacity; picture_put_part(&to, 0, 0, &q, part); }
void stretch(Bitmap to, Rect place, const Paint &p) { if (!p) return; Picture q = p.picture(); picture_stretch(&to, place, &q, p.all()); }
void fill(Paint &p, uint32_t colour) { std::fill(p.pixels.begin(), p.pixels.end(), colour); }
uint32_t argb(const Settings &s, int tag, uint32_t missing) { return s.number(tag, missing); }
const Font &no_font() { static const Font f{ "Tahoma", 8, 0, 0, 0 }; return f; }
constexpr uint32_t FACE = 0xFF00000F, YELLOW = 0xFFFFFF00;

class Background final : public SceneItem {
public:
    explicit Background(const Item &i) : SceneItem(i) {
        bool see_through = own(8) || own(0xF); screen.style.how = DRAW_COPY; fill(screen, see_through ? 0 : argb(i.own, 1, window_colour(FACE))); if (see_through) screen.style.how = DRAW_MIX;
        Paint p(i.own.image(3), DRAW_COPY); put(screen, p, number(0xA), number(0xB));
        if (cover) { cover.style.how = DRAW_MIX; put(screen, cover, number(0xA), number(0xB)); cover = {}; }
    }
};

// Lamps: one picture for each bulb, below each other.
class Lamp final : public SceneItem {
public:
    explicit Lamp(const Item &i) : SceneItem(i), numbers(connections(LAMP_BULBS)), blends(own(0x17)), pictures(own(7)) {
        const int w = width(), h = height(); pressable = common(0x17); colours = own(0x69); inverted = common(0x3C); const int kind = number(0xA), halves = pressable ? 2 : 1;
        static constexpr int on_tags[LAMP_BULBS] = { 1, 2, 0xF, 0x10, 0x36, 0x37, 0x38, 0x39, 0x46, 0x47, 0x48, 0x49 }, cover_tags[LAMP_BULBS] = { 0x11, 0x12, 0x13, 0x14, 0x3A, 0x3B, 0x3C, 0x3D, 0x4A, 0x4B, 0x4C, 0x4D };
        for (int k = 0; k < LAMP_BULBS; k++) { on[k] = i.own.image(on_tags[k]); covers[k] = i.own.image(cover_tags[k]); } off = i.own.image(3);
        strip = Paint(w * halves, h * LAMP_FRAMES, (uint32_t)LAMP_NOTHING, DRAW_MIX, blends ? MIX_MERGE : MIX_BLEND);
        screen.style.how = pictures || kind >= LAMP_ROUND_BOX ? DRAW_MIX : DRAW_COPY; screen.style.mix = strip.style.mix; if (w <= 0 || h <= 0) return;
        Paint paper(w, h, 0), shape(w, h, 0); for (int f = 0; f < LAMP_FRAMES; f++) for (int k = 0; k < halves; k++) { frame(paper, shape, f, k); put(strip, paper, w * k, h * f); }
        Bitmap s = strip; lamp_finish(&s); show();
    }
    bool update(const Outputs &out) override {
        uint8_t now[LAMP_BULBS]; for (int i = 0; i < LAMP_BULBS; i++) { uint8_t v = level(out, numbers, (size_t)i); now[i] = inverted && numbers[(size_t)i] >= 0 ? (v ? 0 : 255) : v; }
        if (pressed == was_pressed && std::equal(now, now + LAMP_BULBS, light)) return false;
        std::copy_n(now, LAMP_BULBS, light); was_pressed = pressed; show(); return true;
    }
private:
    void frame(Paint &paper, Paint &shape, int f, int down) {
        const Settings &s = item.own; const int w = paper.width, h = paper.height; const uint32_t see_through = 0xFFFDFDF2; int x = 0, y = 0;
        static constexpr int colour_tags[LAMP_BULBS] = { 4, 5, 0x15, 0x16, 0x32, 0x33, 0x34, 0x35, 0x42, 0x43, 0x44, 0x45 };
        LampShape l = { number(0xA), number(0xC, 10), number(0xB, 6), number(0xD, 90), number(0xE), number(0x6A, 120), number(0x6B), 0, pictures ? see_through : f ? argb(s, colour_tags[f - 1], YELLOW) : argb(s, 6, window_colour(FACE)) };
        l.line = own(8, 1) && !own(9) ? own(0x25, 0xFF000000) : l.fill; fill(paper, (uint32_t)LAMP_NOTHING);
        if (pictures) {
            const Image *p = f ? on[f - 1] : off; bool mine = p; Rect place = { 0, 0, w, h }; if (own(0x6C) && off) place = lamp_fit(place, off->width, off->height);
            if (!p && f > 1 && blends) for (int i = 0; i < f; i++) if (on[i]) p = on[i];
            if (p) { Paint q(p, DRAW_MIX); Picture r = q.picture(); Bitmap b = paper; lamp_picture(&b, &r, place, down, mine); }
        }
        Bitmap b = paper, a = shape; lamp_shape(&a, &l, &x, &y); if (pictures) bitmap_cut_out(&a, see_through);
        shape.style.how = DRAW_MIX; put(paper, shape); if (!pictures) { bitmap_set_alpha(&b, 255); bitmap_cut_out(&b, (uint32_t)LAMP_NOTHING); }
        letters(paper, f, down, x, y);
        if (const Image *c = f ? covers[f - 1] : nullptr) { Paint q(c, DRAW_MIX); if (f <= 4) q.style.mix = MIX_MULTIPLY; if (blends) { q.style.how = DRAW_CUSTOM; q.style.custom = lamp_brightness; } stretch(paper, paper.all(), q); }
    }
    void letters(Paint &paper, int f, int down, int x, int y) {
        static constexpr int texts[8] = { 0x26, 0x27, 0x28, 0x29, 0x52, 0x53, 0x54, 0x55 }, old_texts[8] = { 0x1B, 0x1C, 0x1F, 0x20 }, fonts[8] = { 0x19, 0x1A, 0x1D, 0x1E, 0x4E, 0x4F, 0x50, 0x51 };
        if (f > 8) return; const Settings &s = item.own; std::string t = text(); auto c = item.common.fonts.find(0x27); const Font *font = c == item.common.fonts.end() ? &no_font() : &c->second;
        if (f) for (int tag : { texts[f - 1], old_texts[f - 1] }) if (auto i = s.texts.find(tag); tag && i != s.texts.end() && !i->second.empty()) { t = i->second; if (auto k = s.fonts.find(fonts[f - 1]); k != s.fonts.end()) font = &k->second; break; }
        if (t.empty()) return;
        Bitmap b = paper; Rect r = paper.all(); int tall = write_text(&b, *font, t, r, { .measure = true }); x += number(0x21) + down; y += number(0x22) + down;
        int dx = x - (r.right - r.left) / 2, dy = y - tall / 2; r = { r.left + dx, r.top + dy, r.right + dx, r.bottom + dy }; write_text(&b, *font, t, r, { .outside = true }); bitmap_set_alpha(&b, 255); bitmap_cut_out(&b, (uint32_t)LAMP_NOTHING);
    }
    void put_frame(int f, uint32_t opacity) { int w = width(), h = height(), x = pressable && pressed ? w : 0; put_part(screen, strip, { x, h * f, x + w, h * f + h }, opacity); }
    void show() {
        unsigned lit = 0; for (int i = 0; i < LAMP_BULBS; i++) lit |= (unsigned)(light[i] != 0) << i; fill(screen, 0);
        if (colours) { static constexpr uint8_t mixture[8] = { 0, 1, 2, 4, 3, 5, 6, 7 }; put_frame(mixture[lit & 7], 255); }        // three bulbs that make any colour
        else if (!lit) { if (!blends || !pictures) put_frame(0, 255); }
        else if (!blends) { put_frame(0, 255); int i = __builtin_ctz(lit); put_frame(i + 1, light[i]); }
        else { if (!pictures) put_frame(0, 255); for (int i = 0; i < LAMP_BULBS; i++) if (light[i]) put_frame(i + 1, light[i]); }
        finish();
    }
    std::vector<int> numbers; bool blends, pictures, pressable = false, colours = false, inverted = false, was_pressed = false; uint8_t light[LAMP_BULBS] = {}; const Image *on[LAMP_BULBS], *covers[LAMP_BULBS], *off; Paint strip;
};

class Button final : public SceneItem {
public:
    explicit Button(const Item &i) : SceneItem(i), numbers(connections(2)), split(own(9)), inverted(own(0xA) || common(0x3C)) {
        const int w = width(), h = height(); strip = Paint(w, h * BUTTON_FRAMES, 0, DRAW_MIX); Bitmap s = strip; ButtonLook b{}; const int shape = number(1);
        b.shape = shape; b.split = split; b.first = own(2, YELLOW); b.second = own(8, YELLOW); b.off = own(3, window_colour(FACE)); b.shadow = window_colour(0xFF000010); b.place = { 0, 0, w, h }; screen.style.how = shape ? DRAW_MIX : DRAW_COPY; if (w <= 0 || h <= 0) return;
        const bool pictures = own(4); Paint p[3]; Picture q[3]; static constexpr int tags[3] = { 5, 7, 6 }; int x = 0, y = 0;
        if (pictures) { for (int k = 0; k < 3; k++) { const Image *m = i.own.image(tags[k]); p[k] = m ? Paint(m, DRAW_MIX) : Paint(w, h, 0, DRAW_MIX); q[k] = p[k].picture(); } b.first_picture = &q[0]; b.second_picture = &q[1]; b.off_picture = &q[2]; }
        else for (int k = 0; k < 2; k++) if (const Image *m = i.own.image(0xB + k)) { p[k] = Paint(m, DRAW_MIX); p[k].style.scale = SCALE_LINEAR; q[k] = p[k].picture(); b.cover[k] = &q[k]; }
        button_frames(&s, &b, w, h); button_middle(shape, w, h, &x, &y); std::string t = text();
        if (!pictures && !t.empty()) {
            auto f = i.common.fonts.find(0x27); const Font &font = f == i.common.fonts.end() ? no_font() : f->second; Rect r = { 0, 0, w, h }; int tall = write_text(&s, font, t, r, { .measure = true }), half = r.right / 2; x += number(0xD); y += number(0xE);
            for (int k = 0; k < BUTTON_FRAMES; k++) { int down = h * k + (k >= BUTTON_FRAMES / 2); Rect o = { x - half, y + down - tall / 2, x + 1 + half, y + down + tall / 2 + 1 }; write_text(&s, font, t, o, {}); }
        }
        button_finish(&s, split, w, h); show();
    }
    bool update(const Outputs &out) override {
        uint8_t now[2]; for (int i = 0; i < 2; i++) { uint8_t v = level(out, numbers, (size_t)i); now[i] = inverted && numbers[(size_t)i] >= 0 ? (v ? 0 : 255) : v; }
        if (pressed == was_pressed && now[0] == light[0] && now[1] == light[1]) return false;
        light[0] = now[0]; light[1] = now[1]; was_pressed = pressed; show(); return true;
    }
private:
    void show() {
        int w = width(), h = height(), first = pressed ? BUTTON_FRAMES / 2 : 0; auto part = [&](int f) { f += first; return Rect{ 0, h * f, w, h * f + h }; };
        fill(screen, 0); put_part(screen, strip, part(0)); if (light[0]) put_part(screen, strip, part(1), light[0]); if (light[1]) put_part(screen, strip, part(2), light[1]); finish();
    }
    std::vector<int> numbers; int split; bool inverted, was_pressed = false; uint8_t light[2] = {}; Paint strip;
};

class DrumReel final : public SceneItem {
public:
    explicit DrumReel(const Item &i) : SceneItem(i), numbers(connections(DRUM_LAMPS)) {
        const int w = width(), h = height(); lights = own(6); reversed = i.own.number(0x13) || common(0x40); drum.sideways = own(0x12) || common(0x4C); drum.width = w; drum.height = h; drum.edge = number(0x25);
        drum.stops = std::max(1, number(4, 16)); drum.steps = std::max(1, number(5, 96)); drum.lamps_moved = number(0x20); drum.view = drum.stops * 50; if (w <= 0 || h <= 0) return;
        const int filter = number(0x17, 6), edge = std::max(0, drum.edge); Paint strip(i.own.image(0xE), DRAW_COPY); if (!strip) strip = Paint(0x50, drum.stops * 0x38, 0xFFFFFFFF); 
        if ((strip.width > strip.height) != !!drum.sideways) { int a, b; Bitmap from = strip; drum_strip_size(&from, drum.sideways, drum.stops, &a, &b); Paint t(a, b, 0); Bitmap to = t; drum_strip(&to, &from, drum.sideways, drum.stops); strip = std::move(t); }
        strip.style.scale = filter < 7 ? filter : 6; { Bitmap b = strip; bitmap_set_alpha(&b, 255); }
        const int light_from = number(0x2A); static constexpr int lamp_tags[3] = { 0xF, 0x19, 0x28 }; no_light = 0xFFFFFFFF; if (light_from > 2) no_light = 0xFF000000 | (own(0x29, 0x40) & 0xFF) * 0x10101u; else if (const Image *m = i.own.image(lamp_tags[light_from])) no_light = m->pixels[0];
        drum_measure(&drum, drum.sideways ? strip.width : strip.height, number(0x11, 0xBE)); band.size(drum.sideways ? drum.band : w, drum.sideways ? h : drum.band, 0); Picture s = strip.picture(); Bitmap b = band; const bool cut = own(0x16);
        const uint32_t background = drum_band(&drum, &b, &s, cut, own(0x26, 0xFF000000), no_light); layer = Paint(drum.sideways ? drum.inside : w - 2 * edge, drum.sideways ? h - 2 * edge : drum.inside, 0xFF000000, DRAW_MIX, cut ? MIX_MULTIPLY_EXCEPT : MIX_MULTIPLY); layer.style.opacity = background;
        drum_rows(&drum); window = drum_lamps_window(&drum); part = drum_lamps_part(&drum); glow = own(0x21) != 0; uint32_t g = own(0x27, 0x40) & 0xFF; if (glow) { glowing = Paint(layer.width, layer.height, 0xFF000000 | g * 0x10101u, DRAW_CUSTOM); glowing.style.custom = drum_glow; }
        for (int k = 0; k < DRUM_LAMPS; k++) if (const Image *m = i.own.image(lamp_tags[k / DRUM_PLACES])) { Rect r = drum_lamp(&drum, k % DRUM_PLACES); lamp[k] = Paint(r.right - r.left, r.bottom - r.top, 0, DRAW_MIX, k >= DRUM_PLACES ? MIX_MERGE : MIX_BLEND); stretch(lamp[k], lamp[k].all(), Paint(m, DRAW_COPY)); lamps[k] = lamp[k].picture(); }
        DrumLines l = { number(0xB, 1), number(0xC, 1), i.number + number(0x1E), number(0xA, 1), own(0x24, 0xFF000000), own(0xD, 0xFF000000) }; if (((l.lines && l.pen) || l.border)) { lines = Paint(w, h, 0, DRAW_MIX); Bitmap t = lines; drum_lines(&drum, &t, &l); }
        if (const Image *m = i.own.image(0x1C)) { glass = Paint(w, h, 0xFFFFFFFF, DRAW_MIX, MIX_MULTIPLY); stretch(glass, glass.all(), Paint(m, DRAW_COPY)); }
        frames.resize((size_t)drum.steps); light_up(); show();
    }
    bool update(const Outputs &out) override {
        if (drum.width <= 0 || drum.height <= 0) return false;
        int p = item.number >= 0 && item.number < (int)out.reel.size() ? out.reel[(size_t)item.number] : 0; uint8_t now[DRUM_LAMPS]; bool changed = p != position;
        for (int i = 0; i < DRUM_LAMPS; i++) { int k = i; if (reversed && !own(7)) k = i < 5 ? 4 - i : i < 10 ? 14 - i : 24 - i; uint8_t v = numbers[(size_t)i] < 0 ? 0 : level(out, numbers, (size_t)i); now[k] = numbers[(size_t)i] >= 0 && (common(0x3C) || own(2)) ? (v ? 0 : 255) : v; }
        if (!std::equal(now, now + DRUM_LAMPS, light)) { std::copy_n(now, DRUM_LAMPS, light); if (lights) { light_up(); changed = true; } }
        position = p; if (changed) show(); return changed;
    }
private:
    void light_up() {
        if (!layer) return; uint32_t lit = 0; for (int i = 0; i < DRUM_LAMPS; i++) if (light[i]) lit |= 1u << i;
        for (int i = 0; i < DRUM_LAMPS && lit >> i; i++) if (numbers[(size_t)i] == -1) lit |= 1u << i;
        const Picture *p[DRUM_LAMPS]; for (int i = 0; i < DRUM_LAMPS; i++) { p[i] = &lamps[i]; if (!lamp[i]) { lit &= ~(1u << i); continue; } lamps[i].style.opacity = light[i] ? light[i] : 255; }
        Bitmap b = layer; drum_lights(&drum, &b, p, lit, no_light);
    }
    void show() {
        int at = position; if (reversed) at = (drum.steps * 16 - at) % drum.steps; at = ((drum.steps * 16 + at + number(3) + drum.lamps_moved) % drum.steps + drum.steps) % drum.steps; Paint &f = frames[(size_t)at];
        if (!f) { f = Paint(drum.width, drum.height, 0); Bitmap to = f, b = band; drum_show(&drum, &to, &b, (float)at); }
        put(screen, f); if (lights && layer) { Bitmap b = screen; Picture p = layer.picture(); picture_stretch(&b, window, &p, part); if (glow) { Picture g = glowing.picture(); picture_stretch(&b, window, &g, glowing.all()); } }
        if (glass) put(screen, glass); if (lines) put(screen, lines); finish();
    }
    std::vector<int> numbers; Drum drum{}; bool lights, reversed, glow = false; uint32_t no_light = 0; Paint band, layer, glowing, lines, glass, lamp[DRUM_LAMPS]; Picture lamps[DRUM_LAMPS]{}; std::vector<Paint> frames; Rect window{}, part{}; int position = 0; uint8_t light[DRUM_LAMPS] = {};
};

class BandReelItem final : public SceneItem {
public:
    explicit BandReelItem(const Item &i) : SceneItem(i), numbers(connections(BAND_LAMPS)) {
        r.horizontal = own(0xA, 1) != 0; r.stops = std::max(1, number(1, 16)); r.steps = std::max(1, number(2, 320)); r.visible = number(0x13, 5); r.margin = number(0x19); lights = own(6); cut = own(0xC); background = 0xFFFFFFFF;
        Paint band(i.own.image(9), DRAW_COPY); if (!band) band = Paint(0x50, r.stops * 0x38, 0xFFFFFFFF); band_measure(&r, band.width, band.height); int length = band_strip_length(&r);
        strip = Paint(r.horizontal ? length : r.across, r.horizontal ? r.across : length, 0); Bitmap s = strip; Picture b = band.picture(); band_build(&r, &s, &b, cut, background); layer = Paint(r.horizontal ? r.window : r.across, r.horizontal ? r.across : r.window, 0xFF000000, DRAW_MIX, MIX_MULTIPLY);
        static constexpr int tags[3] = { 7, 0xD, 0x16 }; for (int k = 0; k < 3; k++) { from[k] = Paint(i.own.image(tags[k]), DRAW_MIX); pictures[k] = from[k].picture(); }
        if (int e = number(4, 1)) { edge = Paint(width(), height(), 0, DRAW_MIX); Bitmap t = edge; bitmap_border(&t, e, own(5, 0xFF000000)); } light_up(); show();
    }
    bool update(const Outputs &out) override {
        int p = item.number >= 0 && item.number < (int)out.reel.size() ? out.reel[(size_t)item.number] : 0; uint8_t now[BAND_LAMPS]; bool changed = p != position; for (int i = 0; i < BAND_LAMPS; i++) { int n = numbers[(size_t)i]; now[i] = n < 0 || n >= (int)out.lamp.size() ? 0 : out.lamp[(size_t)n]; }
        if (!std::equal(now, now + BAND_LAMPS, light)) { std::copy_n(now, BAND_LAMPS, light); if (lights) { light_up(); changed = true; } } position = p; if (changed) show(); return changed;
    }
private:
    void light_up() {
        uint64_t lit = 0; for (int i = 0; i < BAND_LAMPS; i++) lit |= (uint64_t)(light[i] != 0) << i;
        for (auto [first, count] : { std::pair{ 0, 24 }, { 24, 16 }, { 40, 20 } }) if (lit >> first & ((1ull << count) - 1)) for (int i = first; i < first + count; i++) if (numbers[(size_t)i] == -1) lit |= 1ull << i;
        Bitmap b = layer; band_lamps(&r, &b, pictures, lit, light, background);
    }
    void show() {
        int at = position - number(3); if (own(0xB) || common(0x40)) at = r.steps - at; at = (r.steps * 16 + at) % r.steps; Bitmap s = strip, b = screen; Picture p = strip.picture(); picture_stretch(&b, screen.all(), &p, band_part(&r, &s, at));
        if (lights) { Picture q = layer.picture(); picture_stretch(&b, screen.all(), &q, r.view); } if (edge) put(screen, edge); finish();
    }
    std::vector<int> numbers; BandReel r{}; bool lights, cut; uint32_t background; Paint strip, layer, edge, from[3]; Picture pictures[3]; int position = 0; uint8_t light[BAND_LAMPS] = {};
};

class LabelItem final : public SceneItem {
public:
    explicit LabelItem(const Item &i) : SceneItem(i), numbers(connections(1)), clear(own(2, 1)) { lamp = common(0x1C) != 0; lit = !lamp; screen.style.how = DRAW_COPY; }
    bool update(const Outputs &out) override { if (!lamp) return false; int n = numbers[0]; bool now = n == -1 || (n >= 0 && n < (int)out.lamp.size() && out.lamp[(size_t)n]); if (now == lit) return false; lit = now; return true; }
    void behind(Bitmap &canvas) override {
        Bitmap b = screen; if (clear) { Picture c = { canvas, { DRAW_COPY, 0, 255, 0, nullptr, nullptr } }; bitmap_put(&b, 0, 0, b.clip, &c.bitmap, place, &c.style); } else bitmap_fill(&b, bitmap_all(&b), own(1, window_colour(FACE)));
        if (lit) { auto f = item.common.fonts.find(0x27); const Font &font = f == item.common.fonts.end() ? no_font() : f->second; Rect r = screen.all(); int tall = write_text(&b, font, text(), r, { .centre = false, .measure = true }); r = { 0, (b.height - tall) / 2, b.width, (b.height + tall) / 2 }; write_text(&b, font, text(), r, {}); bitmap_set_alpha(&b, 255); }
    }
private:
    std::vector<int> numbers; bool clear, lamp = false, lit = true;
};
class CheckBox final : public SceneItem {
public:
    explicit CheckBox(const Item &i) : SceneItem(i) { visible = common(7) != 0; pressed = ticked = own(1) != 0; screen.style.how = DRAW_COPY; }
    bool update(const Outputs &) override { if (ticked == pressed) return false; ticked = pressed; return true; }
    void behind(Bitmap &canvas) override {
        Bitmap b = screen; BoxColours c = { window_colour(0xFF000010), window_colour(0xFF000015), window_colour(0xFF000016), 0xFFFFFFFF, window_colour(FACE), 0xFF000000 }; DrawStyle copy = { DRAW_COPY, 0, 255, 0, nullptr, nullptr }; bitmap_put(&b, 0, 0, b.clip, &canvas, place, &copy); check_box_draw(&b, &c, ticked, own(1));
        auto f = item.common.fonts.find(0x27); const Font &font = f == item.common.fonts.end() ? no_font() : f->second; Rect r = b.clip; int tall = write_text(&b, font, text(), r, { .centre = false, .measure = true }); r.left += BOX_TEXT; r.right += BOX_TEXT; r.top = (b.height - tall) / 2; r.bottom = (b.height + tall) / 2; write_text(&b, font, text(), r, {}); bitmap_set_alpha(&b, 255);
    }
private:
    bool ticked = false;
};
int turned_position(const Outputs &out, int number) { return number >= 0 && number < (int)out.reel.size() ? out.reel[(size_t)number] : 0; }
uint8_t lamp_level(const Outputs &out, int n) { return n == -1 ? 255 : n >= 0 && n < (int)out.lamp.size() ? out.lamp[(size_t)n] : 0; }

class FlipReelItem final : public SceneItem {
public:
    explicit FlipReelItem(const Item &i) : SceneItem(i), numbers(connections(3)) {
        r = { std::max(1, number(1, 72)), std::max(1, number(2, 432)), number(0xD, 4) }; lights = own(6) != 0; const int w = width() - 2 * r.border, h = height() - 2 * r.border; if (w <= 0 || h <= 0) return;
        count = std::max(1, flip_frames(&r, drop)); strip = Paint(w * r.cards, h, 0); Paint band(i.own.image(8), DRAW_COPY, SCALE_LINEAR); if (!band) { band = Paint(r.cards * 0x50, 0x38, 0xFFFFFFFF); band.style.scale = SCALE_LINEAR; } Bitmap s = strip; Picture p = band.picture(); flip_build(&r, &s, &p);
        static constexpr int tags[3] = { 7, 0xA, 0xE }; for (int k = 0; k < 3; k++) { from[k] = Paint(i.own.image(tags[k]), DRAW_MIX); pictures[k] = from[k].picture(); } if (from[0]) background = from[0].pixels[0]; layer = Paint(w, h, 0xFF000000, DRAW_MIX, MIX_MULTIPLY);
        if (int e = number(4, 4)) { edge = Paint(width(), height(), 0, DRAW_MIX); Bitmap t = edge; bitmap_border(&t, e, own(5, 0xFF000000)); } light_up(); show();
    }
    bool update(const Outputs &out) override {
        if (!strip) return false; const int p = turned_position(out, item.number); uint8_t now[3]; for (int i = 0; i < 3; i++) now[i] = lamp_level(out, numbers[(size_t)i]); bool changed = p != position; position = p;
        if (!std::equal(now, now + 3, light)) { std::copy_n(now, 3, light); if (lights) { light_up(); changed = true; } } if (changed) show(); return changed;
    }
private:
    void light_up() { uint32_t lit = 0; for (int i = 0; i < 3; i++) if (light[i] && from[i]) lit |= 1u << i; Bitmap b = layer; flip_lamps(&b, pictures, lit, light, background); }
    void show() {
        int at, left, right; flip_position(&r, strip.width, position - number(3), &at, &left, &right); at = std::clamp(at, 0, FLIP_FRAMES - 1); Bitmap b = screen; Picture s = strip.picture(), l = layer.picture(), e = edge.picture();
        flip_draw(&r, &b, &s, { left, 0, right, strip.height }, flip_place(&r, width(), height(), drop[at]), drop[at], lights ? &l : nullptr, { r.border, r.border, width() - r.border, height() - r.border }, edge ? &e : nullptr); finish();
    }
    std::vector<int> numbers; FlipReel r{}; int drop[FLIP_FRAMES] = {}, count = 1, position = 0; bool lights = false; uint32_t background = 0xFFFFFFFF; Paint strip, layer, edge, from[3]; Picture pictures[3]{}; uint8_t light[3] = {};
};

class BonusReelItem final : public SceneItem {
public:
    explicit BonusReelItem(const Item &i) : SceneItem(i), numbers(connections(4)), back(i.own.image(8), DRAW_COPY), lamp(i.own.image(7), DRAW_MIX) {
        steps = std::max(1, number(1, 0x60)); if (!back) back = Paint(width(), height(), 0xFFFFFFFF); if (lamp) dark = lamp.pixels[0]; layer = Paint(width(), height(), dark, DRAW_MIX, MIX_MULTIPLY);
        for (int k = 0; k < 4; k++) { ball[k] = Paint(i.own.image(3 + k), DRAW_MIX); if (ball[k]) { Bitmap b = ball[k]; bitmap_cut_background(&b); } balls[k] = ball[k].picture(); } show();
    }
    bool update(const Outputs &out) override {
        const int p = (steps * 16 - turned_position(out, item.number)) % steps; uint8_t now[4]; for (int i = 0; i < 4; i++) now[i] = lamp_level(out, numbers[(size_t)i]); if (p == position && std::equal(now, now + 4, light)) return false;
        if (!std::equal(now, now + 4, light)) { std::copy_n(now, 4, light); fill(layer, dark); for (int i = 0; i < 4; i++) if (light[i] && lamp) { lamp.style.opacity = light[i]; stretch(layer, bonus_place(width(), height(), number(2), ball[0].width, ball[0].height, i), lamp); } }
        position = p; show(); return true;
    }
private:
    void show() { Bitmap b = screen; Picture p = back.picture(); bonus_draw(&b, &p, balls, number(2), bonus_angle(position, steps)); put(screen, layer); finish(); }
    std::vector<int> numbers; Paint back, lamp, layer, ball[4]; Picture balls[4]{}; int steps = 96, position = 0; uint32_t dark = 0xFF000000; uint8_t light[4] = {};
};

class DiscReelItem final : public SceneItem {
public:
    explicit DiscReelItem(const Item &i) : SceneItem(i), numbers(connections(DISC_BRIGHTNESS)), disc(i.own.image(0xE), DRAW_MIX, SCALE_LINEAR), glass(i.own.image(0xF), DRAW_MIX, SCALE_LINEAR) {
        const int w = width(), h = height(), n = std::clamp(number(0x98, number(2, 12)), 2, (int)DISC_LAMPS); r = { w, h, std::max(1, number(1, 96)), number(5), n, number(7), { { number(0xA), number(0xB), number(8, 0x35) }, { number(0xC), number(0xD), number(0x11, 0x35) } }, own(0x9A) != 0 };
        lights = own(0x97, 1) != 0; glass.style.mix = MIX_MULTIPLY_CUT; if (w <= 0 || h <= 0) return; turning = Paint(w, h, 0); static constexpr int tags[2][2] = { { 0x10, 0x33 }, { 0x54, 0x55 } };
        Paint light[2][2]; for (int s = 0; s < 2; s++) for (int k = 0; k < 2; k++) light[s][k] = Paint(i.own.image(tags[s][k]), DRAW_COPY); if (light[0][0]) dark = light[0][0].pixels[0]; layer = Paint(w, h, dark | 0xFF000000, DRAW_MIX, MIX_MULTIPLY); Paint paper(w, h, 0); Bitmap page = paper; Rect where;
        for (int ring = 0; ring < 2; ring++) if (disc_ring_exists(&r, ring)) for (int k = 0; k < n && ring * n + k < DISC_LAMPS; k++) for (int second = 0; second < 2; second++) {
            Picture p = light[second][ring].picture(); const int at = ring * n + k; if (disc_lamp_picture(&r, &page, ring, k, &p, ring ? dark : 0xFF00, &where)) store(at, second + 1, page, where); if (!second && lamp[at]) for (int x = 0; x < lamp[at].width * (lamp[at].height / 3); x++) if (lamp[at].pixels[(size_t)x] >> 24) lamp[at].pixels[(size_t)x] = dark | 0xFF000000;
        }
        for (int k = 0; k < DISC_LAMPS; k++) lamps[k].picture = lamp[k].picture(); show(true);
    }
    bool update(const Outputs &out) override {
        if (!turning) return false; int p = turned_position(out, item.number); if (own(0x12) || common(0x40)) p = (r.steps * 16 - p) % r.steps; const bool moved = p != position; bool changed = moved; position = p;
        if (lights) for (int i = 0; i < std::min(r.lamps * 4, (int)DISC_BRIGHTNESS); i++) { uint8_t now = lamp_level(out, numbers[(size_t)i]); if (now == before[i]) continue; before[i] = now; Bitmap b = layer; if (disc_lamp_changed(&r, &b, lamps, level, i, now != 0, now) >= 0) changed = true; }
        if (changed) show(moved); return changed;
    }
private:
    void store(int at, int row, const Bitmap &paper, Rect where) {
        const int w = where.right - where.left, h = where.bottom - where.top; Paint &l = lamp[at]; Picture p = { paper, { DRAW_MIX, MIX_BLEND, 255, SCALE_NEAREST, nullptr, nullptr } }; const bool first = !l; lamps[at].place = where;
        if (first) { l = Paint(w, h * 3, 0, DRAW_MIX); for (int k = 0; k < 3; k++) lamps[at].part[k] = { 0, k * h, w, k * h + h }; } Bitmap all = l; if (first) picture_put_part(&all, 0, 0, &p, where); picture_put_part(&all, 0, row * h, &p, where);
    }
    void show(bool turn) {
        if (turn && disc) { Bitmap b = turning; Picture p = disc.picture(); disc_turn(&r, &b, &p, (float)(position + number(0x99)), 0); }
        fill(screen, 0); put(screen, turning); if (lights) put(screen, layer); put(screen, glass); finish();
    }
    std::vector<int> numbers; DiscReel r{}; bool lights = true; uint32_t dark = 0; Paint disc, glass, turning, layer, lamp[DISC_LAMPS]; DiscLamp lamps[DISC_LAMPS]{}; int position = 0; uint8_t level[DISC_BRIGHTNESS] = {}, before[DISC_BRIGHTNESS] = {};
};

class PlainPicture final : public SceneItem {
public:
    explicit PlainPicture(const Item &i) : SceneItem(i) { screen.style.how = own(1) ? DRAW_MIX : DRAW_COPY; Paint p(i.own.image(2), own(1) ? DRAW_MIX : DRAW_COPY, number(3, 2)); fill(screen, p && own(1) ? 0 : 0xFFFFFFFF); if (own(1)) p.style.how = DRAW_COPY; stretch(screen, screen.all(), p); finish(); }
};
class Light final : public SceneItem {
public:
    explicit Light(const Item &i) : SceneItem(i), numbers(connections(1)) {
        LightLook l = { number(3), (int)own(6), (int)own(7) }; if (l.shape > LIGHT_KEY) l.shape = -1; uint32_t colours[2] = { own(1, 0xFFFF0000), own(2, window_colour(0x80)) }, empty = 0xFFCDCECB; while (empty == colours[0] || empty == colours[1]) empty++;
        int pen = light_unit(width()) / 2; if (l.shape != LIGHT_ROUND || l.no_shine || pen < 1) pen = 1;
        for (int k = 0; k < 2; k++) { look[k] = Paint(width(), height(), empty, DRAW_MIX); Bitmap b = look[k]; if (b.width && b.height) { light_draw(&b, &l, k ? pen : 1, empty, colours[k]); bitmap_cut_background(&b); } } show();
    }
    bool update(const Outputs &out) override { uint8_t now = level(out, item.common.numbers.count(0x38) || item.common.numbers.count(0x1D) ? numbers : std::vector<int>{ item.number }, 0); if (common(0x3C)) now = now ? 0 : 255; if (now == light) return false; light = now; show(); return true; }
private:
    void show() { fill(screen, 0); put(screen, look[1]); if (light) put_part(screen, look[0], look[0].all(), light); finish(); }
    std::vector<int> numbers; Paint look[2]; uint8_t light = 0;
};

class SevenSegment final : public SceneItem {
public:
    explicit SevenSegment(const Item &i) : SceneItem(i), numbers(connections(16)) {
        s.width = width(); s.height = height(); s.thickness = number(1, 3); s.space = number(2, 1); s.border_x = number(3, 10); s.border_y = number(4, 10); s.move = number(0x25); s.slope = number(0x1C); s.angle = number(0x22); s.corner = number(0x1E, 75); s.middle = number(0x1F, 50); s.style = number(0x20); s.sixteen = own(0xA) != 0; s.dot_left = !own(8, 1); s.dot_apart = !s.sixteen;
        s.background = own(5, 0xFF000000); s.on = own(6, 0xFFFF0000); s.off = own(7, 0xFF303030); lamps = own(0xB); segments_measure(&s); screen.style.how = s.angle ? DRAW_MIX : DRAW_COPY; off = Paint(s.width, s.height, 0); strip = Paint(s.width * SEGMENT_PICTURES, s.height, 0, DRAW_MIX); if (!off) return;
        Bitmap a = off, b = strip; segments_pictures(&s, &a, &b); show();
    }
    bool update(const Outputs &out) override {
        uint32_t now = 0; uint8_t bright[16], one = 255;
        if (lamps) for (int i = 0; i < 16; i++) { int n = numbers[(size_t)i]; bright[i] = n >= 0 && n < (int)out.lamp.size() ? out.lamp[(size_t)n] : 0; now |= (uint32_t)(bright[i] != 0) << i; }
        else { std::fill_n(bright, 16, 0); if (item.number >= 0 && item.number < (int)out.digit.size()) { now = out.digit[(size_t)item.number]; one = out.digit_light[(size_t)item.number]; if (!one) now = 0; } }
        if (now == lit && one == all && std::equal(bright, bright + 16, light)) return false;
        lit = now; all = one; std::copy_n(bright, 16, light); show(); return true;
    }
private:
    void show() {
        put(screen, off); uint32_t l = lit, dot = s.sixteen ? 0x10000 : 0x80; bool same = !lamps; uint8_t bright = all, *from = same ? &bright : light;
        if (own(0x26)) { l = s.sixteen ? segments_letter((int)(l & 0x7F)) : 0; same = true; bright = 255; from = &bright; }
        else { if (!s.sixteen) l &= 0xFF; if (own(0x1D)) l = s.sixteen ? 0xFF : 0x3F; if (own(0x21) && (s.sixteen ? l : l & 0x22)) l |= dot; if (own(0x27)) l &= dot - 1; if (own(9)) l |= dot; }
        uint8_t with_dot[17]; if (!same) { std::copy_n(light, 16, with_dot); with_dot[16] = 255; from = with_dot; }
        Bitmap b = screen; Picture p = strip.picture(); segments_draw(&b, &p, l, from, same); finish();
    }
    std::vector<int> numbers; Segments s{}; bool lamps; Paint off, strip; uint32_t lit = 0; uint8_t all = 255, light[16] = {};
};
class SegmentBlockItem final : public SceneItem {
public:
    explicit SegmentBlockItem(const Item &i) : SceneItem(i), numbers(connections(48)) {
        Segments &s = b.look; s.width = width(); s.height = height(); s.thickness = number(1, 3); s.space = number(2, 1); s.slope = number(0xC); s.angle = number(0x12) / 10.; s.shift = (float)(number(0x1C) / 10.); s.dot_apart = 1; s.corner = number(0xE, 75); s.middle = number(0xF, 50); s.style = number(0x10); s.sixteen = own(0xA) != 0; s.dot_left = !own(8, 1);
        s.background = own(5, 0xFF000000); s.on = own(6, 0xFFFF0000); s.off = own(7, 0xFF303030); b.narrow = number(3, 0x40); b.low = number(4, 0x4E); b.down = std::clamp(number(0x14, 1), 1, 48); b.across = std::clamp(number(0x15, 1), 1, 48 / b.down); b.gap_y = number(0x16); b.gap_x = number(0x17);
        b.digit_width = number(0x19, s.width); b.digit_height = number(0x1A, s.height); b.mode = MIX_MERGE; int w = (int)(b.digit_width * b.across) + b.gap_x * (b.across - 1), h = (int)(b.digit_height * b.down) + b.gap_y * (b.down - 1), size; Segments keep = s; s.width = w; s.height = h; b.inside = block_middle(&b, &size); s = keep; 
        if (!s.angle && w <= width() && h <= height()) b.inside = { 0, 0, w, h };                                                        // MFME makes room to turn them, even if they are not
        screen.style.how = DRAW_MIX; auto flags = [&](int tag, uint8_t missing) { std::array<uint8_t, 48> f; f.fill(missing); if (auto k = i.own.blocks.find(tag); k != i.own.blocks.end()) std::copy_n(k->second.begin(), std::min<size_t>(48, k->second.size()), f.begin()); return f; };
        dot_on = flags(9, 0); zero = flags(0xD, 0); auto_dot = flags(0x11, 0); present = flags(0x13, 1); dot_off = flags(0x1D, 0); lamps = flags(0xB, 0); if (auto k = i.own.blocks.find(0x1B); k != i.own.blocks.end() && k->second.size() >= 0x600) { lamp_numbers.resize(384); memcpy(lamp_numbers.data(), k->second.data(), 0x600); } show();
    }
    bool update(const Outputs &out) override {
        bool changed = false; for (int i = 0; i < b.across * b.down; i++) { int n = numbers[(size_t)i]; uint32_t v = 0; if (lamps[(size_t)i] && !lamp_numbers.empty()) { for (int k = 0; k < 8; k++) { int m = lamp_numbers[(size_t)(i * 8 + k)]; if (m >= 0 && m < (int)out.lamp.size() && out.lamp[(size_t)m]) v |= 1u << k; } } else if (n >= 0 && n < (int)out.digit.size() && out.digit_light[(size_t)n]) v = out.digit[(size_t)n]; if (v != lit[(size_t)i]) { lit[(size_t)i] = v; changed = true; } }
        if (changed) show(); return changed;
    }
private:
    void show() {
        fill(screen, window_colour(FACE) & 0xFFFFFF); Bitmap to = screen; block_background(&to, &b, present.data());
        for (int i = 0; i < b.across * b.down; i++) if (present[(size_t)i]) { uint32_t v = lit[(size_t)i], l = zero[(size_t)i] ? b.look.sixteen ? 0xFF : 0x3F : v; bool dot = (dot_on[(size_t)i] || (!b.look.sixteen && (v & 0x80 || (auto_dot[(size_t)i] && v & 0x22)))) && !dot_off[(size_t)i]; block_digit(&to, &b, i, l, ~l, dot); }
        finish();
    }
    std::vector<int> numbers; SegmentBlock b{}; std::array<uint8_t, 48> dot_on, zero, auto_dot, present, dot_off, lamps; std::vector<int> lamp_numbers; std::array<uint32_t, 48> lit{};
};

constexpr uint8_t BRIGHTNESS[32] = { 15, 39, 70, 95, 110, 125, 135, 145, 169, 175, 181, 187, 193, 198, 203, 208, 213, 218, 222, 226, 230, 234, 237, 240, 243, 246, 248, 250, 252, 253, 254, 255 };
const Letters &letters_of(const Outputs &out, const Item &i) { return out.letters[i.number > 0 && i.number < (int)out.letters.size() ? (size_t)i.number : 0]; }
class LettersItem final : public SceneItem {                                            // with a picture of the letters, or our own if the layout has none
public:
    explicit LettersItem(const Item &i) : SceneItem(i) {
        line.columns = std::clamp(number(3, 16), 1, 16); line.reversed = !own(5) && !common(0x40); Paint drawn(i.own.image(4), DRAW_MIX); screen.style.how = DRAW_COPY;
        if (!drawn) { int w = std::max(4, width() / line.columns), h = std::max(8, height()); drawn = Paint(w * STRIP_LETTERS, h, 0, DRAW_MIX); Paint dark(w, h, 0), parts(w * LETTER_PARTS, h, 0); SegmentLetters s = { w, h, 1, 0, 0, w * .12f, h * .1f, std::max(1.f, w * .09f), 90, 48, 5, 0xFF000000, 0xFFFFFFFF, 0xFF000000 }; Bitmap a = dark, b = drawn, c = parts; segment_letters(&s, &a, &b, &c); for (uint32_t &p : drawn.pixels) p = pixel_blend(p, 0xFF000000) | 0xFF000000; }
        line.width = drawn.width / STRIP_LETTERS; int w = line.width * line.columns; lit = Paint(w, drawn.height, 0, DRAW_MIX); dark = Paint(w, drawn.height, 0, DRAW_MIX); strip = drawn; Bitmap s = strip, d = dark; Picture p = strip.picture(); alpha_prepare(&s, &p, &d, &line, own(1, 0xFF0000FF)); dark.style.opacity = 70; back = Paint(w, drawn.height, 0xFF000000); put(back, dark); before.fill(~0u); show(Letters{});
    }
    bool update(const Outputs &out) override { const Letters &l = letters_of(out, item); if (l.text == now.text && l.brightness == now.brightness) return false; now = l; show(l); return true; }
private:
    void show(const Letters &l) { Bitmap b = lit; Picture p = strip.picture(); alpha_draw(&b, &p, &line, l.text.data(), before.data()); lit.style.opacity = BRIGHTNESS[l.brightness & 31]; stretch(screen, screen.all(), back); stretch(screen, screen.all(), lit); finish(); }
    LetterLine line{}; Paint strip, lit, dark, back; Letters now; std::array<uint32_t, 16> before;
};
// The same from a picture with the sixteen parts of a letter. White is lit.
class BfmLettersItem final : public SceneItem {
public:
    explicit BfmLettersItem(const Item &i) : SceneItem(i), parts(i.own.image(5), DRAW_MIX) {
        line.columns = std::clamp(number(4, 16), 1, 16); line.reversed = !own(6, common(0x40, 1)); line.width = parts.width / LETTER_PARTS; if (!line.width) return;
        const int w = line.width * line.columns; strip = Paint(line.width * STRIP_LETTERS, parts.height, 0, DRAW_MIX); dark = Paint(w, parts.height, 0); lit = Paint(w, parts.height, 0, DRAW_MIX); screen.style.how = DRAW_COPY;
        Bitmap s = strip, d = dark; Picture p = parts.picture(); bfm_prepare(&s, &p, &d, &line, own(1, 0xFF00FF00), own(2, 0x46)); show(now);
    }
    bool update(const Outputs &out) override { const Letters &l = letters_of(out, item); if (!line.width || (l.text == now.text && l.brightness == now.brightness)) return false; now = l; show(l); return true; }
private:
    void show(const Letters &l) { Bitmap b = lit; Picture s = strip.picture(), p = parts.picture(); bfm_draw(&b, &s, &p, &line, l.text.data()); lit.style.opacity = BRIGHTNESS[l.brightness & 31]; stretch(screen, screen.all(), dark); stretch(screen, screen.all(), lit); finish(); }
    LetterLine line{}; Paint parts, strip, dark, lit; Letters now;
};
// Letters of dots. A machine gives the columns, or only the letters.
std::array<uint8_t, LCD_COLUMNS> columns_of(const Letters &l) {
    if (l.has_dots) return l.dots;
    std::array<uint8_t, LCD_COLUMNS> d{};
    for (size_t i = 0; i < 16; i++) { uint32_t c = l.text[15 - i]; if (c & 0x60000 || (c & 0xFF) < 0x20 || (c & 0xFF) > 0x7F) continue; for (size_t k = 0; k < 5; k++) for (int b = 0; b < 8; b++) if (DOT_FONT[(c & 0xFF) - 0x20][k] >> b & 1) d[i * 6 + k] |= (uint8_t)(0x80 >> b); if (int m = c >> 8 & 0xFF) d[i * 6 + 5] = m == '.' ? 1 : 2; }
    return d;
}
class DotLettersItem final : public SceneItem {
public:
    explicit DotLettersItem(const Item &i) : SceneItem(i), dots{ number(1, 2), number(2, 2), number(8, 1), number(4, 2), own(5, 0xFFFFFF00), own(6, 0xFF002C2C) }, epoch(i.kind == Kind::epoch_letters) {
        const int w = ((dots.width + dots.space) * 6 + dots.between) * 16 + 3, h = (dots.height + dots.space) * 7 + 6; screen = Paint(w, h, 0, DRAW_MIX); back = Paint(w, h, own(7, 0xFF000000)); lit = Paint(w, h, 0, DRAW_MIX); place.right = place.left + w; place.bottom = place.top + h;
        Bitmap b = back; std::array<uint8_t, LCD_COLUMNS> none{}; lcd_draw(&b, &dots, none.data(), 0, LCD_COLUMNS - 1, nullptr); show(Letters{});
    }
    bool update(const Outputs &out) override { const Letters &l = epoch ? out.letters[1] : letters_of(out, item); auto c = columns_of(l); if (c == now && l.brightness == brightness) return false; now = c; show(l); return true; }
private:
    void show(const Letters &l) { brightness = l.brightness; Bitmap b = lit; Lcd d = dots; d.off = 0; fill(lit, 0); std::array<uint8_t, LCD_COLUMNS> c = now; lcd_draw(&b, &d, c.data(), 0, LCD_COLUMNS - 1, nullptr); lit.style.opacity = BRIGHTNESS[brightness & 31]; put(screen, back); put(screen, lit); finish(); }
    Lcd dots; bool epoch; Paint back, lit; std::array<uint8_t, LCD_COLUMNS> now{}; int brightness = 31;
};
class MatrixLettersItem final : public SceneItem {                                      // the same with eight rows, and no space between letters
public:
    explicit MatrixLettersItem(const Item &i) : SceneItem(i), dots{ number(1, 2), number(2, 2), number(7, 1), own(4, 0xFFFFFF00), own(5, 0xFF002C2C) } {
        const int w = dots.space * (MATRIX_COLUMNS - 1) + 6 + dots.width * MATRIX_COLUMNS, h = 6 - dots.space + (dots.height + dots.space) * 8; screen = Paint(w, h, 0, DRAW_MIX); back = Paint(w, h, own(6, 0xFF000000)); lit = Paint(w, h, 0, DRAW_MIX); place.right = place.left + w; place.bottom = place.top + h; show(Letters{}, true);
    }
    bool update(const Outputs &out) override { const Letters &l = letters_of(out, item); auto c = columns_of(l); if (c == now && l.brightness == brightness) return false; now = c; show(l, false); return true; }
private:
    void draw(Paint &to, uint32_t on, uint32_t off, std::array<uint8_t, MATRIX_COLUMNS> c) { DotColumns d = dots; d.on = on; d.off = off; Paint strip(d.width * 256, (d.height + d.space) * 8 - d.space, 0, DRAW_COPY); Bitmap s = strip, b = to; columns_strip(&s, &d); Picture p = strip.picture(); columns_draw(&b, &p, &d, c.data(), 0, MATRIX_COLUMNS - 1, nullptr); if (!off) for (uint32_t &q : to.pixels) if (!(q >> 24)) q = 0; }
    void show(const Letters &l, bool first) { if (first) draw(back, dots.off, dots.off, {}); brightness = l.brightness; fill(lit, 0); draw(lit, dots.on, 0, now); lit.style.opacity = BRIGHTNESS[brightness & 31]; put(screen, back); put(screen, lit); finish(); }
    DotColumns dots; Paint back, lit; std::array<uint8_t, MATRIX_COLUMNS> now{}; int brightness = 31;
};
class MatrixItem final : public SceneItem {                                             // rows of square lights, each on or off
public:
    explicit MatrixItem(const Item &i) : SceneItem(i) {
        const int pitch = std::max(2, number(1, 7)); dots = { pitch, pitch < 5 ? 1 : 2, own(2, 0xFFFF0000), own(3, 0xFF000000) }; screen = Paint(pitch * 65 + 1, pitch * MATRIX_ROWS + 1, own(4, 0xFF000000), DRAW_MIX); place.right = place.left + screen.width; place.bottom = place.top + screen.height;
        Bitmap b = screen; matrix_draw(&b, &dots, now.data(), nullptr); finish();
    }
    bool update(const Outputs &out) override { if (out.matrix == now) return false; Bitmap b = screen; matrix_draw(&b, &dots, now.data(), out.matrix.data()); finish(); return true; }
private:
    Dots dots{}; std::array<uint8_t, MATRIX_BYTES> now{};
};
class EpochMatrixItem final : public SceneItem {                                        // stands upright. Dots have three brightnesses
public:
    explicit EpochMatrixItem(const Item &i) : SceneItem(i), colour{ own(4, 0xFF000000), own(6, 0xFF770000), own(7, 0xFFAA0000), own(3, 0xFFFF0000) } {
        const int pitch = std::max(2, number(1, 7)), gap = pitch < 5 ? 1 : 2; screen = Paint(std::max(width(), pitch * EPOCH_ACROSS + gap), std::max(height(), pitch * EPOCH_DOWN + gap), own(5, 0xFF000000), DRAW_MIX);
        for (int x = 0; x < EPOCH_ACROSS; x++) for (int y = 0; y < EPOCH_DOWN; y++) { const int left = gap + x * pitch, top = gap + (EPOCH_DOWN - 1 - y) * pitch; dot[(size_t)(x * EPOCH_DOWN + y)] = { left, top, left + pitch - gap, top + pitch - gap }; }
        shown.fill(4); draw();
    }
    bool update(const Outputs &out) override { if (out.frame == now) return false; now = out.frame; draw(); return true; }
private:
    void draw() { Bitmap b = screen; Rect changed{}; epoch_draw(&b, dot.data(), colour.data(), shown.data(), now.data(), &changed); finish(); }
    std::array<uint32_t, 4> colour; std::array<Rect, EPOCH_ACROSS * EPOCH_DOWN> dot; std::array<uint8_t, EPOCH_ACROSS * EPOCH_DOWN> shown; std::array<uint8_t, 0x400> now{};
};
class WideDisplayItem final : public SceneItem {                                        // of IGT: 192 by 16 dots. Two bytes for each column, the lower half first
public:
    explicit WideDisplayItem(const Item &i) : SceneItem(i), gap(std::max(0, number(1, 1))), pitch(std::max(1, number(2, 2))), colour{ own(3, 0xFF002020), own(4, 0xFF00FFFF) } { screen = Paint(gap * 2 + pitch * 192, gap * 2 + pitch * 17, own(5, 0xFF000000)); draw(); }
    bool update(const Outputs &out) override { if (std::equal(now.begin(), now.end(), out.frame.begin())) return false; std::copy_n(out.frame.begin(), now.size(), now.begin()); draw(); return true; }
private:
    void draw() {
        for (int x = 0; x < 192; x++) for (int y = 0; y < 16; y++) { const size_t at = y < 8 ? (size_t)x * 2 : ((size_t)x * 2 + now.size() - 1) % now.size(); dot(gap + x * pitch, gap + (y < 8 ? y : y + 1) * pitch, colour[now[at] >> (y & 7) & 1]); }
        finish();
    }
    void dot(int left, int top, uint32_t c) { const int size = std::max(1, pitch - gap); for (int y = top; y < top + size; y++) for (int x = left; x < left + size; x++) screen.pixels[(size_t)(y * screen.width + x)] = c; }
    int gap, pitch; std::array<uint32_t, 2> colour; std::array<uint8_t, 0x180> now{};
};
class PlasmaItem final : public SceneItem {                                             // 128 by 32 dots
public:
    explicit PlasmaItem(const Item &i) : SceneItem(i), dots{ std::max(2, number(1, 5)), 0, own(2, 0xFFFF8D1C), own(3, 0xFF000000) } {
        dots.gap = dots_gap(dots.pitch); lit = Paint(dots.pitch * 128 + dots.gap, dots.pitch * 32 + dots.gap, own(4, 0xFF000000)); draw(nullptr);
    }
    bool update(const Outputs &out) override { if (std::equal(now.begin(), now.end(), out.frame.begin())) return false; std::copy_n(out.frame.begin(), now.size(), now.begin()); draw(now.data()); return true; }
private:
    void draw(const uint8_t *memory) { Bitmap b = lit; plasma_draw(&b, &dots, shown.data(), memory); stretch(screen, screen.all(), lit); finish(); }
    Dots dots; Paint lit; std::array<uint8_t, PLASMA_BYTES> shown{}, now{};
};
class MaygayMatrixItem final : public SceneItem {                                       // 70 by 21 round dots, on or off
public:
    explicit MaygayMatrixItem(const Item &i) : SceneItem(i), pitch(std::max(2, number(1, 7))) {
        screen = Paint(pitch * 70 + 1, pitch * 21 + 1, own(4, 0xFF000000), DRAW_MIX); place.right = place.left + screen.width; place.bottom = place.top + screen.height; const float middle = (float)pitch / 2;
        for (size_t n = 0; n < 2; n++) { light[n] = Paint(pitch, pitch, own(4, 0xFF000000)); Bitmap b = light[n]; soft_dot(&b, n ? own(2, 0xFFFF0000) : own(3, 0xFF000000), 1, (float)(pitch - 1) / 2, middle, middle); }
        draw(nullptr);
    }
    bool update(const Outputs &out) override { if (std::equal(now.begin(), now.end(), out.frame.begin())) return false; draw(out.frame.data()); return true; }
private:
    void draw(const uint8_t *next) { Bitmap b = screen; const Picture off = light[0].picture(), on = light[1].picture(); maygay_draw(&b, &on, &off, pitch, now.data(), next); finish(); }
    int pitch; std::array<Paint, 2> light; std::array<uint8_t, MAYGAY_BYTES> now{};
};
class LedColumnsItem final : public SceneItem {                                         // twenty columns of seven lights that share the lines of the first twenty digits
public:
    explicit LedColumnsItem(const Item &i) : SceneItem(i), wide(std::max(1, number(1, 4))), high(std::max(1, number(2, 4))), space(number(3, 4)) {
        screen = Paint((wide * 5 + space) * 4 + 21, high * 8 + 14, own(6, 0xFF000000), DRAW_MIX); place.right = place.left + screen.width; place.bottom = place.top + screen.height;
        for (size_t n = 0; n < 2; n++) { light[n] = Paint(wide, high, own(6, 0xFF000000)); Bitmap b = light[n]; soft_dot(&b, n ? own(4, 0xFFFF0000) : own(5, 0xFF000000), 1, (float)(number(7, wide) - 1) / 2, (float)wide / 2, (float)high / 2); }
        shown.fill(0xFF); draw({});
    }
    bool update(const Outputs &out) override { std::array<uint8_t, 20> next; for (size_t i = 0; i < next.size(); i++) next[i] = (uint8_t)(out.digit[i] << 1 | out.digit[i] >> 7); if (next == shown) return false; draw(next); return true; }
private:
    void draw(const std::array<uint8_t, 20> &next) {
        Bitmap b = screen; const Picture on = light[1].picture(), off = light[0].picture();
        for (int i = 0; i < 20; i++) led_column_draw(&b, &on, &off, i / 5 * space + 3 + (wide + 1) * i, 4, i % 5 == 4 && i != 19 ? 8 : 7, &shown[(size_t)i], (uint8_t)(shown[(size_t)i] ^ next[(size_t)i]));
        finish();
    }
    int wide, high, space; std::array<Paint, 2> light; std::array<uint8_t, 20> shown{};
};
class AceMatrixItem final : public SceneItem {                                          // 60 by 21 dots. Every row has a brightness of its own
public:
    explicit AceMatrixItem(const Item &i) : SceneItem(i), look{ { std::max(2, number(1, 7)), 0, own(3, 0xFFFF0000), own(4, 0xFF000000) }, own(2) != 0, own(5) != 0, own(6, 0xFF000000) } {
        look.dots.gap = look.dots.pitch < 5 ? 1 : 2; const int a = look.dots.pitch * 60 + look.dots.gap, b = look.dots.pitch * 21 + look.dots.gap; screen = Paint(std::max(width(), look.upright ? b : a), std::max(height(), look.upright ? a : b), look.background, DRAW_MIX);
        strip = Paint(look.upright ? look.dots.pitch : look.dots.pitch * 8 * 256, look.upright ? look.dots.pitch * 8 * 256 : look.dots.pitch, look.background, DRAW_MIX); Bitmap s = strip; ace_strip(&s, &look); draw(nullptr);
    }
    bool update(const Outputs &out) override { if (std::equal(now.begin(), now.end(), out.frame.begin())) return false; std::copy_n(out.frame.begin(), now.size(), now.begin()); draw(now.data()); return true; }
private:
    void draw(const uint8_t *memory) { Bitmap b = screen; Picture p = strip.picture(); ace_draw(&b, &p, &look, shown.data(), light.data(), memory); finish(); }
    AceMatrix look; Paint strip; std::array<uint8_t, 256> now{}; std::array<uint8_t, ACE_BYTES> shown{}; std::array<uint8_t, ACE_ROWS> light{};
};
class TextItem final : public SceneItem {                                               // four lines of twenty letters
public:
    explicit TextItem(const Item &i) : SceneItem(i), dots{ std::max(1, number(1, 3)), 0, own(2, 0xFF00FF00), own(3, 0xFF000000) } {
        const int p = dots.pitch, w = 100 * p + 18 * (dots.gap = p < 2 ? 0 : p < 4 ? 1 : 2) + 23, h = 28 * p + 2 * dots.gap + 7; lit = Paint(w, h, own(4, 0xFF000000));
        for (size_t c = 0x20; c < 0x80; c++) std::copy_n(DOT_FONT[c - 0x20], 5, font[c].begin()); now.fill(' '); draw(nullptr);
    }
    bool update(const Outputs &out) override { if (out.text == now) return false; draw(out.text.data()); return true; }
private:
    void draw(const uint8_t *text) { Bitmap b = lit; proconn_draw(&b, &dots, own(4, 0xFF000000), (const uint8_t (*)[6])font.data(), now.data(), text); stretch(screen, screen.all(), lit); finish(); }
    Dots dots; Paint lit; std::array<std::array<uint8_t, 6>, 256> font{}; std::array<uint8_t, PROCONN_LETTERS> now{};
};
class SegmentLettersItem final : public SceneItem {
public:
    explicit SegmentLettersItem(const Item &i) : SceneItem(i) {
        const int w = width(), h = height(); line.columns = std::clamp(number(4, 16), 1, 16); line.width = std::max(1, number(0xD, w / line.columns)); line.left = number(0xE); line.reversed = !own(5) && !common(0x40);
        auto f = [&](int tag, float missing) { auto k = i.own.numbers.find(tag); return k == i.own.numbers.end() ? missing : std::bit_cast<float>(k->second); }; const uint32_t background = own(3, 0xFF000000);
        SegmentLetters s = { line.width, h, (int)own(0xF, 1), number(0xC, 1), f(7, 0), f(8, 5), f(9, 4), f(6, 2), 90, f(0xB, 48), f(0xA, 5), background, own(1, 0xFF00FF00), own(2, 0xFF002300) }; if (h <= 0) return;
        Paint dark(line.width, h, 0, DRAW_MIX); strip = Paint(line.width * STRIP_LETTERS, h, 0); parts = Paint(line.width * LETTER_PARTS, h, 0); off = Paint(w, h, background); lit = Paint(w, h, 0, DRAW_MIX); Bitmap a = dark, b = strip, c = parts; segment_letters(&s, &a, &b, &c); for (int k = 0; k < line.columns; k++) put(off, dark, k * line.width + line.left); before.fill(0); show(Letters{});
    }
    bool update(const Outputs &out) override { const Letters &l = letters_of(out, item); if (!off || (l.text == now.text && l.brightness == now.brightness)) return false; now = l; show(l); return true; }
private:
    void show(const Letters &l) { Bitmap b = lit, s = strip, p = parts; segment_letters_draw(&b, &s, &p, &line, before.data(), l.text.data()); lit.style.opacity = BRIGHTNESS[l.brightness & 31]; put(screen, off); put(screen, lit); finish(); }
    SegmentLine line{}; Paint strip, parts, off, lit; Letters now; std::array<uint32_t, 16> before;
};

class ColourLight final : public SceneItem {                                                // up to four lamps in one light: every combination has its own colour
public:
    explicit ColourLight(const Item &i) : SceneItem(i), numbers(connections(4)) {
        LightLook l = { number(3), (int)own(7), (int)own(8) }; if (l.shape == LIGHT_KEY) l.no_line = 0; const uint32_t off = own(2), empty = off == 0xFFCDCECB ? 0xFFCDCECD : 0xFFCDCECB; int pen = light_unit(width()) / 2; if (l.shape != LIGHT_ROUND || l.no_shine || pen < 1) pen = 1;
        for (int k = 0; k < 2; k++) { look[k] = Paint(width(), height(), empty, DRAW_COPY); Bitmap b = look[k]; if (b.width && b.height) { light_draw(&b, &l, k ? pen : 1, empty, PLACE); bitmap_set_alpha(&b, 255); bitmap_cut_out(&b, empty); } } show();
    }
    bool update(const Outputs &out) override {
        int now = 0; uint8_t bright = 0; for (int i = 0; i < 4; i++) if (uint8_t v = lamp_level(out, numbers[(size_t)i])) { now |= 1 << i; bright = v; } if (now == lit && (!own(6, 1) || bright == level)) return false; lit = now; level = bright; show(); return true;
    }
private:
    static constexpr uint32_t PLACE = 0xFFCDCECC;                                           // where the colour goes
    void show() { const uint32_t c = !lit ? own(2) : own(6, 1) ? 0xFF000000 | level : 0xFF000000 | own(8 + std::min(lit, 7)); screen.pixels = look[lit ? 0 : 1].pixels; std::replace(screen.pixels.begin(), screen.pixels.end(), PLACE, c); finish(); }
    std::vector<int> numbers; Paint look[2]; int lit = 0; uint8_t level = 0;
};

class PrismLamp final : public SceneItem {
public:
    explicit PrismLamp(const Item &i) : SceneItem(i), numbers(connections(2)) {
        const int w = width(), h = height(); p = { w, h, (int)own(8, 1), number(7), (int)own(0xA, 1), number(6, 2), number(0xB, 2), number(9, 0x28) }; strip = Paint(w, h * 3, 0xFF000000, DRAW_MIX); static constexpr uint32_t missing[3] = { 0xFF000000, 0xFFFF0000, 0xFF0000FF }; static constexpr int tags[3] = { 3, 1, 2 };
        Paint from[3]; Picture q[3]; for (int k = 0; k < 3; k++) { from[k] = Paint(i.own.image(tags[k]), DRAW_COPY, SCALE_LANCZOS); if (!from[k]) from[k] = Paint(w, h, missing[k]); from[k].style.scale = SCALE_LANCZOS; q[k] = from[k].picture(); } const Picture *lit[2] = { &q[1], &q[2] }; const uint32_t outside[2] = {};
        for (int k = 0; k < 2; k++) if (const Image *m = i.own.image(4 + k)) { cover_picture[k] = Paint(m, DRAW_MIX); covers[k] = cover_picture[k].picture(); has[k] = true; } if (w <= 0 || h <= 0) return; Bitmap s = strip; prism_pictures(&s, &p, &q[0], lit, outside, parts); show();
    }
    bool update(const Outputs &out) override { uint8_t now[2]; for (int i = 0; i < 2; i++) { int n = numbers[(size_t)i]; now[i] = n == -1 ? 255 : n >= 0 && n < (int)out.lamp.size() ? out.lamp[(size_t)n] : 0; } if (now[0] == light[0] && now[1] == light[1]) return false; light[0] = now[0]; light[1] = now[1]; show(); return true; }
private:
    void show() { uint8_t shown[2] = {}; Bitmap b = screen; Picture s = strip.picture(); prism_draw(&b, &p, &s, has[0] ? &covers[0] : nullptr, has[1] ? &covers[1] : nullptr, parts, (light[0] ? 1 : 0) | (light[1] ? 2 : 0), light, shown); finish(); }
    std::vector<int> numbers; Prism p{}; Paint strip, cover_picture[2]; Picture covers[2]{}; bool has[2] = {}; Rect parts[PRISM_PARTS]{}; uint8_t light[2] = {};
};
class Edge final : public SceneItem {
public:
    explicit Edge(const Item &i) : SceneItem(i) { const uint32_t yellow = 0xFFFFFF00, white = 0xFFFFFFFF, shadow = window_colour(0xFF000010); bool sunken = !own(1); screen.style.how = DRAW_MIX; Bitmap b = screen; frame_draw(&b, number(2), yellow, sunken ? shadow : white, sunken ? white : shadow); bitmap_cut_out(&b, yellow); finish(); }
};

class Border final : public SceneItem {                                                 // one or two outlines, the second for a hole in the middle
public:
    explicit Border(const Item &i) : SceneItem(i) {
        Bitmap b = screen; const int lines = number(2, 1), parts = number(4, 1);
        if (parts & 1) for (int k = 0; k < lines; k++) { Rect r = part(6, screen.all()); bitmap_frame(&b, { r.left + k, r.top + k, r.right - k, r.bottom - k }, own(1, 0xFF000000)); }
        if (parts & 2) for (int k = 0; k < lines; k++) { Rect r = part(7, {}); bitmap_frame(&b, { r.left - k, r.top - k, r.right + k, r.bottom + k }, own(5, 0xFF000000)); }
        finish();
    }
private:
    Rect part(int tag, Rect missing) const { auto k = item.own.blocks.find(tag); if (k == item.own.blocks.end() || k->second.size() < 16) return missing; int v[4]; std::memcpy(v, k->second.data(), 16); return { v[0], v[1], v[2], v[3] }; }
};
class VideoScreen final : public SceneItem {                                            // a screen, as large as the layout wants it
public:
    explicit VideoScreen(const Item &i) : SceneItem(i) { bitmap_fill_black(); finish(); }
    bool update(const Outputs &out) override {
        const Video &v = out.video[item.number == 1]; if (v.turn == turn || v.pixels.empty()) return false;
        turn = v.turn; Bitmap b = screen; Picture p = { { const_cast<uint32_t *>(v.pixels.data()), v.width, v.height, { 0, 0, v.width, v.height } }, { DRAW_COPY, MIX_BLEND, 255, SCALE_LINEAR, nullptr, nullptr } };
        picture_stretch(&b, screen.all(), &p, p.bitmap.clip); finish(); return true;
    }
private:
    void bitmap_fill_black() { screen.pixels.assign(screen.pixels.size(), 0xFF000000); screen.style.how = DRAW_COPY; }
    uint32_t turn = 0;
};
std::unique_ptr<SceneItem> make_item(const Item &i) {
    switch (i.kind) {
    case Kind::border: return std::make_unique<Border>(i);
    case Kind::video: case Kind::bfm_video: case Kind::maygay_video: case Kind::coinmaster_video: case Kind::ace_matrix: return std::make_unique<VideoScreen>(i);
    case Kind::background: return std::make_unique<Background>(i);
    case Kind::lamp: return std::make_unique<Lamp>(i);
    case Kind::button: return std::make_unique<Button>(i);
    case Kind::reel: return std::make_unique<DrumReel>(i);
    case Kind::band_reel: return std::make_unique<BandReelItem>(i);
    case Kind::disc_reel: return std::make_unique<DiscReelItem>(i);
    case Kind::flip_reel: return std::make_unique<FlipReelItem>(i);
    case Kind::bonus_reel: return std::make_unique<BonusReelItem>(i);
    case Kind::label: return std::make_unique<LabelItem>(i);
    case Kind::check_box: return std::make_unique<CheckBox>(i);
    case Kind::bitmap: return std::make_unique<PlainPicture>(i);
    case Kind::light: return std::make_unique<Light>(i);
    case Kind::seven_segment: return std::make_unique<SevenSegment>(i);
    case Kind::segment_block: return std::make_unique<SegmentBlockItem>(i);
    case Kind::letters: return std::make_unique<LettersItem>(i);
    case Kind::dot_letters: case Kind::epoch_letters: return std::make_unique<DotLettersItem>(i);
    case Kind::matrix_letters: return std::make_unique<MatrixLettersItem>(i);
    case Kind::matrix: return std::make_unique<MatrixItem>(i);
    case Kind::igt: return std::make_unique<WideDisplayItem>(i);
    case Kind::epoch_matrix: return std::make_unique<EpochMatrixItem>(i);
    case Kind::bfm_leds: return std::make_unique<LedColumnsItem>(i);
    case Kind::maygay_matrix: return std::make_unique<MaygayMatrixItem>(i);
    case Kind::plasma: return std::make_unique<PlasmaItem>(i);
    case Kind::ace_video: return std::make_unique<AceMatrixItem>(i);
    case Kind::proconn: return std::make_unique<TextItem>(i);
    case Kind::bfm_letters: return std::make_unique<BfmLettersItem>(i);
    case Kind::new_letters: return std::make_unique<SegmentLettersItem>(i);
    case Kind::colour_light: return std::make_unique<ColourLight>(i);
    case Kind::prism_lamp: return std::make_unique<PrismLamp>(i);
    case Kind::frame: return std::make_unique<Edge>(i);
    default: return nullptr;
    }
}
}
uint32_t window_colour(uint32_t c) {
    if ((c & 0xFFFFFF00) != 0xFF000000) return 0xFF000000 | (c & 0xFF00) | (c >> 16 & 0xFF) | (c & 0xFF) << 16;
    static constexpr uint32_t colours[] = { 0xC8C8C8, 0, 0x99B4D1, 0xBFCDDB, 0xF0F0F0, 0xFFFFFF, 0x646464, 0, 0, 0, 0xB4B4B4, 0xF4F7FC, 0xABABAB, 0x0078D7, 0xFFFFFF, 0xF0F0F0, 0xA0A0A0, 0x6D6D6D, 0, 0x434E54, 0xFFFFFF, 0x696969, 0xE3E3E3, 0, 0xFFFFE1 }; c &= 0xFF;
    return 0xFF000000 | (c < std::size(colours) ? colours[c] : 0);
}
SceneItem::SceneItem(const Item &i) : item(i), place{ i.left, i.top, i.left + i.width, i.top + i.height }, screen(i.width, i.height, 0, DRAW_MIX), visible(i.common.number(7, 1) != 0), cover(i.common.image(0x36), DRAW_MIX, 1), angle((int)i.common.number(8)) {
    if (i.kind == Kind::colour_light || (i.kind == Kind::lamp && i.own.number(0x24)) || (i.kind == Kind::button && i.own.number(0xF)) || (i.kind == Kind::light && i.own.number(5))) light_from = 0; else if (i.kind == Kind::reel && i.own.number(0x1A)) light_from = 5;
    if (angle % 360 == 0) angle = 0;
}
std::string SceneItem::text() const { for (int tag : { 0x3F, 0x28 }) if (auto i = item.common.texts.find(tag); i != item.common.texts.end()) return i->second; return {}; }
std::vector<int> SceneItem::connections(int count) const { return ::connections(item, count); }
uint8_t SceneItem::level(const Outputs &out, const std::vector<int> &numbers, size_t i) const { int n = numbers[i]; if (n < 0) return n == -1 ? 255 : 0; if ((int)i >= light_from) n += out.lights; return n < (int)out.lamp.size() ? out.lamp[(size_t)n] : 0; }
bool SceneItem::lit(const Outputs &out) const { for (int n : connections(20)) if (n == -1 || (n >= 0 && n < (int)out.lamp.size() && out.lamp[(size_t)n])) return true; return false; }
void SceneItem::finish() {
    if (cover) put(screen, cover);
    if (!angle) return;
    double a = angle * 3.14159265358979 / 180, c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a)); int w = screen.width, h = screen.height, tw = (int)std::ceil(w * c + h * s - 1e-6), th = (int)std::ceil(w * s + h * c - 1e-6);
    turned = Paint(tw, th, 0, DRAW_MIX, screen.style.mix); Picture p = screen.picture(); p.style.how = DRAW_COPY; p.style.scale = angle % 90 ? SCALE_LINEAR : SCALE_NEAREST; Transform t{}; transform_clear(&t); t.right = (float)w; t.bottom = (float)h; transform_move(&t, (float)-w / 2, (float)-h / 2); transform_turn(&t, (float)angle, 0, 0); transform_move(&t, (float)tw / 2, (float)th / 2);
    Bitmap b = turned; bitmap_transform(&b, &p, &t, 0); place = { item.left, item.top, item.left + tw, item.top + th };
}
Scene::Scene(const Layout &layout) {
    int w = 0, h = 0; for (const Item &i : layout.items) { if (i.screen) continue; if (i.kind == Kind::background) { w = std::max(w, i.width); h = std::max(h, i.height); } if (auto p = make_item(i)) items.push_back(std::move(p)); else if (std::find(missing.begin(), missing.end(), i.kind) == missing.end()) missing.push_back(i.kind); }
    if (!w || !h) for (auto &i : items) { w = std::max(w, i->place.right); h = std::max(h, i->place.bottom); }
    canvas = Paint(std::clamp(w, 1, 8192), std::clamp(h, 1, 8192), window_colour(FACE)); compose(canvas.all());
}
bool Scene::renew(const std::vector<const Item *> &which, const Outputs &out) {
    for (const Item *w : which) { const auto i = std::find_if(items.begin(), items.end(), [&](const auto &s) { return &s->item == w; }); if (i == items.end() || w->kind == Kind::background) return false; *i = make_item(*w); (*i)->update(out); }
    compose(canvas.all()); return true;
}
void Scene::compose(Rect r) {
    r = rect_overlap(r, canvas.all()); if (rect_empty(&r)) return; Bitmap b = canvas; bitmap_fill(&b, r, window_colour(FACE));
    for (auto &i : items) if (Rect o = rect_overlap(r, i->place); i->visible && !rect_empty(&o)) { b.clip = canvas.all(); i->behind(b); b.clip = r; const Paint &p = i->shown(); if (!p) continue; Picture q = p.picture(); bitmap_put(&b, i->place.left, i->place.top, r, &q.bitmap, p.all(), &q.style); }
}
void Scene::redraw(SceneItem &i) { if (!i.visible) return; compose(i.place); changed.push_back(i.place); }
bool Scene::update(const Outputs &out) { bool any = false; for (auto &i : items) if (i->update(out)) { redraw(*i); any = true; } return any; }
void Scene::press(SceneItem &item, bool down) { item.pressed = down; }
SceneItem *Scene::at(int x, int y) {
    for (size_t n = items.size(); n--;) { SceneItem &i = *items[n]; if (i.visible && (i.item.common.number(0x17) || i.item.common.number(0x19) || i.item.kind == Kind::check_box) && x >= i.place.left && x < i.place.right && y >= i.place.top && y < i.place.bottom) return &i; }
    return nullptr;
}
