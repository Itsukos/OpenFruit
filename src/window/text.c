#include "text.h"
#include "paper.h"
int window_text(Bitmap *to, void *font, int colour, const uint16_t *text, Rect *place, unsigned how) {
    uint32_t dot = 0; Bitmap nothing = { &dot, 1, 1, { 0, 0, 1, 1 } }; Paper paper; if (how & TEXT_MEASURE) to = &nothing;
    if (!paper_open(&paper, to)) return 0;
    Handle dc = paper.dc, old = SelectObject(dc, font); SetBkMode(dc, TRANSPARENT); SetTextColor(dc, colour < 0 ? GetSysColor(colour & 0xFF) : (uint32_t)colour);
    int height = DrawTextW(dc, text, -1, place, how); SelectObject(dc, old); paper_close(&paper, to); return height;
}
void *window_font(void *font, int height) { int f[23] = { 0 }; GetObjectW(font, sizeof f, f); f[0] = height; f[1] = 0; return CreateFontIndirectW(f); }      /* LOGFONTW starts with the height and width */
void window_font_done(void *font) { DeleteObject(font); }
void *window_font_new(const WindowFont *font) { return CreateFontIndirectW(font); }
