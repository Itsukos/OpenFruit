/* The window for choosing and starting games. Sizes are in units of 1/96 inch, so it is sharp on every screen. */
#include "library.h"
#include "../player/windows/about.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cwctype>
#include <deque>
#include <memory>
#include <set>
#include <thread>
#include <unordered_map>
#include <windowsx.h>
#include <commctrl.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
using namespace D2D1; using std::wstring;
template <class T> void drop(T *&p) { if (p) { p->Release(); p = nullptr; } }

/* ---- Look ---- */
enum : UINT32 { GROUND = 0x191512, RAIL = 0x120F0D, CARD = 0x272019, RAISED = 0x332A22, LINE = 0x43382E, TEXT = 0xF6EEE3, QUIET = 0xB5A796, CHERRY = 0xD8273A, CHERRY_LIT = 0xEE3D4F, AMBER = 0xFFB62E, REEL = 0xF3EADB, INK = 0x231A14 };
const float RAIL_W = 244, TOP = 92, EDGE = 28, GAP = 20, MIN_CARD = 168, NAME_H = 66, ROW = 36, RAIL_TOP = 84, RAIL_BOTTOM = 100;
enum { SCANNED = WM_APP, COVER_READY, STARTED, FAILED, ENDED, COVER_TAKEN, EDITING };
enum View { ALL, FAVOURITES, RECENT, MACHINE, ABOUT };
enum Sort { BY_NAME, BY_PLAYED, BY_MACHINE };
enum Part { NOTHING, PART_CARD, PART_PLAY, PART_HEART, PART_RAIL, PART_SORT, PART_FOLDER, PART_ABOUT, PART_LICENCES, PART_WEBSITE, PART_CHOOSE, PART_BAR, PART_TOAST };
struct Hit { Part part = NOTHING; int index = -1; bool operator==(const Hit &o) const { return part == o.part && index == o.index; } };
struct RailRow { View view; wstring machine, label; int count; };
struct Pixels { UINT w = 0, h = 0; std::vector<uint8_t> data; };
struct Running { wstring file; ULONGLONG since; };

static HWND window, edit; static Library library; static std::vector<int> shown; static std::vector<RailRow> rail;
static View view = ALL; static Sort sort_by = BY_NAME; static wstring machine, search, toast; static bool toast_bad, scanning, animations = true, offscreen, cannot_read; static ULONGLONG toast_end;
static int selected = -1; static float scroll, scroll_to, rail_scroll, width = 1200, height = 800, bar_grab = -1; static Hit hot; static std::vector<Running> running; static HFONT edit_font; static HBRUSH edit_brush;
static ID2D1Factory *factory; static IDWriteFactory *writer; static IWICImagingFactory *imaging; static ID2D1RenderTarget *target; static ID2D1HwndRenderTarget *window_target; static ID2D1SolidColorBrush *brush; static ID2D1StrokeStyle *round_line;
static IDWriteTextFormat *big, *body, *strong, *small_text, *name_text, *logo, *seven, *number;
struct Cover { ID2D1Bitmap *bitmap; ULONGLONG used; }; static std::unordered_map<wstring, Cover> covers; static std::set<wstring> asked, none;

static void refresh() { if (window) InvalidateRect(window, nullptr, FALSE); }
static void say(const wstring &text, bool bad = false) { toast = text; toast_bad = bad; toast_end = GetTickCount64() + (bad ? 15000 : 5000); if (window) SetTimer(window, 2, 250, nullptr); refresh(); }

/* ---- Pictures on the cards, read by another thread ---- */
static std::mutex cover_lock; static std::condition_variable cover_wake; static std::deque<wstring> cover_queue; static std::unordered_map<wstring, Pixels> cover_done; static bool cover_stop;
static bool read_picture(IWICImagingFactory *f, const wstring &path, Pixels &p) {
    IWICBitmapDecoder *d = nullptr; IWICBitmapFrameDecode *fr = nullptr; IWICFormatConverter *c = nullptr; bool good = false;
    if (SUCCEEDED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(fr, GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(c->GetSize(&p.w, &p.h)) && p.w && p.h && p.w <= 4096 && p.h <= 4096) {
        p.data.resize((size_t)p.w * p.h * 4); good = SUCCEEDED(c->CopyPixels(nullptr, p.w * 4, (UINT)p.data.size(), p.data.data()));
        /* Games are dark while their lamps are off. Brighten those, so there is something to see on the card. */
        int n[256] = {}, count = 0, level = 255; for (size_t i = 0; i < p.data.size(); i += 4 * 7) { n[(p.data[i] + 2 * p.data[i + 1] + p.data[i + 2]) / 4]++; count++; }
        for (int seen = 0; level > 1 && (seen += n[level]) < count / 20;) level--;
        if (float k = std::min(2.4f, 170.f / (float)level); k > 1.05f) { uint8_t to[256]; for (int i = 0; i < 256; i++) to[i] = (uint8_t)std::min(255.f, (float)i * k); for (size_t i = 0; i < p.data.size(); i++) if ((i & 3) != 3) p.data[i] = to[p.data[i]]; }
    }
    drop(c); drop(fr); drop(d); return good;
}
static void cover_worker() {
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED); IWICImagingFactory *f = nullptr; CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void **)&f);
    for (;;) {
        std::unique_lock l(cover_lock); cover_wake.wait(l, [] { return cover_stop || !cover_queue.empty(); }); if (cover_stop) break;
        wstring file = cover_queue.back(); cover_queue.pop_back(); l.unlock();      /* newest first: what is on the screen now */
        Pixels p; if (!f || !read_picture(f, cover_path(file), p)) p = {};
        l.lock(); cover_done[file] = std::move(p); l.unlock(); PostMessageW(window, COVER_READY, 0, 0);
    }
    drop(f); CoUninitialize();
}
static void keep_cover(const wstring &file, const Pixels &p) {
    asked.erase(file); if (!p.w) { none.insert(file); return; }
    ID2D1Bitmap *b = nullptr; if (!target || FAILED(target->CreateBitmap(SizeU(p.w, p.h), p.data.data(), p.w * 4, BitmapProperties(PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), &b))) return;
    if (auto i = covers.find(file); i != covers.end()) drop(i->second.bitmap);
    covers[file] = { b, GetTickCount64() };
    if (covers.size() > 240) { auto oldest = std::min_element(covers.begin(), covers.end(), [](auto &a, auto &b) { return a.second.used < b.second.used; }); if (oldest->first != file) { drop(oldest->second.bitmap); covers.erase(oldest); } }
}
static ID2D1Bitmap *cover(const wstring &file) {
    if (auto i = covers.find(file); i != covers.end()) { i->second.used = GetTickCount64(); return i->second.bitmap; }
    if (none.count(file) || asked.count(file)) return nullptr;
    if (offscreen) { Pixels p; read_picture(imaging, cover_path(file), p); keep_cover(file, p); auto i = covers.find(file); return i == covers.end() ? nullptr : i->second.bitmap; }
    asked.insert(file); { std::lock_guard l(cover_lock); cover_queue.push_back(file); if (cover_queue.size() > 120) { asked.erase(cover_queue.front()); cover_queue.pop_front(); } } cover_wake.notify_one(); return nullptr;
}
static void forget_covers() { for (auto &c : covers) drop(c.second.bitmap); covers.clear(); none.clear(); }

/* ---- Which games are shown ---- */
static wstring lower(wstring s) { if (!s.empty()) CharLowerBuffW(s.data(), (DWORD)s.size()); return s; }
static int by_name(const Game &a, const Game &b) { int c = CompareStringEx(LOCALE_NAME_USER_DEFAULT, LINGUISTIC_IGNORECASE | NORM_IGNORESYMBOLS | SORT_DIGITSASNUMBERS, a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) - CSTR_EQUAL; return c ? c : a.file.compare(b.file); }
static void build_rail() {
    std::map<wstring, int> n; int favourites = 0, recent = 0; for (auto &g : library.games) { n[g.machine]++; favourites += g.favourite; recent += g.played != 0; }
    rail = { { ALL, L"", L"All games", (int)library.games.size() }, { FAVOURITES, L"", L"Favourites", favourites }, { RECENT, L"", L"Played recently", recent } };
    std::vector<RailRow> m; for (auto &[k, c] : n) m.push_back({ MACHINE, k, machine_name(k), c });
    std::sort(m.begin(), m.end(), [](auto &a, auto &b) { return a.count != b.count ? a.count > b.count : a.label < b.label; }); rail.insert(rail.end(), m.begin(), m.end());
}
static void choose(bool keep_place = false) {
    wstring was = keep_place && selected >= 0 && selected < (int)shown.size() ? library.games[(size_t)shown[(size_t)selected]].file : L""; std::vector<wstring> words; wstring w;
    for (wchar_t c : lower(search) + L" ") if (iswspace(c)) { if (!w.empty()) words.push_back(w); w.clear(); } else w += c;
    shown.clear(); auto &G = library.games; if (view == ABOUT) { selected = -1; refresh(); return; }
    for (size_t i = 0; i < G.size(); i++) {
        auto &g = G[i]; if ((view == FAVOURITES && !g.favourite) || (view == RECENT && !g.played) || (view == MACHINE && g.machine != machine)) continue;
        wstring all = words.empty() ? L"" : lower(g.name + L" " + machine_name(g.machine) + L" " + g.machine + L" " + g.file); if (std::all_of(words.begin(), words.end(), [&](auto &x) { return all.find(x) != wstring::npos; })) shown.push_back((int)i);
    }
    Sort s = view == RECENT ? BY_PLAYED : sort_by;
    std::sort(shown.begin(), shown.end(), [&](int x, int y) { auto &a = G[(size_t)x], &b = G[(size_t)y]; if (s == BY_PLAYED && a.played != b.played) return a.played > b.played; if (s == BY_MACHINE && a.machine != b.machine) return machine_name(a.machine) < machine_name(b.machine); return by_name(a, b) < 0; });
    selected = -1; if (!was.empty()) for (size_t i = 0; i < shown.size(); i++) if (G[(size_t)shown[i]].file == was) selected = (int)i;
    if (!keep_place) scroll = scroll_to = 0;
    refresh();
}
static void library_changed() { build_rail(); choose(true); }

/* ---- Places ---- */
struct Grid { int columns; float card, picture, row, total, page; };
static Grid grid() {
    Grid g; float room = width - RAIL_W - 2 * EDGE; g.columns = std::max(1, (int)((room + GAP) / (MIN_CARD + GAP))); g.card = (room - GAP * (float)(g.columns - 1)) / (float)g.columns; g.picture = std::floor(g.card * 1.3f); g.row = g.picture + NAME_H + GAP;
    g.total = (float)(((int)shown.size() + g.columns - 1) / g.columns) * g.row + 12; g.page = height - TOP; return g;
}
static D2D1_RECT_F card_place(const Grid &g, int i) { float x = RAIL_W + EDGE + (float)(i % g.columns) * (g.card + GAP), y = TOP + 4 + (float)(i / g.columns) * g.row - scroll; return RectF(x, y, x + g.card, y + g.picture + NAME_H); }
static D2D1_ELLIPSE play_place(const D2D1_RECT_F &c, const Grid &g) { return Ellipse(Point2F((c.left + c.right) / 2, c.top + g.picture / 2), 30, 30); }
static D2D1_ELLIPSE heart_place(const D2D1_RECT_F &c) { return Ellipse(Point2F(c.right - 24, c.top + 24), 16, 16); }
static D2D1_RECT_F search_place() { return RectF(width - EDGE - 280, 28, width - EDGE, 64); }
static D2D1_RECT_F sort_place() { auto s = search_place(); return RectF(s.left - 12 - 158, 28, s.left - 12, 64); }
static D2D1_RECT_F choose_place() { float x = (RAIL_W + width) / 2, y = height / 2 + 70; return RectF(x - 120, y, x + 120, y + 44); }
static D2D1_RECT_F toast_place() { float x = (RAIL_W + width) / 2, w = std::min(300.f, (width - RAIL_W) / 2 - 20); return RectF(x - w, height - 84, x + w, height - 24); }
static D2D1_RECT_F bar_place(const Grid &g) { if (g.total <= g.page) return RectF(); float h = std::max(40.f, g.page * g.page / g.total), y = TOP + (g.page - h) * scroll / (g.total - g.page); return RectF(width - 12, y, width - 4, y + h); }
static float rail_y(int i) { return RAIL_TOP + (float)i * ROW + (i >= 3 ? 40.f : 0.f) - rail_scroll; }
static float rail_limit() { return std::max(0.f, RAIL_TOP + (float)rail.size() * ROW + 40 + 12 - (height - RAIL_BOTTOM)); }
static bool inside(const D2D1_RECT_F &r, float x, float y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }
static bool inside(const D2D1_ELLIPSE &e, float x, float y) { return std::hypot(x - e.point.x, y - e.point.y) <= e.radiusX; }
static wstring licences() { return program_folder() + L"\\Licences.txt"; }
static D2D1_RECT_F licences_place() { const float x = std::min(width - EDGE, RAIL_W + EDGE + 680); return RectF(x - 126, 34, x, 70); }
static D2D1_RECT_F website_place() { auto r = licences_place(); return RectF(r.left - 118, r.top, r.left - 12, r.bottom); }
static Hit find(float x, float y) {
    if (!toast.empty() && inside(toast_place(), x, y)) return { PART_TOAST };
    if (x < RAIL_W) {
        if (y >= height - 88 && y < height - 52) return { PART_FOLDER };
        if (y >= height - 52 && y < height - 16) return { PART_ABOUT };
        if (y >= RAIL_TOP && y < height - RAIL_BOTTOM) for (int i = 0; i < (int)rail.size(); i++) if (y >= rail_y(i) && y < rail_y(i) + ROW) return { PART_RAIL, i };
        return {};
    }
    if (view == ABOUT) return inside(website_place(), x, y) ? Hit{ PART_WEBSITE } : inside(licences_place(), x, y) && exists(licences()) ? Hit{ PART_LICENCES } : Hit{};
    if (inside(sort_place(), x, y) && !library.games.empty()) return { PART_SORT };
    if (shown.empty()) return library.games.empty() && !scanning && inside(choose_place(), x, y) ? Hit{ PART_CHOOSE } : Hit{};
    if (y < TOP) return {};
    Grid g = grid(); if (x >= width - 16 && g.total > g.page) return { PART_BAR };
    int row = (int)((y - TOP - 4 + scroll) / g.row);
    for (int i = row * g.columns; i < (row + 1) * g.columns && i < (int)shown.size(); i++) if (i >= 0) { auto c = card_place(g, i); if (inside(c, x, y)) return { inside(heart_place(c), x, y) ? PART_HEART : inside(play_place(c, g), x, y) ? PART_PLAY : PART_CARD, i }; }
    return {};
}
static void scroll_by(float d, bool now = false) { Grid g = grid(); scroll_to = std::clamp(scroll_to + d, 0.f, std::max(0.f, g.total - g.page)); if (now || !animations || offscreen) scroll = scroll_to; else SetTimer(window, 1, 10, nullptr); refresh(); }
static void show_selected() { if (selected < 0) return; Grid g = grid(); float y = 4 + (float)(selected / g.columns) * g.row, bottom = y + g.row; if (y - 8 < scroll_to) scroll_by(y - 8 - scroll_to); else if (bottom > scroll_to + g.page) scroll_by(bottom - scroll_to - g.page); refresh(); }

/* ---- Drawing ---- */
static ID2D1SolidColorBrush *ink(UINT32 colour, float strength = 1) { brush->SetColor(ColorF(colour, strength)); return brush; }
static void box(const D2D1_RECT_F &r, float corner, UINT32 colour, float strength = 1) { target->FillRoundedRectangle(RoundedRect(r, corner, corner), ink(colour, strength)); }
static void outline(const D2D1_RECT_F &r, float corner, UINT32 colour, float line = 1) { target->DrawRoundedRectangle(RoundedRect(r, corner, corner), ink(colour), line); }
static void write(const wstring &s, IDWriteTextFormat *f, const D2D1_RECT_F &r, UINT32 colour, DWRITE_TEXT_ALIGNMENT a = DWRITE_TEXT_ALIGNMENT_LEADING, float strength = 1) { f->SetTextAlignment(a); target->DrawText(s.c_str(), (UINT32)s.size(), f, r, ink(colour, strength), D2D1_DRAW_TEXT_OPTIONS_CLIP); }
static ID2D1PathGeometry *path(const std::function<void(ID2D1GeometrySink *)> &draw) { ID2D1PathGeometry *p; ID2D1GeometrySink *s; factory->CreatePathGeometry(&p); p->Open(&s); draw(s); s->Close(); s->Release(); return p; }
static void fill(ID2D1PathGeometry *p, float x, float y, float size, UINT32 colour, bool only_line = false) {       /* a shape in a square of 1 by 1, with its middle at x, y */
    D2D1_MATRIX_3X2_F old; target->GetTransform(&old); target->SetTransform(Matrix3x2F::Scale(size, size) * Matrix3x2F::Translation(x, y) * *Matrix3x2F::ReinterpretBaseType(&old));
    if (only_line) target->DrawGeometry(p, ink(colour), .1f); else target->FillGeometry(p, ink(colour)); target->SetTransform(old);
}
static ID2D1PathGeometry *heart_shape, *play_shape, *bell_shape;
static void make_shapes() {
    heart_shape = path([](auto *s) { s->BeginFigure(Point2F(0, .42f), D2D1_FIGURE_BEGIN_FILLED); s->AddBezier(BezierSegment(Point2F(-.62f, -.02f), Point2F(-.48f, -.44f), Point2F(-.23f, -.44f))); s->AddBezier(BezierSegment(Point2F(-.1f, -.44f), Point2F(0, -.34f), Point2F(0, -.24f))); s->AddBezier(BezierSegment(Point2F(0, -.34f), Point2F(.1f, -.44f), Point2F(.23f, -.44f))); s->AddBezier(BezierSegment(Point2F(.48f, -.44f), Point2F(.62f, -.02f), Point2F(0, .42f))); s->EndFigure(D2D1_FIGURE_END_CLOSED); });
    play_shape = path([](auto *s) { s->BeginFigure(Point2F(-.3f, -.42f), D2D1_FIGURE_BEGIN_FILLED); s->AddLine(Point2F(.44f, 0)); s->AddLine(Point2F(-.3f, .42f)); s->EndFigure(D2D1_FIGURE_END_CLOSED); });
    bell_shape = path([](auto *s) { s->BeginFigure(Point2F(-.42f, .26f), D2D1_FIGURE_BEGIN_FILLED); s->AddBezier(BezierSegment(Point2F(-.22f, .1f), Point2F(-.32f, -.4f), Point2F(0, -.42f))); s->AddBezier(BezierSegment(Point2F(.32f, -.4f), Point2F(.22f, .1f), Point2F(.42f, .26f))); s->EndFigure(D2D1_FIGURE_END_CLOSED); });
}
static void cherries(float x, float y, float s) {
    auto line = [&](float x1, float y1, float x2, float y2) { target->DrawLine(Point2F(x + x1 * s, y + y1 * s), Point2F(x + x2 * s, y + y2 * s), ink(0x5E9A3A), s * .07f, round_line); };
    line(-.2f, .12f, .1f, -.4f); line(.24f, .16f, .1f, -.4f); target->FillEllipse(Ellipse(Point2F(x + .26f * s, y - .36f * s), s * .17f, s * .08f), ink(0x6FB043));
    for (auto [cx, cy] : { std::pair{ -.22f, .2f }, { .24f, .26f } }) { target->FillEllipse(Ellipse(Point2F(x + cx * s, y + cy * s), s * .21f, s * .21f), ink(CHERRY)); target->FillEllipse(Ellipse(Point2F(x + (cx - .07f) * s, y + (cy - .08f) * s), s * .05f, s * .05f), ink(0xFFFFFF, .65f)); }
}
static void symbol(unsigned kind, float x, float y, float s) {
    switch (kind % 6) {
    case 0: cherries(x, y, s); break;
    case 1: { D2D1_MATRIX_3X2_F old; target->GetTransform(&old); target->SetTransform(Matrix3x2F::Rotation(-28, Point2F(x, y)) * *Matrix3x2F::ReinterpretBaseType(&old)); target->FillEllipse(Ellipse(Point2F(x, y), s * .4f, s * .28f), ink(0xF2C21B)); target->FillEllipse(Ellipse(Point2F(x + s * .39f, y), s * .08f, s * .07f), ink(0xF2C21B)); target->FillEllipse(Ellipse(Point2F(x - s * .12f, y - s * .11f), s * .12f, s * .04f), ink(0xFFFFFF, .6f)); target->SetTransform(old); break; }
    case 2: target->FillEllipse(Ellipse(Point2F(x, y + s * .04f), s * .33f, s * .36f), ink(0x7A3B94)); target->FillEllipse(Ellipse(Point2F(x - s * .12f, y - s * .1f), s * .07f, s * .1f), ink(0xFFFFFF, .4f)); target->FillEllipse(Ellipse(Point2F(x + s * .1f, y - s * .36f), s * .15f, s * .06f), ink(0x6FB043)); break;
    case 3: target->FillEllipse(Ellipse(Point2F(x, y + s * .3f), s * .1f, s * .1f), ink(0xA86F10)); fill(bell_shape, x, y, s, 0xE8A317); box(RectF(x - s * .44f, y + s * .22f, x + s * .44f, y + s * .31f), s * .04f, 0xC98508); break;
    case 4: { auto h = s * .36f; box(RectF(x - s * .44f, y - h * .6f, x + s * .44f, y + h * .6f), s * .05f, INK); D2D1_MATRIX_3X2_F old; target->GetTransform(&old); target->SetTransform(Matrix3x2F::Scale(s / 60, s / 60) * Matrix3x2F::Translation(x, y) * *Matrix3x2F::ReinterpretBaseType(&old)); write(L"BAR", number, RectF(-30, -12, 30, 12), AMBER, DWRITE_TEXT_ALIGNMENT_CENTER); target->SetTransform(old); break; }
    default: { D2D1_MATRIX_3X2_F old; target->GetTransform(&old); target->SetTransform(Matrix3x2F::Scale(s / 60, s / 60) * Matrix3x2F::Translation(x, y) * *Matrix3x2F::ReinterpretBaseType(&old)); write(L"7", seven, RectF(-30, -36, 30, 36), CHERRY, DWRITE_TEXT_ALIGNMENT_CENTER); target->SetTransform(old); }
    }
}
/* For a game that has not been played yet: three reels, always the same ones for the same game. */
static void placeholder(const wstring &file, const D2D1_RECT_F &r) {
    static const UINT32 cabinets[] = { 0x5B1A22, 0x1E3D55, 0x23482F, 0x5A3C12, 0x43264F, 0x1F4A4C }; unsigned h = 2166136261u; for (wchar_t c : file) h = (h ^ c) * 16777619u;
    box(r, 10, cabinets[(h >> 20) % 6]); float w = r.right - r.left, m = w * .09f, reel = (w - 4 * m) / 3, tall = reel * 1.9f, top = (r.top + r.bottom - tall) / 2;
    box(RectF(r.left + m * .45f, top - m * .55f, r.right - m * .45f, top + tall + m * .55f), 8, 0x000000, .35f);
    for (int i = 0; i < 3; i++) {
        float x = r.left + m + (float)i * (reel + m); auto place = RectF(x, top, x + reel, top + tall); box(place, 5, REEL); target->PushAxisAlignedClip(place, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); unsigned k = h >> 3 * i & 7;
        for (int j = -1; j <= 1; j++) symbol(k + 6 + (unsigned)j * (1 + (h >> 12 & 1)), x + reel / 2, top + tall / 2 + (float)j * reel * .98f, reel * .74f);
        target->PopAxisAlignedClip(); box(RectF(x, top, x + reel, top + tall * .17f), 5, 0x000000, .28f); box(RectF(x, top + tall * .83f, x + reel, top + tall), 5, 0x000000, .28f);
    }
}
static wstring ago(int64_t t) {
    int64_t d = (time(nullptr) - t) / 60; if (d < 2) return L"Just now"; if (d < 60) return std::to_wstring(d) + L" minutes ago"; d /= 60; if (d < 24) return d == 1 ? L"1 hour ago" : std::to_wstring(d) + L" hours ago"; d /= 24;
    return d == 1 ? L"Yesterday" : d < 60 ? std::to_wstring(d) + L" days ago" : std::to_wstring(d / 30) + L" months ago";
}
static wstring thousands(int n) { wstring s = std::to_wstring(n); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert((size_t)i, L","); return s; }
static bool is_running(const wstring &file) { return std::any_of(running.begin(), running.end(), [&](auto &r) { return r.file == file; }); }
static void draw_card(const Grid &g, int i) {
    auto c = card_place(g, i); if (c.bottom < TOP || c.top > height) return;
    const Game &game = library.games[(size_t)shown[(size_t)i]]; bool over = hot.index == i && (hot.part == PART_CARD || hot.part == PART_PLAY || hot.part == PART_HEART), chosen = i == selected, on = is_running(game.file); auto p = RectF(c.left, c.top, c.right, c.top + g.picture);
    box(c, 10, over || chosen ? RAISED : CARD);
    if (auto *b = cover(game.file)) {
        auto s = b->GetSize(); float w = p.right - p.left, h = p.bottom - p.top, k = std::max(w / s.width, h / s.height); ID2D1BitmapBrush *fillb = nullptr;
        target->CreateBitmapBrush(b, BitmapBrushProperties(D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_CLAMP, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR), BrushProperties(1, Matrix3x2F::Scale(k, k) * Matrix3x2F::Translation(p.left + (w - s.width * k) / 2, p.top + (h - s.height * k) / 2)), &fillb);
        if (fillb) { target->FillRoundedRectangle(RoundedRect(p, 10, 10), fillb); fillb->Release(); }
    } else placeholder(game.file, p);
    if (over) box(p, 10, 0x000000, .38f);
    if (over || chosen) { auto e = play_place(c, g); if (over && !on) { bool lit = hot.part == PART_PLAY; target->FillEllipse(e, ink(lit ? CHERRY_LIT : CHERRY)); fill(play_shape, e.point.x + 1, e.point.y, 28, 0xFFFFFF); } }
    if (over || game.favourite) { auto e = heart_place(c); target->FillEllipse(e, ink(0x000000, .55f)); fill(heart_shape, e.point.x, e.point.y + 1, 17, game.favourite ? CHERRY_LIT : TEXT, !game.favourite); }
    if (on) { auto r = RectF(c.left + 10, c.top + 10, c.left + 82, c.top + 34); box(r, 12, AMBER); write(L"Playing", number, r, INK, DWRITE_TEXT_ALIGNMENT_CENTER); }
    write(game.name, name_text, RectF(c.left + 12, p.bottom + 8, c.right - 10, p.bottom + 42), TEXT);
    write(view == RECENT ? ago(game.played) : machine_name(game.machine), small_text, RectF(c.left + 12, c.bottom - 24, c.right - 10, c.bottom - 6), QUIET);
    if (chosen) outline(RectF(c.left - 2, c.top - 2, c.right + 2, c.bottom + 2), 12, AMBER, 2);
}
static void draw_about() {
    const float left = RAIL_W + EDGE, right = std::min(width - EDGE, left + 680); cherries(left + 32, 58, 64); write(L"OpenFruit", big, RectF(left + 78, 26, right - 252, 62), TEXT); write(L"Version " OPENFRUIT_VERSION L" beta", small_text, RectF(left + 79, 64, right - 252, 84), QUIET);
    float y = 114; const auto part = [&](const wchar_t *title, const wchar_t *text) {
        if (title) { write(title, number, RectF(left, y, right, y + 20), AMBER); y += 22; } IDWriteTextLayout *l = nullptr; body->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); if (FAILED(writer->CreateTextLayout(text, (UINT32)wcslen(text), body, right - left, 2000, &l))) return;
        l->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR); l->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 19, 15); DWRITE_TEXT_METRICS m; l->GetMetrics(&m); target->DrawTextLayout(Point2F(left, y), l, ink(TEXT)); y += m.height + 14; l->Release(); };
    part(L"Free", ABOUT_FREE); part(L"Beta", ABOUT_BETA L" " ABOUT_WHAT); part(L"Your games", ABOUT_CONVERTER); part(L"In memory", ABOUT_MEMORY); part(L"With thanks", ABOUT_THANKS); part(L"Licence", ABOUT_LICENCE);
    { const auto r = website_place(); box(r, 8, hot.part == PART_WEBSITE ? CHERRY_LIT : CHERRY); write(L"Website", body, r, 0xFFFFFF, DWRITE_TEXT_ALIGNMENT_CENTER); }
    if (exists(licences())) { const auto r = licences_place(); box(r, 8, hot.part == PART_LICENCES ? RAISED : CARD); write(L"All licences", body, r, TEXT, DWRITE_TEXT_ALIGNMENT_CENTER); }
}
static wstring heading() { if (view == MACHINE) return machine_name(machine); return view == ALL ? L"All games" : view == FAVOURITES ? L"Favourites" : L"Played recently"; }
static void draw() {
    target->SetTransform(Matrix3x2F::Identity()); target->Clear(ColorF(GROUND)); Grid g = grid(); auto middle = [&](float y, float h) { return RectF(RAIL_W + 40, y, width - 40, y + h); }; const auto CENTRE = DWRITE_TEXT_ALIGNMENT_CENTER;
    /* the games */
    if (view == ABOUT) draw_about(); else if (!shown.empty()) {
        target->PushAxisAlignedClip(RectF(RAIL_W, TOP, width, height), D2D1_ANTIALIAS_MODE_ALIASED); int first = std::max(0, (int)((scroll - 8) / g.row)) * g.columns, last = std::min((int)shown.size(), ((int)((scroll + g.page) / g.row) + 1) * g.columns); for (int i = first; i < last; i++) draw_card(g, i);
        target->PopAxisAlignedClip(); if (g.total > g.page) box(bar_place(g), 4, hot.part == PART_BAR || bar_grab >= 0 ? QUIET : LINE);
    } else {
        float y = height / 2 - 40; for (int i = 0; i < 3; i++) symbol((unsigned)(i == 0 ? 3 : i == 1 ? 0 : 1), (RAIL_W + width) / 2 + (float)(i - 1) * 74, y - 50, 60);
        wstring a, b;
        if (scanning) a = L"Looking through your games", b = L"The first time can take a minute.";
        else if (library.games.empty()) a = library.folder.empty() ? L"Where are your games?" : cannot_read ? L"Your games folder cannot be opened" : L"There are no games in this folder", b = library.folder.empty() ? L"Choose the folder that has a folder for each game. Nothing in it will be changed." : cannot_read ? library.folder + L". Is the drive connected?" : library.folder + L" has no folders with .gam files.";
        else if (!search.empty()) a = L"No games match \u201C" + search + L"\u201D", b = view == ALL ? L"Try fewer letters, or the name of a machine." : L"Only " + heading() + L" was searched. All games may have it.";
        else if (view == FAVOURITES) a = L"No favourites yet", b = L"Click the heart on a game, or press F, to keep it here.";
        else a = L"Nothing played yet", b = L"Games you play show up here.";
        write(a, strong, middle(y + 12, 34), TEXT, CENTRE); write(b, body, middle(y + 48, 44), QUIET, CENTRE);
        if (library.games.empty() && !scanning) { auto r = choose_place(); box(r, 8, hot.part == PART_CHOOSE ? CHERRY_LIT : CHERRY); write(L"Choose games folder", body, r, 0xFFFFFF, CENTRE); }
    }
    /* above the games */
    if (view != ABOUT) {
    float title_right = library.games.empty() ? width - EDGE : sort_place().left - 12; write(heading(), big, RectF(RAIL_W + EDGE, 18, title_right, 58), TEXT);
    if (!library.games.empty()) write((shown.size() == 1 ? wstring(L"1 game") : thousands((int)shown.size()) + L" games") + (scanning ? L", looking for new ones" : L""), small_text, RectF(RAIL_W + EDGE + 1, 56, title_right, 76), QUIET);
    if (!library.games.empty()) {
        auto s = sort_place(), f = search_place(); box(s, 8, hot.part == PART_SORT ? RAISED : CARD); static const wchar_t *names[] = { L"By name", L"Last played", L"By machine" }; write(names[view == RECENT ? BY_PLAYED : sort_by], body, RectF(s.left + 14, s.top, s.right - 28, s.bottom), TEXT);
        for (float d : { -4.f, 4.f }) target->DrawLine(Point2F(s.right - 18 + d, 44), Point2F(s.right - 18, 48), ink(QUIET), 1.6f, round_line);
        bool typing = edit && GetFocus() == edit; box(f, 8, CARD); outline(f, 8, typing ? AMBER : LINE, typing ? 1.6f : 1); target->DrawEllipse(Ellipse(Point2F(f.left + 18, 45), 5.5f, 5.5f), ink(QUIET), 1.6f); target->DrawLine(Point2F(f.left + 22, 49), Point2F(f.left + 26, 53), ink(QUIET), 1.8f, round_line);
        if (offscreen) write(search.empty() ? L"Search games" : search, body, RectF(f.left + 36, f.top, f.right - 8, f.bottom), search.empty() ? QUIET : TEXT);
    }
    }
    /* the list on the left */
    target->FillRectangle(RectF(0, 0, RAIL_W, height), ink(RAIL)); target->PushAxisAlignedClip(RectF(0, RAIL_TOP, RAIL_W, height - RAIL_BOTTOM), D2D1_ANTIALIAS_MODE_ALIASED);
    if (rail.size() > 3) write(L"Machines", number, RectF(24, rail_y(3) - 30, RAIL_W, rail_y(3) - 6), QUIET);
    for (int i = 0; i < (int)rail.size(); i++) {
        auto &r = rail[(size_t)i]; float y = rail_y(i); if (y > height || y < RAIL_TOP - ROW) continue; bool on = r.view == view && (view != MACHINE || r.machine == machine), over = hot.part == PART_RAIL && hot.index == i; auto place = RectF(12, y + 1, RAIL_W - 12, y + ROW - 1);
        if (on || over) box(place, 7, on ? RAISED : CARD);
        if (on) box(RectF(12, y + 9, 15, y + ROW - 9), 1.5f, AMBER);
        write(r.label, body, RectF(24, y, RAIL_W - 62, y + ROW), on ? TEXT : over ? TEXT : 0xD8CCBC); write(thousands(r.count), small_text, RectF(RAIL_W - 70, y + 9, RAIL_W - 24, y + ROW), QUIET, DWRITE_TEXT_ALIGNMENT_TRAILING);
    }
    target->PopAxisAlignedClip(); cherries(34, 42, 34); write(L"OpenFruit", logo, RectF(58, 22, RAIL_W, 62), TEXT); { const auto r = RectF(170, 33, 214, 52); box(r, 9, RAISED); write(L"Beta", number, r, AMBER, DWRITE_TEXT_ALIGNMENT_CENTER); } target->FillRectangle(RectF(24, height - RAIL_BOTTOM + 4, RAIL_W - 24, height - RAIL_BOTTOM + 5), ink(LINE));
    for (int i = 0; i < 2; i++) { float y = height - 88 + (float)i * ROW; if (hot.part == (i ? PART_ABOUT : PART_FOLDER) || (i && view == ABOUT)) box(RectF(12, y + 1, RAIL_W - 12, y + ROW - 1), 7, CARD); write(i ? L"About OpenFruit" : L"Change games folder", body, RectF(24, y, RAIL_W - 12, y + ROW), 0xD8CCBC); }
    if (!toast.empty()) { auto r = toast_place(); box(r, 10, toast_bad ? 0x5B1A22 : RAISED); outline(r, 10, toast_bad ? CHERRY : LINE); write(toast, body, RectF(r.left + 20, r.top + 4, r.right - 20, r.bottom - 4), TEXT, CENTRE); }
}
static bool font_exists(const wchar_t *name) { IDWriteFontCollection *c = nullptr; UINT32 i; BOOL there = FALSE; if (SUCCEEDED(writer->GetSystemFontCollection(&c))) c->FindFamilyName(name, &i, &there); drop(c); return there; }
static bool make_tools() {
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void **)&factory)) || FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&writer)) || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void **)&imaging))) return false;
    const wchar_t *text = font_exists(L"Segoe UI Variable Text") ? L"Segoe UI Variable Text" : L"Segoe UI", *display = font_exists(L"Segoe UI Variable Display") ? L"Segoe UI Variable Display" : L"Segoe UI";
    auto make = [&](IDWriteTextFormat **f, const wchar_t *family, DWRITE_FONT_WEIGHT weight, float size, bool centred, bool wrap) {
        writer->CreateTextFormat(family, nullptr, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-gb", f); (*f)->SetParagraphAlignment(centred ? DWRITE_PARAGRAPH_ALIGNMENT_CENTER : DWRITE_PARAGRAPH_ALIGNMENT_NEAR); (*f)->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        IDWriteInlineObject *dots = nullptr; DWRITE_TRIMMING t = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 }; if (SUCCEEDED(writer->CreateEllipsisTrimmingSign(*f, &dots))) { (*f)->SetTrimming(&t, dots); dots->Release(); }
    };
    make(&big, display, DWRITE_FONT_WEIGHT_SEMI_BOLD, 28, false, false); make(&logo, display, DWRITE_FONT_WEIGHT_BOLD, 21, true, false); make(&strong, display, DWRITE_FONT_WEIGHT_SEMI_BOLD, 21, true, false); make(&body, text, DWRITE_FONT_WEIGHT_NORMAL, 14, true, true); make(&small_text, text, DWRITE_FONT_WEIGHT_NORMAL, 12, false, false);
    make(&name_text, text, DWRITE_FONT_WEIGHT_SEMI_BOLD, 13, false, true); name_text->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, 17, 13); make(&number, text, DWRITE_FONT_WEIGHT_BOLD, 12.5f, true, false); make(&seven, L"Georgia", DWRITE_FONT_WEIGHT_BOLD, 52, true, false);
    factory->CreateStrokeStyle(StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND), nullptr, 0, &round_line); make_shapes(); return true;
}
static void paint() {
    PAINTSTRUCT ps; BeginPaint(window, &ps); RECT r; GetClientRect(window, &r); float dpi = (float)GetDpiForWindow(window);
    if (!window_target) {
        if (FAILED(factory->CreateHwndRenderTarget(RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), dpi, dpi), HwndRenderTargetProperties(window, SizeU((UINT32)r.right, (UINT32)r.bottom)), &window_target))) { EndPaint(window, &ps); return; }
        target = window_target; target->CreateSolidColorBrush(ColorF(0), &brush);
    }
    target->BeginDraw(); draw(); if (target->EndDraw() == D2DERR_RECREATE_TARGET) { forget_covers(); drop(brush); drop(window_target); target = nullptr; refresh(); }
    EndPaint(window, &ps);
}

/* ---- Doing things ---- */
static void start_scan() {
    if (library.folder.empty() || scanning) return;
    scanning = true; std::thread([folder = library.folder] { auto *found = new std::vector<Game>; bool good = scan(folder, *found); if (!PostMessageW(window, SCANNED, good, (LPARAM)found)) delete found; }).detach(); refresh();
}
static void pick_folder() {
    IFileOpenDialog *d = nullptr; if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IFileOpenDialog), (void **)&d))) return;
    d->SetOptions(FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST); d->SetTitle(L"Choose the folder with your games"); IShellItem *i = nullptr; PWSTR p = nullptr;
    if (SUCCEEDED(d->Show(window)) && SUCCEEDED(d->GetResult(&i)) && SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) { if (scanning) say(L"Still looking through the last folder. Try again in a moment."); else { library.folder = p; library.replace({}); library_changed(); start_scan(); } }
    if (p) CoTaskMemFree(p); drop(i); drop(d);
}
struct Ended { wstring file; int seconds; };
static void start(int i, bool edit_it = false) {
    if (i < 0 || i >= (int)shown.size()) return;
    const Game game = library.games[(size_t)shown[(size_t)i]]; if (is_running(game.file)) { say(game.name + L" is already open."); return; }
    running.push_back({ game.file, GetTickCount64() }); say((edit_it ? L"Opening the layout of " : L"Starting ") + game.name);
    std::thread([game, edit_it, folder = library.folder] {
        Session s; wstring wrong = play(folder, game, edit_it, s); if (!wrong.empty()) { PostMessageW(window, FAILED, 0, (LPARAM) new std::pair(game.file, wrong)); return; }
        if (edit_it) { PostMessageW(window, EDITING, 0, 0); WaitForSingleObject(s.process, INFINITE); CloseHandle(s.process); PostMessageW(window, ENDED, 0, (LPARAM) new Ended{ game.file, 0 }); return; }
        PostMessageW(window, STARTED, 0, (LPARAM) new wstring(game.file)); auto since = GetTickCount64(); DWORD wait = 8000;      /* time for the game to light up */
        while (WaitForSingleObject(s.process, wait) == WAIT_TIMEOUT) if (take_cover(s)) { wait = 60000; PostMessageW(window, COVER_TAKEN, 0, (LPARAM) new wstring(game.file)); } else wait = 3000;
        DWORD code = 0; GetExitCodeProcess(s.process, &code);
        if (GetTickCount64() - since < 6000 && code && code != 3 /* our player told the user */) { wchar_t t[16]; swprintf(t, 16, L"0x%08lX", code); PostMessageW(window, FAILED, 0, (LPARAM) new std::pair(game.file, game.name + L" stopped right after starting (error " + wstring(t) + L").")); }
        CloseHandle(s.process); PostMessageW(window, ENDED, 0, (LPARAM) new Ended{ game.file, (int)((GetTickCount64() - since) / 1000) });
    }).detach();
}
static Game *find_game(const wstring &file) { for (auto &g : library.games) if (g.file == file) return &g; return nullptr; }
static void toggle_favourite(int i) { if (i < 0 || i >= (int)shown.size()) return; auto &g = library.games[(size_t)shown[(size_t)i]]; g.favourite = !g.favourite; library.save(); build_rail(); if (view == FAVOURITES) choose(true); refresh(); }
static void place_edit();
static void open_view(const RailRow &r) { View v = r.view; wstring m = r.machine; view = v; machine = m; choose(); if (window) place_edit(); }
static int menu(std::initializer_list<const wchar_t *> items, int ticked, POINT at) {
    HMENU m = CreatePopupMenu(); int n = 0; for (auto *s : items) { n++; if (s && !*s) continue; if (s) AppendMenuW(m, MF_STRING | (n - 1 == ticked ? MF_CHECKED : 0u), (UINT_PTR)n, s); else AppendMenuW(m, MF_SEPARATOR, 0, nullptr); }
    int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN, at.x, at.y, 0, window, nullptr); DestroyMenu(m); return r - 1;
}
static POINT on_screen(float x, float y) { float k = (float)GetDpiForWindow(window) / 96; POINT p = { (LONG)(x * k), (LONG)(y * k) }; ClientToScreen(window, &p); return p; }
static void card_menu(int i, POINT at) {
    selected = i; refresh(); const Game g = library.games[(size_t)shown[(size_t)i]];
    switch (menu({ L"Play\tEnter", g.favourite ? L"Remove from favourites\tF" : L"Add to favourites\tF", nullptr, L"Edit the layout\tCtrl+E", L"Show the original files" }, -1, at)) {
    case 0: start(i); break; case 1: toggle_favourite(i); break; case 3: start(i, true); break;
    case 4: { wstring a = L"/select,\"" + library.folder + L"\\" + g.file + L"\""; ShellExecuteW(window, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); break; }
    }
}
static void click(Hit h) {
    switch (h.part) {
    case PART_CARD: selected = h.index; refresh(); break;
    case PART_PLAY: selected = h.index; start(h.index); break;
    case PART_HEART: toggle_favourite(h.index); break;
    case PART_RAIL: open_view(rail[(size_t)h.index]); break;
    case PART_SORT: { auto r = sort_place(); int i = menu({ L"By name", L"Last played", L"By machine" }, view == RECENT ? BY_PLAYED : sort_by, on_screen(r.left, r.bottom + 4)); if (i >= 0) { sort_by = (Sort)i; if (view == RECENT) view = ALL; choose(); } break; }
    case PART_FOLDER: case PART_CHOOSE: pick_folder(); break;
    case PART_ABOUT: if (view != ABOUT) { view = ABOUT; choose(); place_edit(); } break;
    case PART_WEBSITE: ShellExecuteW(window, L"open", ABOUT_WEBSITE, nullptr, nullptr, SW_SHOWNORMAL); break;
    case PART_LICENCES: ShellExecuteW(window, L"open", licences().c_str(), nullptr, nullptr, SW_SHOWNORMAL); break;
    case PART_TOAST: toast.clear(); refresh(); break;
    default: break;
    }
}
static bool key(WPARAM k) {
    int n = (int)shown.size(), columns = grid().columns, page = std::max(1, (int)(grid().page / grid().row)) * columns, to = selected; bool control = GetKeyState(VK_CONTROL) < 0;
    if (control && (k == VK_NEXT || k == VK_PRIOR)) { int at = 0; for (int i = 0; i < (int)rail.size(); i++) if (rail[(size_t)i].view == view && (view != MACHINE || rail[(size_t)i].machine == machine)) at = i; at = std::clamp(at + (k == VK_NEXT ? 1 : -1), 0, (int)rail.size() - 1); open_view(rail[(size_t)at]); float y = rail_y(at); if (y < RAIL_TOP) rail_scroll -= RAIL_TOP - y; else if (y + ROW > height - RAIL_BOTTOM) rail_scroll += y + ROW - height + RAIL_BOTTOM; rail_scroll = std::clamp(rail_scroll, 0.f, rail_limit()); return true; }
    switch (k) {
    case VK_LEFT: to--; break; case VK_RIGHT: to++; break; case VK_UP: if (selected >= 0 && selected < columns) { SetFocus(edit); return true; } to -= columns; break; case VK_DOWN: to = selected < 0 ? 0 : to + columns < n ? to + columns : selected / columns < (n - 1) / columns ? n - 1 : to; break;
    case VK_PRIOR: to = std::max(to - page, 0); break; case VK_NEXT: to += page; break; case VK_HOME: to = 0; break; case VK_END: to = n - 1; break;
    case VK_RETURN: start(selected); return true; case 'E': if (control) start(selected, true); return control; case 'F': if (view == ABOUT) return true; if (control) SetFocus(edit); else toggle_favourite(selected); return true; case VK_TAB: if (view != ABOUT) SetFocus(edit); return true; case VK_F5: start_scan(); return true;
    case VK_ESCAPE: if (view == ABOUT) open_view(rail[0]); else if (!search.empty()) SetWindowTextW(edit, L""); return true;
    case VK_APPS: if (selected >= 0 && selected < n) { auto c = card_place(grid(), selected); card_menu(selected, on_screen(c.left + 20, c.top + 40)); } return true;
    default: return false;
    }
    if (n) { selected = std::clamp(to, 0, n - 1); show_selected(); } return true;
}
static LRESULT CALLBACK edit_keys(HWND w, UINT m, WPARAM a, LPARAM b, UINT_PTR, DWORD_PTR) {
    if (m == WM_KEYDOWN && (a == VK_DOWN || a == VK_RETURN || a == VK_TAB)) { SetFocus(window); if (a == VK_RETURN && shown.size() == 1) { selected = 0; start(0); } else if (!shown.empty()) { selected = std::max(selected, 0); show_selected(); } return 0; }
    if (m == WM_KEYDOWN && a == VK_ESCAPE) { SetWindowTextW(w, L""); SetFocus(window); return 0; }
    if (m == WM_CHAR && (a == '\r' || a == '\t' || a == 27)) return 0;
    if (m == WM_SETFOCUS || m == WM_KILLFOCUS) refresh();
    return DefSubclassProc(w, m, a, b);
}
static void place_edit() {
    float k = (float)GetDpiForWindow(window) / 96; auto r = search_place(); static float made; if (made != k) { if (edit_font) DeleteObject(edit_font); edit_font = CreateFontW(-(int)(14 * k), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); SendMessageW(edit, WM_SETFONT, (WPARAM)edit_font, TRUE); made = k; }
    SetWindowPos(edit, nullptr, (int)((r.left + 36) * k), (int)((r.top + 8) * k), (int)((r.right - r.left - 46) * k), (int)(20 * k), SWP_NOZORDER | (library.games.empty() || view == ABOUT ? SWP_HIDEWINDOW : SWP_SHOWWINDOW));
}
static void hover(Hit h) { if (h == hot) return; hot = h; refresh(); }
static LRESULT CALLBACK handle(HWND w, UINT m, WPARAM a, LPARAM b) {
    float k = window ? 96 / (float)GetDpiForWindow(window) : 1, x = (float)GET_X_LPARAM(b) * k, y = (float)GET_Y_LPARAM(b) * k;
    switch (m) {
    case WM_PAINT: paint(); return 0; case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (window && a != SIZE_MINIMIZED) { width = (float)LOWORD(b) * k; height = (float)HIWORD(b) * k; if (window_target) window_target->Resize(SizeU(LOWORD(b), HIWORD(b))); place_edit(); scroll_by(0, true); rail_scroll = std::clamp(rail_scroll, 0.f, rail_limit()); } return 0;
    case WM_DPICHANGED: { auto *r = (RECT *)b; if (window_target) window_target->SetDpi((float)LOWORD(a), (float)LOWORD(a)); SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_GETMINMAXINFO: { float s = (float)GetDpiForWindow(w) / 96; ((MINMAXINFO *)b)->ptMinTrackSize = { (LONG)(880 * s), (LONG)(710 * s) }; return 0; }
    case WM_MOUSEMOVE: { TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, w, 0 }; TrackMouseEvent(&t); if (bar_grab >= 0) { Grid g = grid(); auto r = bar_place(g); float track = g.page - (r.bottom - r.top); if (track > 0) { scroll_to = scroll = std::clamp((y - TOP - bar_grab) / track * (g.total - g.page), 0.f, std::max(0.f, g.total - g.page)); refresh(); } } else hover(find(x, y)); return 0; }
    case WM_MOUSELEAVE: hover({}); return 0;
    case WM_SETCURSOR: if (LOWORD(b) == HTCLIENT && (HWND)a == w) { SetCursor(LoadCursorW(nullptr, hot.part == NOTHING || hot.part == PART_CARD || hot.part == PART_BAR ? IDC_ARROW : IDC_HAND)); return TRUE; } break;
    case WM_LBUTTONDOWN: SetFocus(w); { Hit h = find(x, y); if (h.part == PART_BAR) { auto r = bar_place(grid()); if (y >= r.top && y < r.bottom) { bar_grab = y - r.top; SetCapture(w); } else scroll_by(y < r.top ? -grid().page * .9f : grid().page * .9f); } else click(h); } return 0;
    case WM_LBUTTONUP: if (bar_grab >= 0) ReleaseCapture(); return 0; case WM_CAPTURECHANGED: bar_grab = -1; refresh(); return 0;
    case WM_LBUTTONDBLCLK: { Hit h = find(x, y); if (h.part == PART_CARD) start(h.index); else if (h.part != PART_PLAY) click(h); return 0; }
    case WM_RBUTTONUP: { Hit h = find(x, y); if (h.part == PART_CARD || h.part == PART_PLAY || h.part == PART_HEART) { POINT p = { GET_X_LPARAM(b), GET_Y_LPARAM(b) }; ClientToScreen(w, &p); card_menu(h.index, p); } return 0; }
    case WM_MOUSEWHEEL: { POINT p = { GET_X_LPARAM(b), GET_Y_LPARAM(b) }; ScreenToClient(w, &p); float d = -(float)GET_WHEEL_DELTA_WPARAM(a) / WHEEL_DELTA; UINT lines = 3; SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0); d *= lines == WHEEL_PAGESCROLL ? grid().page : (float)lines * 44; if ((float)p.x * k < RAIL_W) { rail_scroll = std::clamp(rail_scroll + d, 0.f, rail_limit()); refresh(); } else scroll_by(d); hover(find((float)p.x * k, (float)p.y * k)); return 0; }
    case WM_KEYDOWN: if (key(a)) return 0; break;
    case WM_CHAR: if (a > 32 && a != 127 && GetKeyState(VK_CONTROL) >= 0 && a != 'f' && a != 'F' && view != ABOUT && !library.games.empty()) { SetFocus(edit); int n = GetWindowTextLengthW(edit); SendMessageW(edit, EM_SETSEL, (WPARAM)n, n); PostMessageW(edit, WM_CHAR, a, b); } return 0;
    case WM_COMMAND: if ((HWND)b == edit && HIWORD(a) == EN_CHANGE) { wchar_t t[200]; GetWindowTextW(edit, t, 200); search = t; choose(); } return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)a, RGB(0xF6, 0xEE, 0xE3)); SetBkColor((HDC)a, RGB(0x27, 0x20, 0x19)); return (LRESULT)edit_brush;
    case WM_TIMER:
        if (a == 1) { float d = scroll_to - scroll; if (std::fabs(d) < .5f) { scroll = scroll_to; KillTimer(w, 1); } else scroll += d * .24f; refresh(); }
        if (a == 2 && GetTickCount64() > toast_end) { KillTimer(w, 2); toast.clear(); refresh(); } return 0;
    case SCANNED: { std::unique_ptr<std::vector<Game>> found((std::vector<Game> *)b); scanning = false; cannot_read = !a; if (a) { library.replace(std::move(*found)); library.save(); library_changed(); } else if (!library.games.empty()) say(L"Your games folder cannot be opened. Is the drive connected?", true); place_edit(); refresh(); return 0; }
    case COVER_READY: { std::unordered_map<wstring, Pixels> done; { std::lock_guard l(cover_lock); done.swap(cover_done); } for (auto &[f, p] : done) keep_cover(f, p); refresh(); return 0; }
    case STARTED: { std::unique_ptr<wstring> f((wstring *)b); toast.clear(); if (auto *g = find_game(*f)) { g->played = time(nullptr); library.save(); } library_changed(); return 0; }
    case EDITING: toast.clear(); refresh(); return 0;
    case FAILED: { std::unique_ptr<std::pair<wstring, wstring>> p((std::pair<wstring, wstring> *)b); std::erase_if(running, [&](auto &r) { return r.file == p->first; }); say(p->second, true); return 0; }
    case ENDED: { std::unique_ptr<Ended> e((Ended *)b); std::erase_if(running, [&](auto &r) { return r.file == e->file; }); if (auto *g = find_game(e->file)) { g->seconds += e->seconds; library.save(); } refresh(); return 0; }
    case COVER_TAKEN: { std::unique_ptr<wstring> f((wstring *)b); none.erase(*f); if (auto i = covers.find(*f); i != covers.end()) { drop(i->second.bitmap); covers.erase(i); } refresh(); return 0; }
    case WM_DESTROY: for (auto &r : running) if (auto *g = find_game(r.file); g && g->played) g->seconds += (int)((GetTickCount64() - r.since) / 1000); library.save(); { std::lock_guard l(cover_lock); cover_stop = true; } cover_wake.notify_all(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}

/* For tests: draws the window into a file instead of on the screen.
   --picture file.png width height scale [view=favourites|recent|about|MACHINE] [search=text] [select=n] [over=n] [scroll=n] [toast=text] */
static int picture(int n, wchar_t **a) {
    if (n < 6) return 2;
    offscreen = true; width = (float)_wtof(a[3]); height = (float)_wtof(a[4]); float s = (float)_wtof(a[5]); if (!library.folder.empty()) { std::vector<Game> f; if (scan(library.folder, f)) library.replace(std::move(f)); else cannot_read = true; } build_rail(); choose();
    for (int i = 6; i < n; i++) { wstring t = a[i], v = t.substr(t.find(L'=') + 1); auto is = [&](const wchar_t *k) { return !t.compare(0, wcslen(k), k); };
        if (is(L"view=")) { view = v == L"favourites" ? FAVOURITES : v == L"recent" ? RECENT : v == L"about" ? ABOUT : MACHINE; machine = v; choose(); } if (is(L"search=")) { search = v; choose(); } if (is(L"select=")) selected = _wtoi(v.c_str()); if (is(L"over=")) hot = { PART_PLAY, _wtoi(v.c_str()) }; if (is(L"scroll=")) scroll_by((float)_wtof(v.c_str())); if (is(L"toast=")) toast = v; }
    IWICBitmap *b = nullptr; IWICStream *st = nullptr; IWICBitmapEncoder *e = nullptr; IWICBitmapFrameEncode *f = nullptr; WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA; UINT w = (UINT)(width * s), h = (UINT)(height * s);
    imaging->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &b); if (FAILED(factory->CreateWicBitmapRenderTarget(b, RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, PixelFormat(), 96 * s, 96 * s), &target))) return 3;
    target->CreateSolidColorBrush(ColorF(0), &brush); target->BeginDraw(); draw(); if (FAILED(target->EndDraw())) return 4;
    imaging->CreateStream(&st); if (FAILED(st->InitializeFromFilename(a[2], GENERIC_WRITE))) return 5;
    imaging->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e); e->Initialize(st, WICBitmapEncoderNoCache); e->CreateNewFrame(&f, nullptr); f->Initialize(nullptr); f->SetSize(w, h); f->SetPixelFormat(&format); f->WriteSource(b, nullptr); f->Commit(); return FAILED(e->Commit());
}
int WINAPI wWinMain(HINSTANCE self, HINSTANCE, PWSTR, int show) {
    (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); if (!make_tools()) { MessageBoxW(nullptr, L"Windows could not start Direct2D, which OpenFruit draws with.", L"OpenFruit", MB_ICONERROR); return 1; }
    int n; wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &n);
    library.load(); if (n > 1 && !wcscmp(a[1], L"--picture")) return picture(n, a);
    wstring id = L"OpenFruit launcher " + data_folder(); std::replace(id.begin(), id.end(), L'\\', L'/'); CreateMutexW(nullptr, FALSE, id.c_str());
    if (GetLastError() == ERROR_ALREADY_EXISTS) { if (HWND other = FindWindowW(L"OpenFruitLauncher", nullptr)) { if (IsIconic(other)) ShowWindow(other, SW_RESTORE); SetForegroundWindow(other); } return 0; }
    /* Dark menus. Windows has no official way to ask for them, so this does nothing where the function is not there. */
    if (HMODULE u = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) if (auto f = (int(WINAPI *)(int))(void *)GetProcAddress(u, MAKEINTRESOURCEA(135))) f(2);
    BOOL on = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &on, 0); animations = on; edit_brush = CreateSolidBrush(RGB(0x27, 0x20, 0x19)); build_rail(); choose();
    WNDCLASSEXW c = {}; c.cbSize = sizeof c; c.style = CS_DBLCLKS; c.lpfnWndProc = handle; c.hInstance = self; c.hIcon = LoadIconW(self, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.lpszClassName = L"OpenFruitLauncher"; RegisterClassExW(&c);
    float k = (float)GetDpiForSystem() / 96; HWND w = CreateWindowExW(0, c.lpszClassName, L"OpenFruit", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, (int)(1280 * k), (int)(820 * k), nullptr, nullptr, self, nullptr); if (!w) return 1;
    edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, w, nullptr, self, nullptr); SendMessageW(edit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Search games"); SendMessageW(edit, EM_SETLIMITTEXT, 100, 0); SetWindowSubclass(edit, edit_keys, 1, 0);
    COLORREF bar = RGB(0x12, 0x0F, 0x0D); DwmSetWindowAttribute(w, 20 /* dark title bar */, &on, sizeof on); on = TRUE; DwmSetWindowAttribute(w, 20, &on, sizeof on); DwmSetWindowAttribute(w, 35 /* its colour, Windows 11 */, &bar, sizeof bar);
    window = w; RECT r; GetClientRect(w, &r); SendMessageW(w, WM_SIZE, 0, MAKELPARAM(r.right, r.bottom)); std::thread worker(cover_worker); start_scan(); ShowWindow(w, show); SetFocus(w);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    worker.join(); return 0;
}
