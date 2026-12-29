/* The layout editor. OpenFruitPlayer.exe --edit game.gam or layout.fml
   On the left the layout, on the right the settings of what is chosen in it. Nothing is written before Save, and the first time that keeps the layout as it came next to it. */
#define NOMINMAX
#include "editor.h"
#include "../layout/edit.h"
#include "../scene/scene.h"
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <d2d1.h>
#include <d2d1helper.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <wincodec.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <optional>
using D2D1::RectF; using D2D1::Point2F; using D2D1::SizeU; using D2D1::ColorF; using D2D1::Matrix3x2F; using D2D1::RoundedRect; using D2D1::BitmapProperties; using D2D1::PixelFormat; using D2D1::RenderTargetProperties; using D2D1::HwndRenderTargetProperties; using D2D1::StrokeStyleProperties; using std::wstring; namespace fs = std::filesystem;
namespace {
enum : UINT32 { GROUND = 0x191512, RAIL = 0x120F0D, CARD = 0x272019, RAISED = 0x332A22, LINE = 0x43382E, TEXT = 0xF6EEE3, QUIET = 0xB5A796, CHERRY = 0xD8273A, AMBER = 0xFFB62E };
constexpr float BAR = 44, PANEL = 330, HEAD = 64, ROW = 27, NAME_W = 158, FOOT = 30;
Layout layout; std::unique_ptr<Editing> edits; std::unique_ptr<Scene> scene; fs::path file; wstring title, note; Bytes original; bool note_bad;
std::vector<size_t> chosen; std::vector<Property> rows; std::vector<Item> clipboard; int hot_row = -1, hot_menu = -1, typing_row = -1; bool want_key, all_lit, outlines, fitted = true, offscreen; float zoom = 1, pan_x, pan_y, panel_scroll, width = 1200, height = 800;
enum class Drag { NONE, MOVE, SIZE, FRAME, PAN } drag; int side; float from_x, from_y, now_x, now_y; bool moved; std::vector<Rect> places;      // side: which edges a handle moves, 1 left, 2 top, 4 right, 8 bottom
HWND window, box; HFONT box_font; HBRUSH box_brush; ID2D1Factory *factory; IDWriteFactory *writer; IWICImagingFactory *imaging; ID2D1RenderTarget *target; ID2D1HwndRenderTarget *window_target; ID2D1SolidColorBrush *brush; ID2D1Bitmap *picture; ID2D1StrokeStyle *dashes;
IDWriteTextFormat *body, *strong, *small_text, *row_text; std::function<int(const std::vector<std::pair<int, wstring>> &, POINT)> ask;
template <class T> void drop(T *&t) { if (t) t->Release(); t = nullptr; }
wstring wide(const std::string &s) { wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()); return w; }
std::string narrow(const wstring &s) { std::string r((size_t)WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr), 0); WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), (int)r.size(), nullptr, nullptr); return r; }
void refresh() { if (window) InvalidateRect(window, nullptr, FALSE); }
void say(const wstring &s, bool bad = false) { note = s; note_bad = bad; refresh(); }
bool is_chosen(size_t i) { return std::find(chosen.begin(), chosen.end(), i) != chosen.end(); }

/* ---- After changes ---- */
void name_window() { if (window) SetWindowTextW(window, ((edits->changed() ? L"* " : L"") + title + L", layout editor").c_str()); }
void end_typing(bool keep);
void choose_rows() { rows.clear(); if (chosen.empty()) return; rows = properties(layout.items[chosen[0]]); if (chosen.size() > 1) std::erase_if(rows, [](const Property &p) { return p.what == What::LEFT || p.what == What::TOP; }); }
void choose(std::vector<size_t> what) { end_typing(true); chosen = std::move(what); want_key = false; panel_scroll = 0; choose_rows(); refresh(); }
void rebuild(const std::vector<size_t> &only = {}) {                                       // only: these have changed, and no others were added, removed or moved to the front or back
    static Outputs out; out.lamp.fill(all_lit ? 255 : 0); out.digit.fill(all_lit ? 0xFFFFFFFF : 0); out.digit_light.fill(all_lit ? 255 : 0); std::vector<const Item *> which; for (size_t i : only) which.push_back(&layout.items[i]);
    if (which.empty() || !scene || !scene->renew(which, out)) { scene = std::make_unique<Scene>(layout); scene->update(out); } scene->changed.clear(); drop(picture); std::erase_if(chosen, [](size_t i) { return i >= layout.items.size(); }); choose_rows(); name_window(); refresh();
}
float canvas_w() { return std::max(100.f, width - PANEL); } float canvas_h() { return std::max(100.f, height - BAR - FOOT); }
void fit() { const float w = (float)scene->canvas.width, h = (float)scene->canvas.height; zoom = std::clamp(std::min((canvas_w() - 32) / w, (canvas_h() - 32) / h), 0.05f, 2.f); pan_x = (canvas_w() - w * zoom) / 2; pan_y = BAR + (canvas_h() - h * zoom) / 2; fitted = true; }
void zoom_to(float z, float x, float y) { z = std::clamp(z, 0.05f, 16.f); pan_x = x - (x - pan_x) * z / zoom; pan_y = y - (y - pan_y) * z / zoom; zoom = z; fitted = false; refresh(); }
bool can_choose(const Item &i) { return !i.screen && i.kind != Kind::screen; }
Rect place_of(const Item &i) { return { i.left, i.top, i.left + i.width, i.top + i.height }; }
std::vector<size_t> all_at(int x, int y) { std::vector<size_t> r; for (size_t n = layout.items.size(); n--;) { const Rect p = place_of(layout.items[n]); if (can_choose(layout.items[n]) && x >= p.left && x < p.right && y >= p.top && y < p.bottom) r.push_back(n); } return r; }

/* ---- Files ---- */
bool write_file(const fs::path &to, const Bytes &b) {
    fs::path part = to; part += L".new"; { std::ofstream f(part, std::ios::binary); f.write((const char *)b.data(), (std::streamsize)b.size()); if (!f.flush()) return false; } return MoveFileExW(part.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING);
}
fs::path first_one() { fs::path p = file; p += L".original"; return p; }
bool save() {
    end_typing(true); std::error_code e; const Bytes b = write_layout(layout); Layout again; std::string why;
    if (!read_layout(b, again, why) || again.items.size() != layout.items.size()) { say(L"The layout was not saved, because it could not be read back: " + wide(why), true); return false; }
    if (!original.empty() && !fs::exists(first_one(), e) && !write_file(first_one(), original)) { say(L"The layout was not saved, because the first one could not be kept. Is there room, and can the folder be written to?", true); return false; }
    if (!write_file(file, b)) { say(L"The layout could not be saved. Is there room, and can the folder be written to?", true); return false; }
    edits->now_saved(); name_window(); say(L"Saved. The game shows it the next time it starts."); return true;
}
wstring ask_file(bool to_save, const wchar_t *kinds, const wchar_t *extension, const wstring &name = L"") {
    wchar_t path[1024] = {}; wcsncpy(path, name.c_str(), 1000); OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = window; o.lpstrFilter = kinds; o.lpstrFile = path; o.nMaxFile = 1024; o.lpstrDefExt = extension; o.Flags = OFN_NOCHANGEDIR | (to_save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST); return (to_save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) ? path : L"";
}
const wchar_t PICTURES[] = L"Pictures\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.webp\0Every file\0*.*\0", PNG[] = L"PNG\0*.png\0";
bool read_picture(const wstring &path, Image &im) {
    IWICBitmapDecoder *d = nullptr; IWICBitmapFrameDecode *f = nullptr; IWICFormatConverter *c = nullptr; UINT w = 0, h = 0; bool good = false;
    if (SUCCEEDED(imaging->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &f)) && SUCCEEDED(imaging->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(f, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(c->GetSize(&w, &h)) && w && h && w <= 8192 && h <= 8192)
        { im.width = (int)w; im.height = (int)h; im.pixels.resize((size_t)w * h); good = SUCCEEDED(c->CopyPixels(nullptr, w * 4, w * h * 4, (BYTE *)im.pixels.data())); }
    drop(c); drop(f); drop(d); return good;
}
bool write_png(const wstring &path, int w, int h, const uint32_t *pixels, bool see_through) {
    IWICBitmap *b = nullptr; IWICFormatConverter *c = nullptr; IWICStream *s = nullptr; IWICBitmapEncoder *e = nullptr; IWICBitmapFrameEncode *f = nullptr; WICPixelFormatGUID format = see_through ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat24bppBGR;
    const bool good = SUCCEEDED(imaging->CreateBitmapFromMemory((UINT)w, (UINT)h, see_through ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat32bppBGR, (UINT)w * 4, (UINT)w * (UINT)h * 4, (BYTE *)pixels, &b)) && SUCCEEDED(imaging->CreateFormatConverter(&c)) && SUCCEEDED(c->Initialize(b, format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(imaging->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) && SUCCEEDED(imaging->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e))
        && SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&f, nullptr)) && SUCCEEDED(f->Initialize(nullptr)) && SUCCEEDED(f->SetSize((UINT)w, (UINT)h)) && SUCCEEDED(f->SetPixelFormat(&format)) && SUCCEEDED(f->WriteSource(c, nullptr)) && SUCCEEDED(f->Commit()) && SUCCEEDED(e->Commit());
    drop(f); drop(e); drop(s); drop(c); drop(b); return good;
}

/* ---- Changing ---- */
void change_all(const Property &p, const std::function<void(Item &)> &how) {            // all chosen items of the same kind, or of any kind for settings that all have
    const Kind kind = layout.items[chosen[0]].kind; edits->begin(); for (size_t i : chosen) if (layout.items[i].kind == kind || (!p.own && p.what != What::LAMP)) how(edits->change(i)); rebuild(chosen);
}
void set_text(const Property &p, const wstring &t) {
    if (p.what == What::TEXT) { change_all(p, [&](Item &i) { auto &all = (p.own ? i.own : i.common).texts; if (t.empty()) all.erase(p.tag); else all[p.tag] = narrow(t); }); return; }
    wchar_t *end; uint32_t v;
    if (p.what == What::COLOUR || p.what == What::WINDOW_COLOUR) { const wstring c = !t.empty() && t[0] == L'#' ? t.substr(1) : t; v = (uint32_t)wcstoul(c.c_str(), &end, 16); if (c.size() != 6 || *end) { say(L"A colour is six letters and digits, such as FF8000: red, green and blue.", true); return; } v = p.what == What::COLOUR ? 0xFF000000 | v : (v & 0xFF00) | v >> 16 | (v & 0xFF) << 16; }
    else if (p.what == What::LAMP && (t.empty() || t == L"none")) v = (uint32_t)-2; else if (p.what == What::LAMP && t == L"always") v = (uint32_t)-1; else { v = (uint32_t)wcstol(t.c_str(), &end, 10); if (t.empty() || *end) { say(L"That is not a number.", true); return; } }
    change_all(p, [&](Item &i) { set_property(i, p, v); });
}
uint32_t shown_colour(const Property &p, const Item &i) { const uint32_t v = property_value(i, p); return (p.what == What::WINDOW_COLOUR ? window_colour(v) : v) & 0xFFFFFF; }
wstring key_name(uint32_t k) { wchar_t t[64] = {}; const UINT s = MapVirtualKeyW(k, MAPVK_VK_TO_VSC); const bool far_one = (k >= VK_PRIOR && k <= VK_DOWN) || k == VK_INSERT || k == VK_DELETE; if (!k || !GetKeyNameTextW((LONG)(s << 16 | (far_one ? 1u << 24 : 0)), t, 64)) swprintf(t, 64, k ? L"Key %u" : L"None", k); return t; }
wstring value_text(const Property &p, const Item &i) {
    const Settings &s = p.own ? i.own : i.common; const uint32_t v = property_value(i, p); wchar_t t[80];
    switch (p.what) {
    case What::YES: return v ? L"Yes" : L"No"; case What::COLOUR: case What::WINDOW_COLOUR: swprintf(t, 80, L"%06X", shown_colour(p, i)); return t; case What::KEY: return key_name(v);
    case What::TEXT: { auto k = s.texts.find(p.tag); return k == s.texts.end() ? L"" : wide(k->second); } case What::PICTURE: if (const Image *m = s.image(p.tag)) { swprintf(t, 80, L"%d by %d", m->width, m->height); return t; } return L"None";
    case What::FONT: { auto k = s.fonts.find(p.tag); return k == s.fonts.end() ? L"None" : wide(k->second.name) + L", " + std::to_wstring(std::abs(k->second.size)); } case What::LAMP: return (int)v == -2 ? L"none" : (int)v == -1 ? L"always" : std::to_wstring((int)v);
    case What::BLOCK: { auto k = s.blocks.find(p.tag); return std::to_wstring(k == s.blocks.end() ? 0 : k->second.size()) + L" bytes"; } default: return std::to_wstring((int)v);
    }
}
D2D1_RECT_F row_place(int i) { const float y = BAR + HEAD + (float)i * ROW - panel_scroll; return RectF(width - PANEL, y, width, y + ROW); }
void type_in(int row) {
    if (offscreen) return; const auto r = row_place(row); const float k = (float)GetDpiForWindow(window) / 96; typing_row = row; const wstring t = value_text(rows[(size_t)row], layout.items[chosen[0]]);
    if (box_font) DeleteObject(box_font); box_font = CreateFontW(-(int)(13 * k), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); SendMessageW(box, WM_SETFONT, (WPARAM)box_font, FALSE); SetWindowTextW(box, t.c_str());
    SetWindowPos(box, HWND_TOP, (int)((r.left + NAME_W + 6) * k), (int)((r.top + 4) * k), (int)((PANEL - NAME_W - 16) * k), (int)((ROW - 7) * k), SWP_SHOWWINDOW); SetFocus(box); SendMessageW(box, EM_SETSEL, 0, -1); refresh();
}
void end_typing(bool keep) {
    if (typing_row < 0) return; const int row = typing_row; typing_row = -1; wchar_t t[2000]; GetWindowTextW(box, t, 2000); ShowWindow(box, SW_HIDE); if (GetFocus() == box) SetFocus(window);
    if (keep && !chosen.empty() && row < (int)rows.size()) { const Property p = rows[(size_t)row]; if (value_text(p, layout.items[chosen[0]]) != t) set_text(p, t); } refresh();
}
void change_picture(const Property &p) {
    const Settings &s = p.own ? layout.items[chosen[0]].own : layout.items[chosen[0]].common; const Image *old = s.image(p.tag); POINT at; GetCursorPos(&at);
    switch (ask(old ? std::vector<std::pair<int, wstring>>{ { 1, L"Choose a picture..." }, { 2, L"Save this picture..." }, { 4, L"Make the item as large as the picture" }, { 3, L"Remove" } } : std::vector<std::pair<int, wstring>>{ { 1, L"Choose a picture..." } }, at)) {
    case 1: if (const wstring path = ask_file(false, PICTURES, nullptr); !path.empty()) { Image im; if (read_picture(path, im)) change_all(p, [&](Item &i) { (p.own ? i.own : i.common).images[p.tag] = im; if (i.kind == Kind::lamp && p.own) i.own.numbers[7] = 1; }); else say(L"Windows could not read this picture, or it is larger than 8192 by 8192.", true); } break;
    case 2: if (const wstring path = ask_file(true, PNG, L"png", L"picture.png"); !path.empty() && !write_png(path, old->width, old->height, old->pixels.data(), true)) say(L"The picture could not be saved.", true); break;
    case 3: change_all(p, [&](Item &i) { (p.own ? i.own : i.common).images.erase(p.tag); }); break;
    case 4: { const int w = old->width, h = old->height; edits->begin(); for (size_t i : chosen) edits->place(i, layout.items[i].left, layout.items[i].top, w, h); rebuild(chosen); break; }
    }
}
void change_font(const Property &p) {
    const Item &i = layout.items[chosen[0]]; const auto &fonts = (p.own ? i.own : i.common).fonts; const auto k = fonts.find(p.tag); Font f = k == fonts.end() ? Font{ "Arial", 10, 0, 0, 0 } : k->second; const wstring name = wide(f.name); LOGFONTW l = {}; const uint32_t now = window_colour(f.colour);
    l.lfHeight = f.size < 0 ? f.size : -(f.size * 96 + 36) / 72; l.lfWeight = f.style & 1 ? 700 : 400; l.lfItalic = f.style >> 1 & 1; l.lfUnderline = f.style >> 2 & 1; l.lfStrikeOut = f.style >> 3 & 1; l.lfCharSet = (BYTE)f.charset; wcsncpy(l.lfFaceName, name.c_str(), 31);
    CHOOSEFONTW c = {}; c.lStructSize = sizeof c; c.hwndOwner = window; c.lpLogFont = &l; c.Flags = CF_INITTOLOGFONTSTRUCT | CF_EFFECTS | CF_SCREENFONTS | CF_NOVERTFONTS; c.rgbColors = RGB(now >> 16 & 255, now >> 8 & 255, now & 255); if (!ChooseFontW(&c)) return;
    f.name = narrow(l.lfFaceName); f.size = (c.iPointSize + 5) / 10; f.charset = l.lfCharSet; f.colour = c.rgbColors; f.style = (l.lfWeight >= 600 ? 1 : 0) | (l.lfItalic ? 2 : 0) | (l.lfUnderline ? 4 : 0) | (l.lfStrikeOut ? 8 : 0); change_all(p, [&](Item &t) { (p.own ? t.own : t.common).fonts[p.tag] = f; });
}
void use_row(int row, float x) {
    const Property p = rows[(size_t)row]; const Item &i = layout.items[chosen[0]]; const bool square = x > width - 36;
    switch (p.what) {
    case What::YES: { const uint32_t v = !property_value(i, p); change_all(p, [&](Item &t) { set_property(t, p, v); }); break; }
    case What::COLOUR: case What::WINDOW_COLOUR: if (!square) { type_in(row); break; } { static COLORREF own[16]; const uint32_t v = shown_colour(p, i); CHOOSECOLORW c = {}; c.lStructSize = sizeof c; c.hwndOwner = window; c.rgbResult = RGB(v >> 16 & 255, v >> 8 & 255, v & 255); c.lpCustColors = own; c.Flags = CC_RGBINIT | CC_FULLOPEN;
        if (ChooseColorW(&c)) { const uint32_t n = p.what == What::WINDOW_COLOUR ? c.rgbResult : 0xFF000000u | GetRValue(c.rgbResult) << 16 | GetGValue(c.rgbResult) << 8 | GetBValue(c.rgbResult); change_all(p, [&](Item &t) { set_property(t, p, n); }); } } break;
    case What::PICTURE: change_picture(p); break; case What::FONT: change_font(p); break; case What::KEY: want_key = true; say(L"Press the key for this item now. Escape leaves it as it is."); break; case What::BLOCK: break; default: type_in(row);
    }
}
void remove_chosen() { if (chosen.empty()) return; auto c = chosen; std::sort(c.rbegin(), c.rend()); edits->begin(); for (size_t i : c) edits->remove(i); choose({}); rebuild(); }
void add_items(std::vector<Item> items, int by) { if (items.empty()) return; edits->begin(); std::vector<size_t> now; for (Item &i : items) { i.left += by; i.top += by; now.push_back(layout.items.size()); edits->add(layout.items.size(), std::move(i)); } rebuild(); choose(now); }
std::vector<Item> copies() { auto c = chosen; std::sort(c.begin(), c.end()); std::vector<Item> r; for (size_t i : c) r.push_back(layout.items[i]); return r; }
void order(int to) {                                                                    // -2 to the back, -1 one back, 1 one forward, 2 to the front
    if (chosen.empty()) return; auto c = chosen; std::sort(c.begin(), c.end()); if (to > 0) std::reverse(c.begin(), c.end()); edits->begin(); std::vector<size_t> now; const size_t last = layout.items.size() - 1;
    size_t back = 0; if (to < 0) while (back <= last && layout.items[back].kind == Kind::background && !is_chosen(back)) back++;      // the background stays behind everything
    size_t n = 0; for (size_t i : c) { size_t k = to == 2 ? last - n : to == 1 ? std::min(i + 1, last - n) : to == -1 ? std::max(i ? i - 1 : 0, back + n) : back + n; if (to < 0 && k > i) k = i; edits->move(i, k); now.push_back(k); n++; } rebuild(); chosen = now; choose_rows();
}
void nudge(int x, int y, bool size) { if (chosen.empty()) return; edits->begin(); for (size_t i : chosen) { const Item &t = layout.items[i]; edits->place(i, t.left + (size ? 0 : x), t.top + (size ? 0 : y), t.width + (size ? x : 0), t.height + (size ? y : 0)); } rebuild(chosen); }
bool may_close() {
    end_typing(true); if (!edits->changed() || offscreen) return true;
    switch (MessageBoxW(window, L"Save the changes to this layout?", title.c_str(), MB_YESNOCANCEL | MB_ICONQUESTION)) { case IDYES: return save(); case IDNO: return true; default: return false; }
}
void go_back_to_first() {
    std::error_code e; if (!fs::exists(first_one(), e)) { say(L"This layout is still the one that came with the game."); return; } if (MessageBoxW(window, L"All changes that were ever saved to this layout are lost.", L"Go back to the first layout?", MB_OKCANCEL | MB_ICONQUESTION) != IDOK) return;
    std::ifstream f(first_one(), std::ios::binary); const Bytes b{ std::istreambuf_iterator<char>(f), {} }; Layout fresh; std::string why; if (!read_layout(b, fresh, why) || !write_file(file, b)) { say(L"The first layout could not be put back.", true); return; }
    layout = std::move(fresh); edits = std::make_unique<Editing>(layout); original = b; choose({}); rebuild(); say(L"This is the layout that came with the game.");
}

/* ---- Menus ---- */
enum Act { SAVE = 1, EXPORT, FIRST, CLOSE, UNDO, REDO, COPY, PASTE, TWIN, REMOVE, ALL, SAME, FRONT, FORWARD, BACKWARD, BACK, LIT, EDGES, FIT, FULL_SIZE, LARGER, SMALLER, NEW = 100, PICK = 1000 };
const wchar_t *const MENUS[] = { L"File", L"Edit", L"Add", L"Arrange", L"View" };
D2D1_RECT_F menu_place(int i) { return RectF(12 + (float)i * 74, 8, 82 + (float)i * 74, 36); }
void act(int a) {
    switch (a) {
    case SAVE: save(); break; case EXPORT: if (const wstring p = ask_file(true, PNG, L"png", file.stem().wstring() + L".png"); !p.empty()) say(write_png(p, scene->canvas.width, scene->canvas.height, scene->canvas.pixels.data(), false) ? L"The picture is saved." : L"The picture could not be saved."); break; case FIRST: go_back_to_first(); break; case CLOSE: SendMessageW(window, WM_CLOSE, 0, 0); break;
    case UNDO: case REDO: end_typing(false); if (a == UNDO ? edits->undo() : edits->redo()) rebuild(); break; case COPY: clipboard = copies(); break; case PASTE: add_items(clipboard, 10); clipboard = copies(); break; case TWIN: add_items(copies(), 10); break; case REMOVE: remove_chosen(); break;
    case ALL: { std::vector<size_t> v; for (size_t i = 0; i < layout.items.size(); i++) if (can_choose(layout.items[i]) && layout.items[i].kind != Kind::background) v.push_back(i); choose(v); break; }
    case SAME: if (!chosen.empty()) { const Kind k = layout.items[chosen[0]].kind; std::vector<size_t> v = { chosen[0] }; for (size_t i = 0; i < layout.items.size(); i++) if (i != v[0] && can_choose(layout.items[i]) && layout.items[i].kind == k) v.push_back(i); choose(v); } break;
    case FRONT: order(2); break; case FORWARD: order(1); break; case BACKWARD: order(-1); break; case BACK: order(-2); break;
    case LIT: all_lit = !all_lit; rebuild(); break; case EDGES: outlines = !outlines; refresh(); break; case FIT: fit(); refresh(); break; case FULL_SIZE: zoom_to(1, canvas_w() / 2, BAR + canvas_h() / 2); break; case LARGER: zoom_to(zoom * 1.25f, canvas_w() / 2, BAR + canvas_h() / 2); break; case SMALLER: zoom_to(zoom / 1.25f, canvas_w() / 2, BAR + canvas_h() / 2); break;
    default: if (a >= PICK) choose({ (size_t)(a - PICK) }); else if (a >= NEW) {
        const Kind k = kinds_to_add()[(size_t)(a - NEW)]; Item i = new_item(k, layout); if (k == Kind::background) { edits->begin(); edits->add(0, std::move(i)); rebuild(); choose({ 0 }); break; }
        i.left = std::clamp((int)((canvas_w() / 2 - pan_x) / zoom), 0, scene->canvas.width) - i.width / 2; i.top = std::clamp((int)((BAR + canvas_h() / 2 - pan_y) / zoom), 0, scene->canvas.height) - i.height / 2; std::vector<Item> v; v.push_back(std::move(i)); add_items(std::move(v), 0); }
    }
}
int show_menu(const std::vector<std::pair<int, wstring>> &items, POINT at) {
    HMENU m = CreatePopupMenu(); for (const auto &[n, s] : items) if (s.empty()) AppendMenuW(m, MF_SEPARATOR, 0, nullptr); else AppendMenuW(m, MF_STRING | (n == LIT && all_lit ? MF_CHECKED : 0u) | (n == EDGES && outlines ? MF_CHECKED : 0u), (UINT_PTR)n, s.c_str());
    const int r = TrackPopupMenu(m, TPM_RETURNCMD, at.x, at.y, 0, window, nullptr); DestroyMenu(m); return r;
}
void open_menu(int i) {
    std::vector<std::pair<int, wstring>> m; switch (i) {
    case 0: m = { { SAVE, L"Save\tCtrl+S" }, { EXPORT, L"Save a picture of the layout..." }, { 0, L"" }, { FIRST, L"Go back to the layout that came with the game..." }, { 0, L"" }, { CLOSE, L"Close" } }; break;
    case 1: m = { { UNDO, L"Undo\tCtrl+Z" }, { REDO, L"Redo\tCtrl+Y" }, { 0, L"" }, { COPY, L"Copy\tCtrl+C" }, { PASTE, L"Paste\tCtrl+V" }, { TWIN, L"Duplicate\tCtrl+D" }, { REMOVE, L"Remove\tDel" }, { 0, L"" }, { ALL, L"Choose everything\tCtrl+A" }, { SAME, L"Choose all of this kind" } }; break;
    case 2: for (size_t k = 0; k < kinds_to_add().size(); k++) m.push_back({ NEW + (int)k, wide(kind_name(kinds_to_add()[k])) }); break;
    case 3: m = { { FRONT, L"To the front\tCtrl+Shift+Up" }, { FORWARD, L"Forward\tCtrl+Up" }, { BACKWARD, L"Backward\tCtrl+Down" }, { BACK, L"To the back\tCtrl+Shift+Down" } }; break;
    default: m = { { LIT, L"Everything lit\tL" }, { EDGES, L"Edges of all items\tE" }, { 0, L"" }, { FIT, L"Whole layout\tCtrl+0" }, { FULL_SIZE, L"Real size\tCtrl+1" }, { LARGER, L"Larger\tCtrl++" }, { SMALLER, L"Smaller\tCtrl+-" } };
    }
    const auto r = menu_place(i); const float k = (float)GetDpiForWindow(window) / 96; POINT p = { (LONG)(r.left * k), (LONG)((r.bottom + 4) * k) }; ClientToScreen(window, &p); act(show_menu(m, p));
}

/* ---- Drawing ---- */
ID2D1SolidColorBrush *ink(UINT32 c, float strength = 1) { brush->SetColor(ColorF(c, strength)); return brush; }
void write(const wstring &s, IDWriteTextFormat *f, const D2D1_RECT_F &r, UINT32 c, DWRITE_TEXT_ALIGNMENT a = DWRITE_TEXT_ALIGNMENT_LEADING) { f->SetTextAlignment(a); target->DrawText(s.c_str(), (UINT32)s.size(), f, r, ink(c), D2D1_DRAW_TEXT_OPTIONS_CLIP); }
D2D1_RECT_F on_window(Rect r) { return RectF(pan_x + (float)r.left * zoom, pan_y + (float)r.top * zoom, pan_x + (float)r.right * zoom, pan_y + (float)r.bottom * zoom); }
Rect dragged(const Rect &p) {
    const int dx = (int)std::lround((now_x - from_x) / zoom), dy = (int)std::lround((now_y - from_y) / zoom); Rect r = p; if (drag == Drag::MOVE) { r.left += dx; r.right += dx; r.top += dy; r.bottom += dy; }
    if (drag == Drag::SIZE) { if (side & 1) r.left = std::min(r.left + dx, r.right - 1); if (side & 2) r.top = std::min(r.top + dy, r.bottom - 1); if (side & 4) r.right = std::max(r.right + dx, r.left + 1); if (side & 8) r.bottom = std::max(r.bottom + dy, r.top + 1); } return r;
}
constexpr int HANDLES[8] = { 1 | 2, 2, 4 | 2, 4, 4 | 8, 8, 1 | 8, 1 };
D2D1_POINT_2F handle_at(const D2D1_RECT_F &r, int s) { return Point2F(s & 1 ? r.left : s & 4 ? r.right : (r.left + r.right) / 2, s & 2 ? r.top : s & 8 ? r.bottom : (r.top + r.bottom) / 2); }
void draw() {
    target->SetTransform(Matrix3x2F::Identity()); target->Clear(ColorF(GROUND)); const Paint &c = scene->canvas; if (fitted) fit();
    if (!picture) target->CreateBitmap(SizeU((UINT32)c.width, (UINT32)c.height), c.pixels.data(), (UINT32)c.width * 4, BitmapProperties(PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE)), &picture);
    target->PushAxisAlignedClip(RectF(0, BAR, width - PANEL, height - FOOT), D2D1_ANTIALIAS_MODE_ALIASED); if (picture) target->DrawBitmap(picture, on_window(c.all()), 1, zoom >= 1.5f ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    if (outlines) for (const Item &i : layout.items) if (can_choose(i)) target->DrawRectangle(on_window(place_of(i)), ink(i.common.number(7, 1) ? 0x6FB7FF : 0x9A9A9A, .8f), 1);
    for (size_t n = 0; n < chosen.size(); n++) {
        const Rect p = place_of(layout.items[chosen[n]]); const auto r = on_window(drag == Drag::MOVE || drag == Drag::SIZE ? dragged(p) : p); target->DrawRectangle(r, ink(0), 3); target->DrawRectangle(r, ink(AMBER), 1.4f);
        if (chosen.size() == 1) for (int s : HANDLES) { const auto h = handle_at(r, s); target->FillRectangle(RectF(h.x - 4, h.y - 4, h.x + 4, h.y + 4), ink(0)); target->FillRectangle(RectF(h.x - 3, h.y - 3, h.x + 3, h.y + 3), ink(AMBER)); }
    }
    if (drag == Drag::FRAME && moved) { const auto r = RectF(std::min(from_x, now_x), std::min(from_y, now_y), std::max(from_x, now_x), std::max(from_y, now_y)); target->FillRectangle(r, ink(AMBER, .15f)); target->DrawRectangle(r, ink(AMBER), 1, dashes); }
    target->PopAxisAlignedClip();
    target->FillRectangle(RectF(0, 0, width, BAR), ink(RAIL)); for (int i = 0; i < 5; i++) { const auto r = menu_place(i); if (hot_menu == i) target->FillRoundedRectangle(RoundedRect(r, 6, 6), ink(RAISED)); write(MENUS[i], body, r, TEXT, DWRITE_TEXT_ALIGNMENT_CENTER); }
    write(title, body, RectF(400, 0, width - 16, BAR), QUIET, DWRITE_TEXT_ALIGNMENT_TRAILING);
    /* the settings */
    const float x = width - PANEL; target->FillRectangle(RectF(x, BAR, width, height), ink(RAIL)); target->DrawLine(Point2F(x, BAR), Point2F(x, height), ink(LINE));
    if (chosen.empty()) { write(L"Nothing chosen", strong, RectF(x + 16, BAR + 8, width - 12, BAR + 36), TEXT); write(L"Click something in the layout to change it, and click again for what is behind it. Add makes something new.\n\nDrag to move. Shift adds to what is chosen. Drag the background to choose everything in a frame. The arrow keys move by one, with Shift they change the size.\n\nRight button: everything at that place.", small_text, RectF(x + 16, BAR + 44, width - 16, BAR + 300), QUIET); }
    else {
        const Item &i = layout.items[chosen[0]]; const wstring name = wide(kind_name(i.kind)); write(chosen.size() == 1 ? name : std::to_wstring(chosen.size()) + L" items", strong, RectF(x + 16, BAR + 6, width - 12, BAR + 36), TEXT);
        write(chosen.size() == 1 ? L"Item " + std::to_wstring(chosen[0] + 1) + L" of " + std::to_wstring(layout.items.size()) : L"Settings of \u201C" + name + L"\u201D change for all of that kind", small_text, RectF(x + 16, BAR + 36, width - 12, BAR + 58), QUIET);
        target->PushAxisAlignedClip(RectF(x + 1, BAR + HEAD, width, height), D2D1_ANTIALIAS_MODE_ALIASED);
        for (int n = 0; n < (int)rows.size(); n++) {
            const auto r = row_place(n); if (r.bottom < BAR + HEAD || r.top > height) continue; const Property &p = rows[(size_t)n]; if (n == hot_row) target->FillRectangle(RectF(r.left + 1, r.top, r.right, r.bottom), ink(CARD)); target->DrawLine(Point2F(r.left + 16, r.bottom), Point2F(r.right - 10, r.bottom), ink(LINE, .5f));
            write(wide(p.name), row_text, RectF(r.left + 16, r.top + 5, r.left + NAME_W, r.bottom), QUIET); if (n == typing_row) continue; const bool colour = p.what == What::COLOUR || p.what == What::WINDOW_COLOUR;
            write(want_key && p.what == What::KEY && n == hot_row ? L"Press a key" : value_text(p, i), row_text, RectF(r.left + NAME_W + 8, r.top + 5, r.right - (colour ? 38.f : 10.f), r.bottom), p.what == What::BLOCK ? QUIET : TEXT);
            if (colour) { const auto s = RectF(r.right - 32, r.top + 5, r.right - 12, r.bottom - 5); target->FillRoundedRectangle(RoundedRect(s, 3, 3), ink(shown_colour(p, i))); target->DrawRoundedRectangle(RoundedRect(s, 3, 3), ink(QUIET), 1); }
        }
        target->PopAxisAlignedClip();
    }
    target->FillRectangle(RectF(0, height - FOOT, width - PANEL, height), ink(note_bad && !note.empty() ? 0x5B1A22 : RAIL)); wchar_t t[80]; swprintf(t, 80, L"%d by %d, %d%%", c.width, c.height, (int)std::lround(zoom * 100)); write(t, small_text, RectF(width - PANEL - 200, height - FOOT + 7, width - PANEL - 14, height), QUIET, DWRITE_TEXT_ALIGNMENT_TRAILING); write(note, small_text, RectF(16, height - FOOT + 7, width - PANEL - 190, height), TEXT);
}
void paint() {
    PAINTSTRUCT ps; BeginPaint(window, &ps); RECT r; GetClientRect(window, &r); const float dpi = (float)GetDpiForWindow(window);
    if (!window_target) { if (FAILED(factory->CreateHwndRenderTarget(RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE), dpi, dpi), HwndRenderTargetProperties(window, SizeU((UINT32)r.right, (UINT32)r.bottom)), &window_target))) { EndPaint(window, &ps); return; } target = window_target; target->CreateSolidColorBrush(ColorF(0), &brush); }
    target->BeginDraw(); draw(); if (target->EndDraw() == D2DERR_RECREATE_TARGET) { drop(picture); drop(brush); drop(window_target); target = nullptr; refresh(); } EndPaint(window, &ps);
}

/* ---- Mouse and keys ---- */
int row_at(float x, float y) { if (chosen.empty() || x < width - PANEL || y < BAR + HEAD) return -1; const int n = (int)((y - BAR - HEAD + panel_scroll) / ROW); return n < (int)rows.size() ? n : -1; }
int side_at(float x, float y) { if (chosen.size() == 1) { const auto r = on_window(place_of(layout.items[chosen[0]])); for (int s : HANDLES) { const auto h = handle_at(r, s); if (std::fabs(x - h.x) <= 6 && std::fabs(y - h.y) <= 6) return s; } } return 0; }
int layout_x(float x) { return (int)std::floor((x - pan_x) / zoom); } int layout_y(float y) { return (int)std::floor((y - pan_y) / zoom); }
std::optional<size_t> other;                                                            // what a click without moving chooses
void down(float x, float y, bool add) {
    end_typing(true); note.clear(); want_key = false; from_x = now_x = x; from_y = now_y = y; moved = false; other.reset();
    if (y < BAR) { for (int i = 0; i < 5; i++) { const auto r = menu_place(i); if (!offscreen && x >= r.left && x < r.right) open_menu(i); } return; }
    if (x >= width - PANEL) { if (const int n = row_at(x, y); n >= 0) { hot_row = n; use_row(n, x); } return; } if (y >= height - FOOT) return;
    if ((side = side_at(x, y))) { drag = Drag::SIZE; return; }
    const auto here = all_at(layout_x(x), layout_y(y)); if (here.empty()) { if (!add) choose({}); drag = Drag::FRAME; return; }
    if (add) { auto c = chosen; if (is_chosen(here[0])) std::erase(c, here[0]); else c.push_back(here[0]); choose(c); drag = Drag::NONE; return; }
    const auto at = std::find_if(here.begin(), here.end(), is_chosen); if (at == here.end()) choose({ here[0] }); else other = at + 1 == here.end() ? here[0] : at[1];
    const Kind kind = layout.items[at == here.end() ? here[0] : *at].kind; drag = kind == Kind::background ? Drag::FRAME : Drag::MOVE; refresh();
}
void mouse(float x, float y) {
    if (drag == Drag::PAN) { pan_x += x - now_x; pan_y += y - now_y; fitted = false; } if (drag != Drag::NONE && std::hypot(x - from_x, y - from_y) > 3) moved = true; now_x = x; now_y = y; if (drag != Drag::NONE) { refresh(); return; }
    const int row = row_at(x, y); int m = -1; for (int i = 0; i < 5; i++) { const auto r = menu_place(i); if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) m = i; } if (!want_key && (row != hot_row || m != hot_menu)) { hot_row = row; hot_menu = m; refresh(); }
}
void up() {
    const Drag was = drag;
    if (moved && (was == Drag::MOVE || was == Drag::SIZE)) { edits->begin(); for (size_t i : chosen) { const Rect r = dragged(place_of(layout.items[i])); edits->place(i, r.left, r.top, r.right - r.left, r.bottom - r.top); } drag = Drag::NONE; rebuild(chosen); }
    else if (moved && was == Drag::FRAME) { std::vector<size_t> v; const int l = layout_x(std::min(from_x, now_x)), t = layout_y(std::min(from_y, now_y)), r = layout_x(std::max(from_x, now_x)), b = layout_y(std::max(from_y, now_y)); for (size_t i = 0; i < layout.items.size(); i++) { const Rect p = place_of(layout.items[i]); if (can_choose(layout.items[i]) && layout.items[i].kind != Kind::background && p.left >= l && p.top >= t && p.right <= r + 1 && p.bottom <= b + 1) v.push_back(i); } choose(v); }
    else if (!moved && other && was != Drag::NONE) choose({ *other });
    drag = Drag::NONE; other.reset(); refresh();
}
bool key(int k, bool control, bool shift) {
    if (want_key) { want_key = false; note.clear(); if (k != VK_ESCAPE && hot_row >= 0 && hot_row < (int)rows.size()) { const Property p = rows[(size_t)hot_row]; if (p.what == What::KEY) change_all(p, [&](Item &i) { set_property(i, p, (uint32_t)k); i.common.numbers[p.tag == 0x16 ? 0x15 : 0x2A] = 1; }); } refresh(); return true; }
    if (control) switch (k) {
    case 'S': act(SAVE); return true; case 'Z': act(shift ? REDO : UNDO); return true; case 'Y': act(REDO); return true; case 'C': act(COPY); return true; case 'X': act(COPY); act(REMOVE); return true; case 'V': act(PASTE); return true; case 'D': act(TWIN); return true; case 'A': act(ALL); return true;
    case VK_UP: act(shift ? FRONT : FORWARD); return true; case VK_DOWN: act(shift ? BACK : BACKWARD); return true; case '0': act(FIT); return true; case '1': act(FULL_SIZE); return true; case VK_OEM_PLUS: case VK_ADD: act(LARGER); return true; case VK_OEM_MINUS: case VK_SUBTRACT: act(SMALLER); return true; default: return false;
    }
    switch (k) { case VK_LEFT: nudge(-1, 0, shift); break; case VK_RIGHT: nudge(1, 0, shift); break; case VK_UP: nudge(0, -1, shift); break; case VK_DOWN: nudge(0, 1, shift); break; case VK_DELETE: act(REMOVE); break; case 'L': act(LIT); break; case 'E': act(EDGES); break; case VK_ESCAPE: if (drag != Drag::NONE) { drag = Drag::NONE; refresh(); } else choose({}); break; default: return false; }
    return true;
}
void wheel(float x, float y, float d, bool control, bool shift) {
    end_typing(true); if (x >= width - PANEL) { panel_scroll = std::clamp(panel_scroll - d * ROW * 3, 0.f, std::max(0.f, (float)rows.size() * ROW + BAR + HEAD + 12 - height)); refresh(); }
    else if (control) zoom_to(zoom * std::pow(1.2f, d), x, y); else { (shift ? pan_x : pan_y) += d * 80; fitted = false; refresh(); }
}
WNDPROC box_was;
LRESULT CALLBACK box_keys(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_KEYDOWN && (a == VK_RETURN || a == VK_ESCAPE)) { end_typing(a == VK_RETURN); return 0; } if (m == WM_KEYDOWN && a == VK_TAB) { const int next = typing_row + (GetKeyState(VK_SHIFT) < 0 ? -1 : 1); end_typing(true); if (next >= 0 && next < (int)rows.size()) { const What q = rows[(size_t)next].what; if (q == What::NUMBER || q == What::TEXT || q == What::LAMP || (q >= What::LEFT && q <= What::ITEM_NUMBER)) type_in(next); } return 0; }
    if (m == WM_CHAR && (a == '\r' || a == 27 || a == '\t')) return 0; if (m == WM_KILLFOCUS) { const LRESULT r = CallWindowProcW(box_was, w, m, a, b); end_typing(true); return r; } return CallWindowProcW(box_was, w, m, a, b);
}
LRESULT CALLBACK handle(HWND w, UINT m, WPARAM a, LPARAM b) {
    const float k = 96 / (float)GetDpiForWindow(w), x = (float)GET_X_LPARAM(b) * k, y = (float)GET_Y_LPARAM(b) * k; const bool control = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    switch (m) {
    case WM_PAINT: if (window) { paint(); return 0; } break; case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (a != SIZE_MINIMIZED) { width = (float)LOWORD(b) * k; height = (float)HIWORD(b) * k; if (window_target) window_target->Resize(SizeU(LOWORD(b), HIWORD(b))); if (typing_row >= 0) end_typing(true); refresh(); } return 0;
    case WM_DPICHANGED: { const RECT *r = (const RECT *)b; if (window_target) window_target->SetDpi((float)LOWORD(a), (float)LOWORD(a)); SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_GETMINMAXINFO: { const float s = 1 / k; ((MINMAXINFO *)b)->ptMinTrackSize = { (LONG)(820 * s), (LONG)(480 * s) }; return 0; }
    case WM_LBUTTONDOWN: SetFocus(w); down(x, y, shift || control); if (drag != Drag::NONE) SetCapture(w); return 0; case WM_MOUSEMOVE: mouse(x, y); return 0; case WM_LBUTTONUP: if (drag != Drag::NONE && drag != Drag::PAN) up(); if (GetCapture() == w) ReleaseCapture(); return 0;
    case WM_MBUTTONDOWN: if (x < width - PANEL && drag == Drag::NONE) { drag = Drag::PAN; now_x = x; now_y = y; SetCapture(w); } return 0; case WM_MBUTTONUP: if (drag == Drag::PAN) { drag = Drag::NONE; ReleaseCapture(); } return 0; case WM_CAPTURECHANGED: drag = Drag::NONE; refresh(); return 0;
    case WM_RBUTTONUP: if (x < width - PANEL && y >= BAR && y < height - FOOT && drag == Drag::NONE) {
        const auto here = all_at(layout_x(x), layout_y(y)); std::vector<std::pair<int, wstring>> v; for (size_t i : here) { if (v.size() == 25) break; std::string t; for (int tag : { 0x3F, 0x28 }) if (auto q = layout.items[i].common.texts.find(tag); t.empty() && q != layout.items[i].common.texts.end()) t = q->second; v.push_back({ PICK + (int)i, wide(kind_name(layout.items[i].kind)) + L" " + std::to_wstring(i + 1) + (t.empty() ? L"" : L", " + wide(t.substr(0, 24))) }); }
        if (!chosen.empty()) { v.push_back({ 0, L"" }); v.push_back({ TWIN, L"Duplicate" }); v.push_back({ REMOVE, L"Remove" }); v.push_back({ FRONT, L"To the front" }); v.push_back({ BACK, L"To the back" }); } if (v.empty()) return 0; POINT p = { GET_X_LPARAM(b), GET_Y_LPARAM(b) }; ClientToScreen(w, &p); act(show_menu(v, p)); } return 0;
    case WM_MOUSEWHEEL: { POINT p = { GET_X_LPARAM(b), GET_Y_LPARAM(b) }; ScreenToClient(w, &p); wheel((float)p.x * k, (float)p.y * k, (float)GET_WHEEL_DELTA_WPARAM(a) / WHEEL_DELTA, control, shift); return 0; }
    case WM_SYSKEYDOWN: if (want_key && a == VK_F10) { key((int)a, false, false); return 0; } break; case WM_KEYDOWN: if (key((int)a, control, shift)) return 0; break; case WM_COMMAND: if (!b) act(LOWORD(a)); return 0;
    case WM_CTLCOLOREDIT: SetTextColor((HDC)a, RGB(0xF6, 0xEE, 0xE3)); SetBkColor((HDC)a, RGB(0x33, 0x2A, 0x22)); return (LRESULT)box_brush;
    case WM_SETCURSOR: if (LOWORD(b) == HTCLIENT && (HWND)a == w) { POINT p; GetCursorPos(&p); ScreenToClient(w, &p); const float px = (float)p.x * k, py = (float)p.y * k; const int s = px < width - PANEL && py > BAR ? side_at(px, py) : 0; const bool turn = s == 3 || s == 12, other_turn = s == 6 || s == 9;
        SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(turn ? 32642 : other_turn ? 32643 : s == 1 || s == 4 ? 32644 : s ? 32645 : 32512 /* arrow */))); return TRUE; } break;
    case WM_CLOSE: if (may_close()) DestroyWindow(w); return 0; case WM_QUERYENDSESSION: return may_close(); case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
bool make_tools() {
    (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void **)&factory)) || FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&writer)) || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void **)&imaging))) return false;
    const auto make = [](IDWriteTextFormat **f, DWRITE_FONT_WEIGHT weight, float size, bool middle, bool wrap) { writer->CreateTextFormat(L"Segoe UI", nullptr, weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"en-gb", f); if (middle) (*f)->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER); if (!wrap) (*f)->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP); };
    make(&body, DWRITE_FONT_WEIGHT_NORMAL, 14, true, false); make(&strong, DWRITE_FONT_WEIGHT_SEMI_BOLD, 17, true, false); make(&small_text, DWRITE_FONT_WEIGHT_NORMAL, 12.5f, false, true); make(&row_text, DWRITE_FONT_WEIGHT_NORMAL, 12.5f, false, false); { IDWriteInlineObject *dots = nullptr; const DWRITE_TRIMMING t = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 }; if (SUCCEEDED(writer->CreateEllipsisTrimmingSign(row_text, &dots))) { row_text->SetTrimming(&t, dots); dots->Release(); } } factory->CreateStrokeStyle(StrokeStyleProperties(D2D1_CAP_STYLE_FLAT, D2D1_CAP_STYLE_FLAT, D2D1_CAP_STYLE_FLAT, D2D1_LINE_JOIN_MITER, 10, D2D1_DASH_STYLE_DASH), nullptr, 0, &dashes); return true;
}
/* For tests: does things without a window, and draws the last state into a file. do=click,x,y  shift,x,y  drag,x,y,x,y  key,code  control,code  act,n  set,row name,value  save */
int test(const std::vector<wstring> &what, const wstring &png) {
    offscreen = true; width = 1280; height = 820; fit(); IWICBitmap *b = nullptr; imaging->CreateBitmap((UINT)width, (UINT)height, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &b); if (FAILED(factory->CreateWicBitmapRenderTarget(b, RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, PixelFormat(), 96, 96), &target))) return 4; target->CreateSolidColorBrush(ColorF(0), &brush);
    for (const wstring &s : what) {
        std::vector<wstring> p; for (size_t at = 0;;) { const size_t e = p.size() == 2 && p[0] == L"set" ? wstring::npos : s.find(L',', at); p.push_back(s.substr(at, e == wstring::npos ? e : e - at)); if (e == wstring::npos) break; at = e + 1; } const auto n = [&](size_t i) { return i < p.size() ? (float)_wtof(p[i].c_str()) : 0.f; };
        if (p[0] == L"click" || p[0] == L"shift") { down(n(1), n(2), p[0] == L"shift"); up(); } else if (p[0] == L"drag") { down(n(1), n(2), false); mouse(n(3), n(4)); up(); } else if (p[0] == L"key") key((int)n(1), false, false); else if (p[0] == L"control") key((int)n(1), true, false); else if (p[0] == L"act") act((int)n(1));
        else if (p[0] == L"set" && p.size() == 3) { bool found = false; for (const Property &q : std::vector<Property>(rows)) if (wide(q.name) == p[1]) { found = true; if (q.what == What::YES) { const uint32_t v = p[2] == L"Yes"; change_all(q, [&](Item &i) { set_property(i, q, v); }); } else if (q.what == What::PICTURE) { Image im; if (!read_picture(p[2], im)) return 5; change_all(q, [&](Item &i) { (q.own ? i.own : i.common).images[q.tag] = im; }); } else set_text(q, p[2]); break; } if (!found) return 6; }
        else if (p[0] == L"save") { if (!save()) return 7; } else return 8;
    }
    target->BeginDraw(); draw(); if (FAILED(target->EndDraw())) return 4; std::vector<uint32_t> pixels((size_t)width * (size_t)height); b->CopyPixels(nullptr, (UINT)width * 4, (UINT)pixels.size() * 4, (BYTE *)pixels.data()); return write_png(png, (int)width, (int)height, pixels.data(), false) ? 0 : 9;
}
}
int edit_layout(HINSTANCE self, const fs::path &path, const std::string &name, int show, const std::vector<wstring> &what, const wstring &png) {
    file = path; title = name.empty() ? path.stem().wstring() : wide(name); { std::ifstream f(path, std::ios::binary); original.assign(std::istreambuf_iterator<char>(f), {}); } std::string why;
    if (original.empty() || !read_layout(original, layout, why)) { MessageBoxW(nullptr, (L"The layout cannot be opened: " + (why.empty() ? wstring(L"the file cannot be read") : wide(why)) + L".").c_str(), title.c_str(), MB_ICONERROR | MB_SETFOREGROUND); return 3; }
    edits = std::make_unique<Editing>(layout); ask = show_menu; if (!make_tools()) { MessageBoxW(nullptr, L"Windows could not start Direct2D, which OpenFruit draws with.", L"OpenFruit", MB_ICONERROR); return 3; } rebuild(); if (!png.empty()) return test(what, png);
    box_brush = CreateSolidBrush(RGB(0x33, 0x2A, 0x22)); WNDCLASSEXW c = {}; c.cbSize = sizeof c; c.lpfnWndProc = handle; c.hInstance = self; c.hIcon = LoadIconW(self, MAKEINTRESOURCEW(1)); c.lpszClassName = L"OpenFruitEditor"; RegisterClassExW(&c); const float k = (float)GetDpiForSystem() / 96;
    HWND w = CreateWindowExW(0, c.lpszClassName, L"OpenFruit", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, (int)(1280 * k), (int)(820 * k), nullptr, nullptr, self, nullptr); if (!w) return 3; box = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, w, nullptr, self, nullptr); box_was = (WNDPROC)SetWindowLongPtrW(box, GWLP_WNDPROC, (LONG_PTR)box_keys);
    BOOL on = TRUE; COLORREF bar = RGB(0x12, 0x0F, 0x0D); DwmSetWindowAttribute(w, 20 /* dark title bar */, &on, sizeof on); DwmSetWindowAttribute(w, 35 /* its colour, Windows 11 */, &bar, sizeof bar); window = w; RECT r; GetClientRect(w, &r); SendMessageW(w, WM_SIZE, 0, MAKELPARAM(r.right, r.bottom)); name_window(); ShowWindow(w, show);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
