#include "layout.h"
#include <cstring>
static uint32_t word(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
struct Reader {
    std::span<const uint8_t> from; size_t at = 0; bool good = true;
    const uint8_t *take(size_t n) { static const uint8_t none[8] = {}; if (n > from.size() - at) { good = false; at = from.size(); return none; } const uint8_t *p = from.data() + at; at += n; return p; }
    uint32_t number(int n) { const uint8_t *p = take(n); return n == 4 ? word(p) : n == 2 ? p[0] | p[1] << 8 : p[0]; }
    Bytes block(size_t n) { const uint8_t *p = take(n); return good ? Bytes(p, p + n) : Bytes(); }
};
static void put(std::string &s, uint32_t c) { if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } else { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } }
static std::string text(Reader &r, int bytes_each) { uint32_t n = r.number(4); std::string s; if (n > 0x100000) { r.good = false; return s; } while (n-- && r.good) if (uint32_t c = r.number(bytes_each)) put(s, c); return s; }

// A Windows bitmap file. Most have 32 bits a pixel, but older layouts also have others.
static Image picture(Reader &r) {
    size_t start = r.at; const uint8_t *h = r.take(0x36); Image im; if (!r.good || h[0] != 'B' || h[1] != 'M') { r.good = false; return im; }
    uint32_t data = word(h + 10), header = word(h + 14), packing = word(h + 30), colours = word(h + 46); int w = (int)word(h + 18), tall = (int)word(h + 22), bits = h[28]; bool up = tall > 0; if (tall < 0) tall = -tall;
    if (w <= 0 || tall <= 0) return im;                                     // an empty picture
    if (w > 0x8000 || tall > 0x8000 || (packing && packing != 3) || header < 40) { r.good = false; return im; }
    uint32_t palette[256] = {}; if (bits <= 8) { r.at = start + 14 + header; if (!colours || colours > 256) colours = 1u << bits; for (uint32_t i = 0; i < colours; i++) palette[i] = r.number(4) & 0xFFFFFF; }
    if (bits != 32 || packing) r.at = start + data;
    size_t line = ((size_t)w * bits + 31) / 32 * 4; const uint8_t *p = r.take(line * tall); if (!r.good) return im;
    im.width = w; im.height = tall; im.pixels.resize((size_t)w * tall);
    for (int y = 0; y < tall; y++) {
        const uint8_t *q = p + line * (up ? tall - 1 - y : y); uint32_t *to = &im.pixels[(size_t)y * w];
        for (int x = 0; x < w; x++) switch (bits) {
            case 32: to[x] = word(q + 4 * x); break;
            case 24: to[x] = 0xFF000000 | q[3 * x + 2] << 16 | q[3 * x + 1] << 8 | q[3 * x]; break;
            case 16: { uint32_t v = q[2 * x] | q[2 * x + 1] << 8; auto five = [](uint32_t c) { return (c & 31) << 3 | (c & 31) >> 2; }; to[x] = 0xFF000000 | (packing ? five(v >> 11) << 16 | (v >> 5 & 63) << 10 | (v >> 9 & 3) << 8 | five(v) : five(v >> 10) << 16 | five(v >> 5) << 8 | five(v)); break; }
            case 8: to[x] = 0xFF000000 | palette[q[x]]; break;
            case 4: to[x] = 0xFF000000 | palette[x & 1 ? q[x / 2] & 15 : q[x / 2] >> 4]; break;
            case 1: to[x] = 0xFF000000 | palette[q[x / 8] >> (7 - x % 8) & 1]; break;
            default: r.good = false; return im;
        }
    }
    return im;
}
static Font font(Reader &r) { Font f; uint32_t n = r.number(4); if (n > 256) { r.good = false; return f; } while (n--) if (uint8_t c = (uint8_t)r.number(1)) put(f.name, c); f.size = (int)r.number(4); f.charset = (int)r.number(1); f.colour = r.number(4); f.style = (int)r.number(1); return f; }

// What follows each number: 1 and 4 a number of so many bytes, B a picture, F a font, s and w a text of bytes or 16-bit letters, a other letter a block. "from-to:what"
struct Rule { int first, last; char what; };
static const std::vector<Rule> common_rules = { {6, 6, '4'}, {7, 7, '1'}, {8, 8, '4'}, {9, 0xC, '1'}, {0x15, 0x15, '1'}, {0x16, 0x16, '4'}, {0x17, 0x17, '1'}, {0x18, 0x18, '4'}, {0x19, 0x19, '1'}, {0x1A, 0x1A, '4'}, {0x1C, 0x26, '4'}, {0x27, 0x27, 'F'}, {0x28, 0x28, 's'}, {0x29, 0x2A, '1'},
    {0x2B, 0x35, '4'}, {0x36, 0x36, 'B'}, {0x37, 0x38, '4'}, {0x39, 0x3A, 'L'}, {0x3B, 0x3B, '4'}, {0x3C, 0x3C, '1'}, {0x3E, 0x3E, '1'}, {0x3F, 0x3F, 'w'}, {0x40, 0x40, '1'}, {0x48, 0x4A, '4'}, {0x4B, 0x4C, '1'} };
static const std::map<int, std::vector<Rule>> own_rules = {
    { 0x01, { {1, 2, '4'}, {3, 3, 'B'}, {4, 5, '4'}, {6, 6, '1'}, {7, 7, '4'}, {8, 8, '1'}, {9, 0xB, '4'}, {0xC, 0xC, 'B'}, {0xD, 0xF, '1'} } },
    { 0x03, { {1, 1, '4'}, {2, 2, '1'}, {3, 5, '4'}, {6, 7, '1'}, {8, 8, '4'}, {9, 9, '1'}, {0xA, 0xD, '4'}, {0xE, 0x10, 'B'}, {0x11, 0x11, '4'}, {0x12, 0x13, '1'}, {0x14, 0x15, '4'}, {0x16, 0x16, '1'}, {0x17, 0x17, '4'}, {0x18, 0x18, '1'}, {0x19, 0x19, 'B'}, {0x1A, 0x1A, '1'}, {0x1B, 0x1B, '4'}, {0x1C, 0x1C, 'B'}, {0x1D, 0x1D, '1'}, {0x1E, 0x20, '4'}, {0x21, 0x21, '1'}, {0x22, 0x27, '4'}, {0x28, 0x28, 'B'}, {0x29, 0x2A, '1'} } },
    { 0x04, { {1, 3, 'B'}, {4, 6, '4'}, {7, 9, '1'}, {0xA, 0xE, '4'}, {0xF, 0x14, 'B'}, {0x15, 0x16, '4'}, {0x17, 0x18, '1'}, {0x19, 0x1A, 'F'}, {0x1B, 0x1C, 's'}, {0x1D, 0x1E, 'F'}, {0x1F, 0x20, 's'}, {0x21, 0x22, '4'}, {0x23, 0x24, '1'}, {0x25, 0x25, '4'}, {0x26, 0x29, 'w'}, {0x2A, 0x31, 'S'}, {0x32, 0x35, '4'}, {0x36, 0x3D, 'B'}, {0x3E, 0x41, 'S'}, {0x42, 0x45, '4'}, {0x46, 0x4D, 'B'}, {0x4E, 0x51, 'F'}, {0x52, 0x55, 'w'}, {0x56, 0x59, 'S'}, {0x5A, 0x5A, 'B'}, {0x5B, 0x5B, 'S'}, {0x5C, 0x68, 'M'}, {0x69, 0x69, '1'}, {0x6A, 0x6B, '4'}, {0x6C, 0x6C, '1'} } },
    { 0x05, { {1, 3, '4'}, {4, 4, '1'}, {5, 7, 'B'}, {8, 8, '4'}, {9, 0xA, '1'}, {0xB, 0xC, 'B'}, {0xD, 0xE, '4'}, {0xF, 0xF, '1'} } },
    { 0x06, { {1, 3, '4'}, {4, 4, '1'}, {5, 8, '4'}, {0xA, 0xD, '4'}, {0xE, 0x10, 'B'}, {0x11, 0x11, '4'}, {0x12, 0x12, '1'}, {0x13, 0x32, '4'}, {0x33, 0x33, 'B'}, {0x34, 0x53, '4'}, {0x54, 0x55, 'B'}, {0x56, 0x96, '4'}, {0x97, 0x97, '1'}, {0x98, 0x99, '4'}, {0x9A, 0x9A, '1'}, {0x9B, 0x9B, '4'} } },
    { 0x07, { {1, 3, '4'}, {4, 4, 'B'}, {5, 5, '1'} } },
    { 0x08, { {1, 5, '4'}, {6, 6, '1'}, {7, 9, 'B'}, {0xA, 0xC, '1'}, {0xD, 0xD, 'B'}, {0xE, 0xE, '4'}, {0xF, 0x12, '1'}, {0x13, 0x14, '4'}, {0x15, 0x15, '1'}, {0x16, 0x16, 'B'}, {0x17, 0x18, '1'}, {0x19, 0x19, '4'} } },
    { 0x09, { {1, 2, '4'} } }, { 0x0A, { {1, 1, '4'}, {2, 2, '1'} } }, { 0x0B, { {1, 1, '1'}, {2, 2, 'B'}, {3, 3, '4'}, {4, 4, '1'}, {5, 5, '4'}, {6, 6, '1'}, {7, 8, '4'} } }, { 0x0C, { {1, 4, '4'}, {5, 5, 'B'}, {6, 6, '1'} } }, { 0x0D, { {1, 4, '4'} } },
    { 0x0E, { {1, 7, '4'}, {8, 0xB, '1'}, {0xC, 0x1C, '4'}, {0x1D, 0x1D, '1'}, {0x1E, 0x1F, '4'}, {0x20, 0x21, '1'}, {0x22, 0x23, '4'}, {0x24, 0x24, '1'}, {0x25, 0x25, '4'}, {0x26, 0x27, '1'} } },
    { 0x0F, { {1, 1, '1'}, {2, 6, '4'} } }, { 0x10, { {1, 1, '4'}, {2, 2, '1'}, {3, 4, '4'}, {5, 5, '1'}, {6, 6, '4'} } }, { 0x11, { {1, 4, '4'} } }, { 0x12, { {1, 4, '4'}, {5, 7, '1'} } }, { 0x13, { {1, 8, '4'} } }, { 0x14, { {1, 1, '1'} } }, { 0x15, { {1, 7, '4'} } }, { 0x16, { {1, 9, '4'} } },
    { 0x19, { {1, 4, '4'}, {5, 5, '1'}, {6, 0xB, '4'}, {0xC, 0xC, '1'}, {0xD, 0xE, '4'}, {0xF, 0xF, '1'} } }, { 0x1A, { {1, 7, '4'} } }, { 0x1B, { {1, 2, '4'}, {3, 3, 'B'}, {4, 5, '4'}, {6, 7, 'S'}, {8, 8, '4'} } },
    { 0x1C, { {1, 7, '4'}, {8, 8, '1'}, {9, 9, 'D'}, {0xA, 0xA, '1'}, {0xB, 0xB, 'D'}, {0xC, 0xC, '4'}, {0xD, 0xD, 'D'}, {0xE, 0xF, '4'}, {0x10, 0x10, '1'}, {0x11, 0x11, 'D'}, {0x12, 0x12, '4'}, {0x13, 0x13, 'D'}, {0x14, 0x1A, '4'}, {0x1B, 0x1B, 'E'}, {0x1C, 0x1C, '4'}, {0x1D, 0x1D, 'D'} } },
    { 0x1F, { {1, 2, '4'} } }, { 0x20, { {1, 5, '4'} } }, { 0x21, { {1, 1, '1'} } }, { 0x22, { {1, 1, '4'}, {2, 2, '1'}, {3, 7, '4'} } }, { 0x23, { {1, 4, '4'} } }, { 0x24, { {1, 5, '4'} } }, { 0x25, { {1, 7, '4'} } }, { 0x26, { {1, 4, '4'}, {5, 8, '1'}, {9, 0xF, '4'} } },
    { 0x27, { {1, 2, '4'}, {3, 8, 'B'} } }, { 0x28, { {1, 1, '4'}, {2, 2, '1'} } }, { 0x29, { {1, 5, 'B'}, {6, 7, '4'}, {8, 8, '1'}, {9, 9, '4'}, {0xA, 0xA, '1'}, {0xB, 0xB, '4'} } }, { 0x2A, { {0x41, 0x45, '4'}, {0x46, 0x46, 'w'}, {0x47, 0x47, '1'} } }, { 0x2B, { {1, 1, 'B'}, {2, 2, '4'} } }, { 0x2C, { {1, 4, '4'} } },
    { 0x2D, { {1, 5, '4'}, {6, 6, '1'}, {7, 8, 'B'}, {9, 9, '1'}, {0xA, 0xA, 'B'}, {0xB, 0xC, '1'}, {0xD, 0xD, '4'}, {0xE, 0xE, 'B'} } }, { 0x2E, { {1, 4, '4'} } }, { 0x2F, { {1, 1, '4'}, {2, 2, '1'} } } };

char setting_type(Kind kind, bool own, int tag) { const auto it = own_rules.find((int)kind); if (own && it == own_rules.end()) return 0; for (const Rule &q : own ? it->second : common_rules) if (tag >= q.first && tag <= q.last) return q.what; return 0; }
static bool settings(Reader &r, const std::vector<Rule> &rules, Settings &s, std::string &why) {
    while (r.good) {
        int tag = (int)r.number(1); if (!tag) return r.good;
        char what = 0; for (const Rule &q : rules) if (tag >= q.first && tag <= q.last) what = q.what;
        switch (what) {
        case '1': case '4': s.numbers[tag] = r.number(what - '0'); break;
        case 'B': s.images[tag] = picture(r); break;
        case 'F': s.fonts[tag] = font(r); break;
        case 's': case 'w': s.texts[tag] = text(r, what == 's' ? 1 : 2); break;
        case 'L': s.blocks[tag] = r.block((size_t)s.number(0x38) * 4); break;    // as many as setting 38 says
        case 'S': s.blocks[tag] = r.block(0x10); break;
        case 'M': s.blocks[tag] = r.block(0x18); break;
        case 'D': s.blocks[tag] = r.block(0x30); break;
        case 'E': s.blocks[tag] = r.block(0x600); break;
        default: why = "an item has an unknown setting " + std::to_string(tag); return false;
        }
    }
    return false;
}
bool read_layout(std::span<const uint8_t> file, Layout &layout, std::string &why) {
    Bytes all = unpack_layout(file, why); if (all.empty()) return false;
    Reader r{ all }; why = "it is damaged";
    // First the settings of the machine, until number FFFFFFFF. 43 to 45 are lists of names, which count on from 4300.
    while (r.good) {
        uint32_t tag = r.number(4), n = r.number(4); if (tag == 0xFFFFFFFF) break;
        layout.machine[(int)tag] = r.block(n);
        if (tag >= 0x43 && tag <= 0x45) { int from = 0x4300 + 8 * ((int)tag - 0x43), names = tag == 0x45 ? 4 : 8; layout.machine[from] = layout.machine[(int)tag]; for (int i = 1; i < names; i++) { n = r.number(4); layout.machine[from + i] = r.block(n); } }
    }
    while (r.good && r.at < all.size()) {
        int kind = (int)r.number(4); uint32_t size = r.number(4) - 8; if (!r.good || size > all.size() - r.at) return false;      // the size counts these 8 bytes too
        Reader part{ std::span(all).subspan(r.at, size) }; r.at += size; Item item; item.kind = (Kind)kind; auto rules = own_rules.find(kind);
        if (rules == own_rules.end()) { why = "it has an unknown kind of item, " + std::to_string(kind); return false; }
        if (kind != 0x2A) {
            for (int tag = 0; tag != 5 && part.good;) { tag = (int)part.number(1); int v = (int)part.number(4); switch (tag) { case 1: item.left = v; break; case 2: item.top = v; break; case 3: item.height = v; break; case 4: item.width = v; break; case 5: item.number = v; break; case 0x3D: item.screen = v; break; default: part.good = false; } }
            if (!settings(part, common_rules, item.common, why)) { why += " in an item of kind " + std::to_string(kind) + ", common"; return false; }
        }
        if (!settings(part, rules->second, item.own, why)) { why += " in an item of kind " + std::to_string(kind); return false; }
        layout.items.push_back(std::move(item));
    }
    if (r.good) why.clear();
    return r.good;
}

/* ---- Writing ---- */
struct Writer {
    Bytes to; void number(uint32_t v, int n = 4) { for (int i = 0; i < n; i++) to.push_back((uint8_t)(v >> 8 * i)); } void block(const Bytes &b) { to.insert(to.end(), b.begin(), b.end()); }
    void text(const std::string &s, int bytes_each) {
        std::vector<uint32_t> c; for (size_t i = 0; i < s.size();) { const uint8_t b = (uint8_t)s[i]; const int n = b < 0x80 ? 1 : b < 0xE0 ? 2 : 3; uint32_t v = n == 1 ? b : b & (0xFF >> (n + 1)); for (int k = 1; k < n && i + (size_t)k < s.size(); k++) v = v << 6 | ((uint8_t)s[i + (size_t)k] & 63); i += (size_t)n; c.push_back(v); }
        number((uint32_t)c.size()); for (uint32_t v : c) number(bytes_each == 1 && v > 255 ? '?' : v, bytes_each);
    }
    void picture(const Image &p) {
        const uint32_t size = (uint32_t)p.pixels.size() * 4; to.push_back('B'); to.push_back('M'); number(0x36 + size); number(0); number(0x36); number(40); number((uint32_t)p.width); number((uint32_t)-p.height); number(1, 2); number(32, 2); number(0); number(size); for (int i = 0; i < 4; i++) number(0);
        const size_t at = to.size(); to.resize(at + size); for (size_t i = 0; i < p.pixels.size(); i++) for (int k = 0; k < 4; k++) to[at + i * 4 + (size_t)k] = (uint8_t)(p.pixels[i] >> 8 * k);
    }
    void settings(const Settings &s, Kind kind, bool own) {
        for (int tag = 1; tag < 256; tag++) {
            const char what = setting_type(kind, own, tag); const auto known = [&](const auto &m) { return m.find(tag) != m.end(); };
            switch (what) {
            case 0: break; case '1': case '4': if (known(s.numbers)) { number((uint32_t)tag, 1); number(s.number(tag), what - '0'); } break;
            case 'B': if (known(s.images)) { number((uint32_t)tag, 1); picture(s.images.at(tag)); } break; case 's': case 'w': if (known(s.texts)) { number((uint32_t)tag, 1); text(s.texts.at(tag), what == 's' ? 1 : 2); } break;
            case 'F': if (known(s.fonts)) { const Font &f = s.fonts.at(tag); number((uint32_t)tag, 1); text(f.name, 1); number((uint32_t)f.size); number((uint32_t)f.charset, 1); number(f.colour); number((uint32_t)f.style, 1); } break;
            default: if (known(s.blocks)) { number((uint32_t)tag, 1); block(s.blocks.at(tag)); }
            }
        }
        number(0, 1);
    }
};
Bytes write_layout(const Layout &layout) {
    Writer w; const auto sized = [&](const Bytes &b) { w.number((uint32_t)b.size()); w.block(b); };
    for (const auto &[tag, b] : layout.machine) if (tag >= 0 && tag < 0x4300) { w.number((uint32_t)tag); sized(b); if (tag >= 0x43 && tag <= 0x45) for (int i = 1; i < (tag == 0x45 ? 4 : 8); i++) { const auto n = layout.machine.find(0x4300 + 8 * (tag - 0x43) + i); sized(n == layout.machine.end() ? Bytes() : n->second); } }
    w.number(0xFFFFFFFF); w.number(0);
    for (const Item &i : layout.items) {
        Writer p; if (i.kind != Kind::screen) { const std::pair<int, int> place[6] = { { 1, i.left }, { 2, i.top }, { 3, i.height }, { 4, i.width }, { 0x3D, i.screen }, { 5, i.number } }; for (auto [tag, v] : place) { p.number((uint32_t)tag, 1); p.number((uint32_t)v); } p.settings(i.common, i.kind, false); }
        p.settings(i.own, i.kind, true); w.number((uint32_t)i.kind); w.number((uint32_t)p.to.size() + 8); w.block(p.to);
    }
    return pack_layout(w.to);
}
