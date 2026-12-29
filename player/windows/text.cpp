// Writes text with the fonts of Windows.
#include "../scene/scene.h"
extern "C" {
#include "../../src/window/text.h"
}
static std::u16string wide(const std::string &s) {
    std::u16string w; for (size_t i = 0; i < s.size();) { unsigned char c = (unsigned char)s[i]; int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; uint32_t v = n == 1 ? c : c & (0xFF >> (n + 1)); for (int k = 1; k < n && i + (size_t)k < s.size(); k++) v = v << 6 | ((unsigned char)s[i + (size_t)k] & 63); i += (size_t)n; if (v > 0xFFFF) { v -= 0x10000; w += (char16_t)(0xD800 | v >> 10); v = 0xDC00 | (v & 0x3FF); } w += (char16_t)v; }
    return w;
}
int write_text(Bitmap *to, const Font &font, const std::string &text, Rect &place, Writing how, int height) {
    WindowFont f{};
    f.height = height ? height : font.size < 0 ? font.size : -(font.size * 96 + 36) / 72; f.weight = font.style & 1 ? 700 : 400; f.italic = (uint8_t)(font.style >> 1 & 1); f.underline = (uint8_t)(font.style >> 2 & 1); f.strike = (uint8_t)(font.style >> 3 & 1); f.charset = (uint8_t)font.charset;
    std::u16string name = wide(font.name); for (size_t i = 0; i < 31 && i < name.size(); i++) f.name[i] = name[i];
    void *h = window_font_new(&f); std::u16string t = wide(text); unsigned flags = how.centre ? TEXT_CENTRE : TEXT_LEFT; if (how.wrap) flags |= TEXT_WRAP; if (how.outside) flags |= TEXT_OUTSIDE; if (how.measure) flags |= TEXT_MEASURE;
    int tall = window_text(to, h, (int)font.colour, (const uint16_t *)t.c_str(), &place, flags); window_font_done(h); return tall;
}
