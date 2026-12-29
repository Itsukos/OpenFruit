#include "edit.h"
#include <algorithm>
namespace {
// For each kind: its name, a size for new ones, how many lamps it can have, and its settings as "number type name". Types: n number, y yes or no, c colour, w colour of Windows, p picture, t text, f font, and capital letters for those only shown when the item has them. n=16: what it is when the item does not say.
struct Known { Kind kind; const char *name; int width, height, lamps; const char *settings; };
constexpr const char *COMMON = "7 y=1 Shown;8 n Turned, degrees;3F t Text;28 T Text, old kind;27 f Font;36 p Picture on top;15 y Has a key;16 k Key;2A Y Has a second key;2B K Second key;17 y Works an input;18 n Input;19 y Is a coin;49 n Kind of coin;1A N Kind of coin, old list;29 y Only when lit;3C y The other way round;40 y Reversed";
constexpr const char *DIGIT = "1 n=3 Thickness;2 n=1 Space between segments;3 n=10 Edge, left and right;4 n=10 Edge, top and bottom;5 c=FF000000 Background;6 c=FFFF0000 Lit;7 c=FF303030 Not lit;A y 16 segments;8 y=1 Dot on the right;9 y Dot always lit;27 y No dot;B y Uses lamps;1C n Slope;22 n Angle;1E n=75 Corners;1F n=50 Middle;20 n Style;25 n Moved;1D Y All lit for a test;21 Y Dot for a 1;26 Y Segments by their own lamps";
constexpr Known known[] = {
    { Kind::background, "Background", 800, 600, 0, "3 p Picture;1 w=FF00000F Colour;A n Picture from the left;B n Picture from the top;8 y See-through;F Y See-through, new kind" },
    { Kind::lamp, "Lamp", 64, 40, 12, "3 p Picture, off;1 p Picture, lamp 1;2 P Picture, lamp 2;F P Picture, lamp 3;10 P Picture, lamp 4;36 P Picture, lamp 5;37 P Picture, lamp 6;38 P Picture, lamp 7;39 P Picture, lamp 8;46 P Picture, lamp 9;47 P Picture, lamp 10;48 P Picture, lamp 11;49 P Picture, lamp 12;"
        "7 y Uses pictures;17 y Lamps blend;69 y Three lamps that mix colours;6 w=FF00000F Colour, off;4 w=FFFF Colour, lamp 1;5 W Colour, lamp 2;15 W Colour, lamp 3;16 W Colour, lamp 4;32 W Colour, lamp 5;33 W Colour, lamp 6;34 W Colour, lamp 7;35 W Colour, lamp 8;42 W Colour, lamp 9;43 W Colour, lamp 10;44 W Colour, lamp 11;45 W Colour, lamp 12;"
        "A n Shape;C n=10 Shape, corners;B n=6 Shape, points;D n=90 Shape, angle;E n Shape, second angle;6A n=120 Shape, size;6B n Shape, extra;8 y=1 Has a line;9 y No line;25 c=FF000000 Colour of the line;6C y Keep the shape of the picture;24 y Shares lines with digits;"
        "26 t Text, lamp 1;27 T Text, lamp 2;28 T Text, lamp 3;29 T Text, lamp 4;52 T Text, lamp 5;53 T Text, lamp 6;54 T Text, lamp 7;55 T Text, lamp 8;1B T Old text, lamp 1;1C T Old text, lamp 2;1F T Old text, lamp 3;20 T Old text, lamp 4;19 f Font, lamp 1;1A F Font, lamp 2;1D F Font, lamp 3;1E F Font, lamp 4;4E F Font, lamp 5;4F F Font, lamp 6;50 F Font, lamp 7;51 F Font, lamp 8;"
        "21 n Text to the right;22 n Text down;11 P Colours over lamp 1;12 P Colours over lamp 2;13 P Colours over lamp 3;14 P Colours over lamp 4;3A P Picture on lamp 5;3B P Picture on lamp 6;3C P Picture on lamp 7;3D P Picture on lamp 8;4A P Picture on lamp 9;4B P Picture on lamp 10;4C P Picture on lamp 11;4D P Picture on lamp 12" },
    { Kind::button, "Button", 64, 40, 2, "2 c=FFFFFF00 Lit;3 c=FFF0F0F0 Not lit;9 y Two halves;8 c=FFFFFF00 Lit, second half;A y The other way round;1 n Shape;4 y Uses pictures;B p Picture, not lit;C p Picture, lit;D n Text to the right;E n Text down;F y Shares lines with digits" },
    { Kind::label, "Text", 120, 24, 1, "2 y=1 See-through;1 c=FFF0F0F0 Background;1:1C y Only when its lamp is lit" },
    { Kind::bitmap, "Picture", 100, 100, 0, "2 p Picture;1 y See-through;3 n=2 Quality" },
    { Kind::light, "Light", 16, 16, 1, "1 c=FFFF0000 Lit;2 c=FF800000 Not lit;3 n Shape;6 y No line;7 y No shine;5 y Shares lines with digits" },
    { Kind::colour_light, "Light with more colours", 16, 16, 4, "2 c Not lit;3 n Shape;7 y No line;8 y No shine;6 y=1 Shows the brightness;9 c Colour, lamp 1;A c Colour, lamp 2;B c Colour, lamps 1 and 2;C c Colour, lamp 3;D c Colour, lamps 1 and 3;E c Colour, lamps 2 and 3;F c Colour, all" },
    { Kind::prism_lamp, "Prism lamp", 96, 32, 2, "3 p Picture, off;1 p Picture, lamp 1;2 p Picture, lamp 2;4 p Picture on lamp 1;5 p Picture on lamp 2;8 y=1 Upright;7 n Style;A y=1 Has lines;6 n=2 Lines;B n=2 Space;9 n=40 Strength" },
    { Kind::reel, "Reel", 80, 200, 15, "E p Picture of the band;1C p Glass in front;4 n=16 Stops;5 n=96 Steps;3 n Moved, sixteenths of a step;1 n Sensor;2 y Sensor the other way round;6 y Has lamps;13 y Reversed;12 y Sideways;25 n Edge;17 n=6 Quality;20 n Lamps moved;7 y Lamps not reversed;1A y Shares lines with digits;2A n Lights in the dark;29 c=FF000040 Dark colour;"
        "11 n=190 How much is seen;16 y Cut out the background;26 c=FF000000 Background;21 y Glow;27 c=FF000040 Colour of the glow;A n=1 Line in the middle;B n=1 Line at the top;C n=1 Line at the bottom;24 c=FF000000 Colour, middle line;D c=FF000000 Colour, other lines;1E N Order of the lines" },
    { Kind::band_reel, "Band reel", 80, 240, 60, "9 p Picture of the band;1 n=16 Stops;2 n=320 Steps;13 n=5 Symbols seen;3 n Moved;A y=1 Sideways;B y Reversed;6 y Has lamps;C y Cut out the background;19 n Space at the ends;4 n=1 Border;5 c=FF000000 Colour of the border;E n Sensor;F y Sensor the other way round" },
    { Kind::disc_reel, "Disc reel", 200, 200, 64, "E p Picture of the disc;F p Glass in front;1 n=96 Steps;2 n=12 Stops;5 n Edge;7 n Style;98 n=12 Lamps;97 y=1 Has lamps;12 y Reversed;99 n Moved;96 n Sensor;4 y Sensor the other way round;A n Lamps, ring 1;B n Lamps, ring 1, moved;8 n=53 Lamps, ring 1, size;C n Lamps, ring 2;D n Lamps, ring 2, moved;11 n=53 Lamps, ring 2, size;9A y Lamps in one line" },
    { Kind::flip_reel, "Flip reel", 80, 120, 3, "8 p Picture of the cards;1 n=72 Stops;2 n=432 Steps;D n=4 Lines;3 n Moved;6 y Has lamps;4 n=4 Border;5 c=FF000000 Colour of the border" },
    { Kind::bonus_reel, "Bonus reel", 160, 120, 4, "8 p Background;7 p Lamp;3 p Ball 1;4 p Ball 2;5 p Ball 3;6 p Ball 4;1 n=96 Steps;2 n Style" },
    { Kind::seven_segment, "Digit", 32, 48, 16, DIGIT },
    { Kind::segment_block, "Block of digits", 160, 48, 48, "15 n=1 Digits across;14 n=1 Digits down;17 n Space across;16 n Space down;19 n=32 Width of a digit;1A n=48 Height of a digit;1 n=3 Thickness;2 n=1 Space between segments;5 c=FF000000 Background;6 c=FFFF0000 Lit;7 c=FF303030 Not lit;A y 16 segments;8 y=1 Dot on the right;C n Slope;12 n Angle, tenths;1C n Moved, tenths;E n=75 Corners;F n=50 Middle;10 n Style;3 n=64 Narrow part;4 n=78 Low part" },
    { Kind::letters, "Letters", 320, 40, 0, "1 c=FF0000FF Lit;3 n=16 Letters;5 y Not reversed;4 p Picture of the letters" },
    { Kind::new_letters, "Letters, segments", 320, 40, 0, "1 c=FF00FF00 Lit;2 c=FF002300 Not lit;3 c=FF000000 Background;4 n=16 Letters;D n=20 Width of a letter;E n From the left;5 y Not reversed;F y=1 Has dots;C n=1 Style;6 n=2 Thickness;7 n Slope;8 n=5 Edge, left and right;9 n=4 Edge, top and bottom;A n=5 Corners;B n=48 Middle" },
    { Kind::bfm_letters, "Letters, BFM", 320, 40, 0, "1 c=FF00FF00 Lit;2 n=70 Not lit, brightness;4 n=16 Letters;6 y Not reversed;5 p Picture of the letters" },
    { Kind::dot_letters, "Letters, dots", 320, 40, 0, "5 c=FFFFFF00 Lit;6 c=FF002C2C Not lit;7 c=FF000000 Background;1 n=2 Width of a dot;2 n=2 Height of a dot;8 n=1 Space between dots;4 n=2 Space between letters" },
    { Kind::matrix_letters, "Letters, matrix", 320, 40, 0, "4 c=FFFFFF00 Lit;5 c=FF002C2C Not lit;6 c=FF000000 Background;1 n=2 Width of a dot;2 n=2 Height of a dot;7 n=1 Space between dots" },
    { Kind::proconn, "Four lines of text", 320, 100, 0, "2 c=FF00FF00 Lit;3 c=FF000000 Not lit;4 c=FF000000 Background;1 n=3 Size of a dot" },
    { Kind::igt, "Wide dot display, IGT", 400, 48, 0, "4 c=FF00FFFF Lit;3 c=FF002020 Not lit;5 c=FF000000 Background;2 n=2 Size of a dot;1 n=1 Space between dots" },
    { Kind::matrix, "Dot matrix", 456, 148, 0, "2 c=FFFF0000 Lit;3 c=FF000000 Not lit;4 c=FF000000 Background;1 n=7 Size of a dot" },
    { Kind::ace_video, "Dot matrix, Ace", 456, 148, 0, "3 c=FFFF0000 Lit;4 c=FF000000 Not lit;6 c=FF000000 Background;1 n=7 Size of a dot;2 y Reversed;5 y Upside down" },
    { Kind::epoch_matrix, "Dot matrix, Epoch", 300, 250, 0, "3 c=FFFF0000 Lit;7 c=FFAA0000 Lit, second brightness;6 c=FF770000 Lit, third brightness;4 c=FF000000 Not lit;5 c=FF000000 Background;1 n=7 Size of a dot" },
    { Kind::maygay_matrix, "Dot matrix, Maygay", 491, 148, 0, "2 c=FFFF0000 Lit;3 c=FF000000 Not lit;4 c=FF000000 Background;1 n=7 Size of a dot" },
    { Kind::plasma, "Plasma display", 640, 160, 0, "2 c=FFFF8D1C Lit;3 c=FF000000 Not lit;4 c=FF000000 Background;1 n=5 Size of a dot" },
    { Kind::bfm_leds, "Columns of lights, BFM", 117, 46, 0, "4 c=FFFF0000 Lit;5 c=FF000000 Not lit;6 c=FF000000 Background;1 n=4 Width of a dot;2 n=4 Height of a dot;3 n=4 Space;7 n=4 Size of a dot" },
    { Kind::video, "Screen", 640, 480, 0, "" }, { Kind::bfm_video, "Screen, BFM", 640, 480, 0, "" }, { Kind::maygay_video, "Screen, Maygay", 640, 480, 0, "" }, { Kind::coinmaster_video, "Screen, Coinmaster", 640, 480, 0, "" }, { Kind::ace_matrix, "Screen, Ace", 640, 480, 0, "" },
    { Kind::check_box, "Tick box", 100, 20, 0, "1 y Ticked" },
    { Kind::frame, "Frame", 120, 80, 0, "1 y Raised;2 n Shape" },
    { Kind::border, "Border", 120, 80, 0, "1 c=FF000000 Colour outside;5 c=FF000000 Colour inside;2 n=1 Lines;4 n=1 Parts" },
};
const Known *find(Kind kind) { for (const Known &k : known) if (k.kind == kind) return &k; return nullptr; }
void read(std::vector<Property> &to, const Item &item, const char *text, bool own) {
    for (std::string all = text; !all.empty();) {
        const size_t end = all.find(';'); std::string s = all.substr(0, end); all = end == std::string::npos ? "" : all.substr(end + 1); bool mine = own; if (s.starts_with("1:")) { mine = false; s = s.substr(2); }
        const size_t a = s.find(' '), b = s.find(' ', a + 1); std::string type = s.substr(a + 1, b - a - 1); const char t = (char)(type[0] | 32); const int tag = (int)strtoul(s.c_str(), nullptr, 16); const Settings &from = mine ? item.own : item.common;
        if (type[0] < 'a' && !from.numbers.count(tag) && !from.texts.count(tag) && !from.images.count(tag) && !from.fonts.count(tag)) continue;
        const What what = t == 'n' ? What::NUMBER : t == 'y' ? What::YES : t == 'c' ? What::COLOUR : t == 'w' ? What::WINDOW_COLOUR : t == 'p' ? What::PICTURE : t == 't' ? What::TEXT : t == 'f' ? What::FONT : What::KEY;
        to.push_back({ s.substr(b + 1), what, mine, tag, type.size() > 2 ? (uint32_t)strtoul(type.c_str() + 2, nullptr, t == 'c' || t == 'w' ? 16 : 10) : 0 });
    }
}
}
const char *kind_name(Kind kind) {
    if (const Known *k = find(kind)) return k->name;
    switch (kind) { case Kind::epoch_letters: return "Letters, Epoch"; case Kind::bfm_led_columns: return "Lights, BFM"; case Kind::lcd: return "LCD"; case Kind::screen: return "Another window"; case Kind::light_source: return "Light source"; case Kind::astra_matrix: return "Dot matrix, Astra"; default: return "Item"; }
}
const std::vector<Kind> &kinds_to_add() { static const std::vector<Kind> all = [] { std::vector<Kind> v; for (const Known &k : known) v.push_back(k.kind); return v; }(); return all; }
static bool is_reel(Kind k) { return k == Kind::reel || k == Kind::band_reel || k == Kind::disc_reel || k == Kind::flip_reel || k == Kind::bonus_reel; }
Item new_item(Kind kind, const Layout &layout) {
    Item i; i.kind = kind; if (const Known *k = find(kind)) { i.width = k->width; i.height = k->height; } i.common.numbers[7] = 1;
    if (is_reel(kind)) for (bool used = true; used; ) { used = false; for (const Item &o : layout.items) if (is_reel(o.kind) && o.number == i.number) { used = true; i.number++; break; } }
    if (kind == Kind::label || kind == Kind::lamp || kind == Kind::button) i.common.fonts[0x27] = { "Arial", 10, 0, 0, 0 };
    if (kind == Kind::label) i.common.texts[0x3F] = "Text"; if (kind == Kind::button) { i.common.numbers[0x17] = 1; i.common.numbers[0x18] = 0; }
    return i;
}
std::vector<Property> properties(const Item &item) {
    std::vector<Property> p; if (item.kind != Kind::screen) p = { { "Left", What::LEFT, false, 0, 0 }, { "Top", What::TOP, false, 0, 0 }, { "Width", What::WIDTH, false, 0, 0 }, { "Height", What::HEIGHT, false, 0, 0 }, { "Number", What::ITEM_NUMBER, false, 0, 0 } };
    const Known *k = find(item.kind);
    if (k && k->lamps) { const std::vector<int> n = connections(item, k->lamps); int used = 0; for (int i = 0; i < k->lamps; i++) if (n[(size_t)i] != -2) used = i + 1; for (int i = 0; i < std::min(used + 1, k->lamps); i++) p.push_back({ "Lamp " + std::to_string(i + 1), What::LAMP, false, i, (uint32_t)-2 }); }
    if (k) read(p, item, k->settings, true); read(p, item, COMMON, false);
    // Everything else the item has, by its number, so that nothing is hidden.
    for (bool own : { true, false }) {
        const Settings &s = own ? item.own : item.common; const auto shown = [&](int tag) { return (!own && ((tag >= 0x1C && tag <= 0x26) || (tag >= 0x2C && tag <= 0x35) || (tag >= 0x38 && tag <= 0x3A))) || std::any_of(p.begin(), p.end(), [&](const Property &q) { return q.own == own && q.tag == tag && q.what != What::LAMP && q.what < What::LEFT; }); };
        const auto rest = [&](const auto &m, What what) { for (const auto &[tag, v] : m) if (!shown(tag)) { char t[40]; snprintf(t, sizeof t, "Setting %s%02X", own ? "" : "c", (unsigned)tag); p.push_back({ t, what, own, tag, 0 }); } };
        rest(s.numbers, What::NUMBER); rest(s.texts, What::TEXT); rest(s.images, What::PICTURE); rest(s.fonts, What::FONT); rest(s.blocks, What::BLOCK);
    }
    return p;
}
static int lamps_of(const Item &item) { const Known *k = find(item.kind); return k ? k->lamps : 0; }
uint32_t property_value(const Item &i, const Property &p) {
    switch (p.what) { case What::LEFT: return (uint32_t)i.left; case What::TOP: return (uint32_t)i.top; case What::WIDTH: return (uint32_t)i.width; case What::HEIGHT: return (uint32_t)i.height; case What::ITEM_NUMBER: return (uint32_t)i.number;
    case What::LAMP: return (uint32_t)connections(i, std::max(lamps_of(i), p.tag + 1))[(size_t)p.tag]; default: return (p.own ? i.own : i.common).number(p.tag, p.usual); }
}
void set_property(Item &i, const Property &p, uint32_t v) {
    const int size = std::clamp((int)v, 1, 8192);
    switch (p.what) { case What::LEFT: i.left = (int)v; break; case What::TOP: i.top = (int)v; break; case What::WIDTH: i.width = size; break; case What::HEIGHT: i.height = size; break; case What::ITEM_NUMBER: i.number = (int)v; break;
    case What::LAMP: { auto n = connections(i, std::max(lamps_of(i), p.tag + 1)); n[(size_t)p.tag] = (int)v; connect(i, n); break; } default: (p.own ? i.own : i.common).numbers[p.tag] = v; }
}
std::vector<int> connections(const Item &item, int count) {
    std::vector<int> n((size_t)count, -2); const Settings &s = item.common; auto read = [](const Bytes &b, size_t i) { return i * 4 + 4 <= b.size() ? (int)(b[i * 4] | b[i * 4 + 1] << 8 | b[i * 4 + 2] << 16 | (uint32_t)b[i * 4 + 3] << 24) : -2; };
    for (int t = 0; t < 5; t++) { if (auto i = s.numbers.find(0x1D + t); t < count && i != s.numbers.end()) n[(size_t)t] = (int)i->second; if (auto i = s.numbers.find(0x2C + t); t + 5 < count && i != s.numbers.end()) n[(size_t)t + 5] = (int)i->second; }
    auto numbers = s.blocks.find(0x39), places = s.blocks.find(0x3A); if (numbers == s.blocks.end()) return n;
    const size_t saved = numbers->second.size() / 4; std::vector<int> v((size_t)count, -2);
    if (places != s.blocks.end() && read(places->second, 0) != -1) { for (size_t i = 0; i < saved; i++) if (int k = read(places->second, i); k >= 0 && k < count) v[(size_t)k] = read(numbers->second, i); }
    else if (item.kind == Kind::band_reel && saved == 20) { for (size_t i = 0; i < 20 && i / 5 + i < v.size(); i++) v[i / 5 + i] = read(numbers->second, i); }
    else for (size_t i = 0; i < saved && i < v.size(); i++) v[i] = read(numbers->second, i);
    return v;
}
void connect(Item &item, const std::vector<int> &numbers) {
    Bytes n, places; const auto put = [](Bytes &b, uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> 8 * i)); }; for (size_t i = 0; i < numbers.size(); i++) { put(n, (uint32_t)numbers[i]); put(places, (uint32_t)i); }
    Settings &s = item.common; for (int t = 0; t < 5; t++) { s.numbers.erase(0x1D + t); s.numbers.erase(0x2C + t); } s.numbers[0x38] = (uint32_t)numbers.size(); s.blocks[0x39] = std::move(n); s.blocks[0x3A] = std::move(places);
}

/* ---- Changes ---- */
void Editing::keep(Step s) {
    if (fresh) { fresh = false; if (saved > done.size()) saved = (size_t)-1; undone.clear(); done.emplace_back(); if (done.size() > MOST) { done.erase(done.begin()); saved = saved && saved != (size_t)-1 ? saved - 1 : (size_t)-1; } }
    done.back().push_back(std::move(s));
}
Item &Editing::change(size_t i) { keep({ Step::CHANGED, i, 0, layout.items[i] }); return layout.items[i]; }
static void swap_places(Item &a, Item &b) { std::swap(a.left, b.left); std::swap(a.top, b.top); std::swap(a.width, b.width); std::swap(a.height, b.height); }
void Editing::place(size_t i, int left, int top, int width, int height) { Item &t = layout.items[i], old; swap_places(old, t); t.left = left; t.top = top; t.width = std::clamp(width, 1, 8192); t.height = std::clamp(height, 1, 8192); keep({ Step::PLACED, i, 0, std::move(old) }); }
void Editing::add(size_t at, Item item) { layout.items.insert(layout.items.begin() + (ptrdiff_t)at, std::move(item)); keep({ Step::ADDED, at, 0, {} }); }
void Editing::remove(size_t i) { Item old = std::move(layout.items[i]); layout.items.erase(layout.items.begin() + (ptrdiff_t)i); keep({ Step::REMOVED, i, 0, std::move(old) }); }
static void shift(std::vector<Item> &v, size_t from, size_t to) { const auto b = v.begin(); if (from < to) std::rotate(b + (ptrdiff_t)from, b + (ptrdiff_t)from + 1, b + (ptrdiff_t)to + 1); else std::rotate(b + (ptrdiff_t)to, b + (ptrdiff_t)from, b + (ptrdiff_t)from + 1); }
void Editing::move(size_t from, size_t to) { if (from == to) return; shift(layout.items, from, to); keep({ Step::MOVED, from, to, {} }); }
void Editing::turn_round(Layout &l, Step &s) {                                          // does the opposite, and becomes the step that undoes that
    const auto at = l.items.begin() + (ptrdiff_t)s.at;
    switch (s.what) {
    case Step::CHANGED: std::swap(*at, s.item); break; case Step::PLACED: swap_places(*at, s.item); break;
    case Step::ADDED: s.item = std::move(*at); l.items.erase(at); s.what = Step::REMOVED; break; case Step::REMOVED: l.items.insert(at, std::move(s.item)); s.item = {}; s.what = Step::ADDED; break;
    case Step::MOVED: shift(l.items, s.to, s.at); std::swap(s.at, s.to); break;
    }
}
bool Editing::back(std::vector<Steps> &from, std::vector<Steps> &to) {
    fresh = true; if (from.empty()) return false; Steps s = std::move(from.back()); from.pop_back(); std::reverse(s.begin(), s.end()); for (Step &k : s) turn_round(layout, k); to.push_back(std::move(s)); return true;
}
