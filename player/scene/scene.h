// The picture of a machine: draws the items of a layout, and draws again what changes when the machine runs.
#pragma once
#include "../layout/layout.h"
#include "../machine/machine.h"
extern "C" {
#include "../../src/draw/bitmap.h"
}
struct Paint {                                                                          // a picture and how it goes on others
    std::vector<uint32_t> pixels; int width = 0, height = 0; DrawStyle style{ DRAW_COPY, MIX_BLEND, 255, SCALE_NEAREST, nullptr, nullptr };
    Paint() = default; Paint(int w, int h, uint32_t colour, int how = DRAW_COPY, int mix = MIX_BLEND) { style.how = how; style.mix = mix; size(w, h, colour); }
    Paint(const Image *i, int how, int scale = SCALE_NEAREST) { style.how = how; style.scale = scale; if (i) { pixels = i->pixels; width = i->width; height = i->height; } }
    void size(int w, int h, uint32_t colour) { width = w > 0 ? w : 0; height = h > 0 ? h : 0; pixels.assign((size_t)width * (size_t)height, colour); }
    explicit operator bool() const { return !pixels.empty(); }
    Rect all() const { return { 0, 0, width, height }; }
    operator Bitmap() { return { pixels.data(), width, height, all() }; }
    Picture picture() const { return { { const_cast<uint32_t *>(pixels.data()), width, height, all() }, style }; }
};
uint32_t window_colour(uint32_t colour);                                                // 0xFF0000nn: one of the colours of Windows. ARGB

class SceneItem {
public:
    explicit SceneItem(const Item &i); virtual ~SceneItem() = default;
    virtual bool update(const Outputs &out) { (void)out; return false; }                // true if it looks different now
    virtual void behind(Bitmap &canvas) { (void)canvas; }                               // for items that need to know what they are on top of
    const Item &item; Rect place; Paint screen, turned; bool visible = true, pressed = false;
    bool lit(const Outputs &out) const;                                                 // true if any of its lamps is on
    void finish();                                                                      // after every change: puts the picture on top, and turns it
    const Paint &shown() const { return angle ? turned : screen; }
protected:
    int width() const { return item.width; } int height() const { return item.height; }
    uint32_t own(int tag, uint32_t missing = 0) const { return item.own.number(tag, missing); }
    uint32_t common(int tag, uint32_t missing = 0) const { return item.common.number(tag, missing); }
    int number(int tag, int missing = 0) const { return (int)item.own.number(tag, (uint32_t)missing); }
    std::vector<int> connections(int count) const;                                      // the numbers of the lamps or digits. -1: always on, -2: none
    int light_from = 1 << 30; uint8_t level(const Outputs &out, const std::vector<int> &numbers, size_t i) const;      // brightness of its lamp i. Those from light_from on use the numbers of lights that share lines with digits
    std::string text() const; Paint cover; int angle = 0;
};
class Scene {
public:
    explicit Scene(const Layout &layout);
    bool renew(const std::vector<const Item *> &which, const Outputs &out);               // for the editor: these items have changed. False if everything has to be made again
    bool update(const Outputs &out);                                                    // true if anything changed
    void press(SceneItem &item, bool down);
    SceneItem *at(int x, int y);                                                        // the item with an input at this place
    Paint canvas; std::vector<std::unique_ptr<SceneItem>> items; std::vector<Rect> changed; std::vector<Kind> missing;      // changed: since the player last emptied it
private:
    void compose(Rect r); void redraw(SceneItem &item);
};
// Supplied by the part for the system the player runs on.
struct Writing { bool centre = true, wrap = true, outside = false, measure = false; };
int write_text(Bitmap *to, const Font &font, const std::string &text, Rect &place, Writing how, int height = 0);         // returns the height. height: of the letters, instead of the size of the font
