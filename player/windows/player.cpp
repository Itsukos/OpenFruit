/* The window that plays a game. OpenFruitPlayer.exe game.gam [--memory file] [--muted] [--volume 0 to 100]
   OpenFruitPlayer.exe --edit game.gam or layout.fml opens the layout editor instead.
   One thread runs the machine and its sound at the right speed. The window thread takes over what the machine shows 60 times a second.
   The picture is also in shared memory, named OpenFruitPicture with the number of the process: width, height, how often it changed, and the pixels. The launcher and the tests read it there. */
#define NOMINMAX
#include "audio.h"
#include "about.h"
#include "editor.h"
#include "../controls.h"
#include "../game.h"
#include "../tested.h"
#include <windows.h>
#include <windowsx.h>
#include <d2d1_1.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <timeapi.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <mutex>
#include <optional>
#include <thread>
using std::wstring;
namespace fs = std::filesystem;
extern "C" void chip_message(const char *, ...) {}
static constexpr UINT FRAME = WM_APP + 1; static constexpr int STEP = 10000, AHEAD = SOUND_RATE * 45 / 1000;         // microseconds, samples
static Game game; static std::unique_ptr<Machine> machine; static std::unique_ptr<Scene> scene; static std::unique_ptr<Controls> hands;
static std::mutex lock;                                                                 // for the machine, and what it shows
static std::atomic<bool> closing, frame_sent, muted, resting; static std::atomic<int> ball_keys; static std::atomic<int> loudness = 100;
static HWND window; static ID2D1Factory *factory; static ID2D1HwndRenderTarget *target; static ID2D1DeviceContext *context; static ID2D1Bitmap *picture; static fs::path memory_file, game_file; static std::vector<uint8_t> memory_saved;
static SceneItem *held; static uint32_t *shared; static WINDOWPLACEMENT before_full; static bool full;
template <class T> static void drop(T *&t) { if (t) t->Release(); t = nullptr; }
static wstring wide(const std::string &s) { wstring w((size_t)MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()); return w; }

/* ---- The machine ---- */
static void run() {
    (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED); timeBeginPeriod(1); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL); std::vector<int16_t> sound;
    LARGE_INTEGER ticks, t; QueryPerformanceFrequency(&ticks); auto now = [&] { QueryPerformanceCounter(&t); return (double)t.QuadPart / (double)ticks.QuadPart; }; double done = now(), drawn = 0, stuck = now(); int last = -1;
    {
        Audio audio; float volume = 0;
        while (!closing) {
            double time = now(); int waiting = !muted && audio.open() ? audio.waiting() : -1;
            if (waiting != last) { last = waiting; stuck = time; } if (waiting > 0 && time - stuck > 0.5) waiting = -1;      // an output that stopped must not stop the game
            int steps = 0;
            if (waiting >= 0) { while (waiting + steps * (SOUND_RATE / 100) < AHEAD) steps++; done = time; } else { if (time - done > 0.25) done = time - 0.25; while (done + STEP * 1e-6 <= time) { steps++; done += STEP * 1e-6; } }
            while (steps-- > 0 && !resting) {
                { std::scoped_lock hold(lock); if (ball_keys) machine->roll(((ball_keys >> 2 & 1) - (ball_keys & 1)) * 2, ((ball_keys >> 3 & 1) - (ball_keys >> 1 & 1)) * 2); machine->play(STEP); sound.swap(machine->sound); machine->sound.clear(); }
                float want = (float)loudness * (float)loudness / 10000; volume += (want - volume) * 0.2f; if (waiting >= 0) audio.write(sound.data(), (int)sound.size(), volume);
            }
            if (time - drawn >= 1.0 / 62 && !frame_sent.exchange(true)) { drawn = time; PostMessageW(window, FRAME, 0, 0); }
            Sleep(2);
        }
    }
    timeEndPeriod(1); CoUninitialize();
}
static void save_memory() {
    std::vector<uint8_t> m; { std::scoped_lock hold(lock); m = machine->memory(); } if (m == memory_saved || memory_file.empty()) return;
    std::error_code e; fs::create_directories(memory_file.parent_path(), e); fs::path part = memory_file; part += L".new";
    { std::ofstream f(part, std::ios::binary); f.write((const char *)m.data(), (std::streamsize)m.size()); if (!f.flush()) return; }
    if (MoveFileExW(part.c_str(), memory_file.c_str(), MOVEFILE_REPLACE_EXISTING)) memory_saved = std::move(m);
}
// Where a game keeps its memory when nobody says so: with the user's own things, never in the folder of the game.
static fs::path usual_memory(const fs::path &gam) {
    wchar_t b[1024]; DWORD n = GetEnvironmentVariableW(L"OPENFRUIT_DATA", b, 1024); fs::path data; if (n && n < 1024) data = b; else { n = GetEnvironmentVariableW(L"LOCALAPPDATA", b, 1024); if (!n || n >= 1024) return {}; data = fs::path(b) / L"OpenFruit"; }
    std::error_code e; std::u8string whole = fs::absolute(gam, e).u8string(); uint32_t c = 2166136261u; for (char8_t k : whole) c = (c ^ (uint8_t)k) * 16777619u; swprintf(b, 16, L" %08x.ram", c); return data / L"memory" / (gam.stem().wstring() + b);
}

/* ---- The picture ---- */
struct Fit { float x, y, scale; };
static Fit fit() {
    RECT r; GetClientRect(window, &r); float w = (float)scene->canvas.width, h = (float)scene->canvas.height, k = std::min((float)r.right / w, (float)r.bottom / h); if (std::fabs(k - 1) < 0.004f) k = 1;
    return { std::floor(((float)r.right - w * k) / 2), std::floor(((float)r.bottom - h * k) / 2), k };
}
static void share() { if (!shared) return; const Paint &c = scene->canvas; memcpy(shared + 3, c.pixels.data(), c.pixels.size() * 4); shared[2]++; }
static void frame() {
    static Outputs out; { std::scoped_lock hold(lock); out = machine->out; } frame_sent = false; scene->update(out); if (scene->changed.empty()) return;
    if (picture) for (Rect r : scene->changed) {
        D2D1_RECT_U u = { (UINT32)std::max(r.left, 0), (UINT32)std::max(r.top, 0), (UINT32)std::clamp(r.right, 0, scene->canvas.width), (UINT32)std::clamp(r.bottom, 0, scene->canvas.height) }; if (u.left >= u.right || u.top >= u.bottom) continue;
        picture->CopyFromMemory(&u, scene->canvas.pixels.data() + (size_t)u.top * (size_t)scene->canvas.width + u.left, (UINT32)scene->canvas.width * 4);
    }
    scene->changed.clear(); static ULONGLONG last; if (GetTickCount64() - last > 200) { last = GetTickCount64(); share(); } InvalidateRect(window, nullptr, FALSE);
}
static void forget() { drop(picture); drop(context); drop(target); }
static void paint() {
    PAINTSTRUCT ps; BeginPaint(window, &ps); RECT r; GetClientRect(window, &r); const Paint &c = scene->canvas;
    if (!target) {
        D2D1_RENDER_TARGET_PROPERTIES how = { D2D1_RENDER_TARGET_TYPE_DEFAULT, { DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }, 96, 96, D2D1_RENDER_TARGET_USAGE_NONE, D2D1_FEATURE_LEVEL_DEFAULT }; D2D1_HWND_RENDER_TARGET_PROPERTIES where = { window, { (UINT32)r.right, (UINT32)r.bottom }, D2D1_PRESENT_OPTIONS_NONE };
        if (SUCCEEDED(factory->CreateHwndRenderTarget(&how, &where, &target))) {
            if (FAILED(target->QueryInterface(__uuidof(ID2D1DeviceContext), (void **)&context))) context = nullptr;
            D2D1_BITMAP_PROPERTIES b = { { DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE }, 96, 96 }; if (FAILED(target->CreateBitmap({ (UINT32)c.width, (UINT32)c.height }, c.pixels.data(), (UINT32)c.width * 4, &b, &picture))) forget();
        }
    }
    if (target && !IsIconic(window)) {
        Fit f = fit(); D2D1_RECT_F to = { f.x, f.y, f.x + std::round((float)c.width * f.scale), f.y + std::round((float)c.height * f.scale) }; D2D1_COLOR_F dark = { 0.05f, 0.045f, 0.04f, 1 }; target->BeginDraw(); target->Clear(&dark);
        if (context && f.scale != 1) context->DrawBitmap(picture, &to, 1, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC, nullptr, nullptr); else target->DrawBitmap(picture, &to, 1, f.scale == 1 ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, nullptr);
        if (target->EndDraw() == D2DERR_RECREATE_TARGET) { forget(); InvalidateRect(window, nullptr, FALSE); }
    }
    EndPaint(window, &ps);
}

/* ---- The window ---- */
static void size_window(float scale) {                                                  // so that the picture has this size, if it fits on the screen
    DWORD style = (DWORD)GetWindowLongW(window, GWL_STYLE); MONITORINFO m = { sizeof m, {}, {}, 0 }; GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &m); RECT edge = {}; AdjustWindowRectExForDpi(&edge, style, FALSE, 0, GetDpiForWindow(window));
    int ew = edge.right - edge.left, eh = edge.bottom - edge.top, sw = m.rcWork.right - m.rcWork.left, sh = m.rcWork.bottom - m.rcWork.top; float w = (float)scene->canvas.width, h = (float)scene->canvas.height; scale = std::min({ scale, (float)(sw - ew) / w, (float)(sh - eh) / h });
    int cw = std::max(320, (int)std::round(w * scale)) + ew, ch = std::max(200, (int)std::round(h * scale)) + eh; SetWindowPos(window, nullptr, m.rcWork.left + (sw - cw) / 2, m.rcWork.top + (sh - ch) / 2, cw, ch, SWP_NOZORDER);
}
static void full_screen() {
    DWORD style = (DWORD)GetWindowLongW(window, GWL_STYLE); full = !full;
    if (full) { before_full.length = sizeof before_full; GetWindowPlacement(window, &before_full); MONITORINFO m = { sizeof m, {}, {}, 0 }; GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &m); SetWindowLongW(window, GWL_STYLE, (LONG)(style & ~WS_OVERLAPPEDWINDOW)); SetWindowPos(window, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
    else { SetWindowLongW(window, GWL_STYLE, (LONG)(style | WS_OVERLAPPEDWINDOW)); SetWindowPlacement(window, &before_full); SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED); }
}
static bool parts_on[3];
static void part(Machine::Switch s) { std::scoped_lock hold(lock); parts_on[s] = !parts_on[s]; machine->turn(s, parts_on[s]); }
static SceneItem *item_at(LPARAM p) { Fit f = fit(); return scene->at((int)std::floor(((float)GET_X_LPARAM(p) - f.x) / f.scale), (int)std::floor(((float)GET_Y_LPARAM(p) - f.y) / f.scale)); }
static void let_go() { if (held) { std::scoped_lock hold(lock); hands->press(*held, false); held = nullptr; } }
// A few machines have a trackball. The mouse or the arrow keys turn it.
static void mouse_moved(LPARAM p) {
    static POINT last = { INT_MIN, 0 }; static float rest_x = 0, rest_y = 0; const POINT at = { GET_X_LPARAM(p), GET_Y_LPARAM(p) }; if (last.x == INT_MIN) last = at;
    const float scale = 2 * fit().scale; rest_x += (float)(at.x - last.x) / scale; rest_y += (float)(at.y - last.y) / scale; last = at; const int x = (int)rest_x, y = (int)rest_y; rest_x -= (float)x; rest_y -= (float)y;
    if (x || y) { std::scoped_lock hold(lock); machine->roll(x, y); }
}
static void all_up() { std::scoped_lock hold(lock); ball_keys = 0; hands->release_all(); held = nullptr; }
// Settings are read when a machine is built, so a change builds a new one, as if it was switched off and on.
enum class Keep { MEMORY, NOTHING, FIRST };                                             // what the new one remembers. FIRST: what came with the game
static fs::path choices_file() { return memory_file.empty() ? fs::path() : fs::path(memory_file).replace_extension(L".settings"); }
static void build(Keep keep) {
    std::string why; Game fresh; if (keep == Keep::FIRST && !load_game(game_file, fresh, why)) { MessageBoxW(window, wide(why).c_str(), L"OpenFruit", MB_ICONERROR); return; }
    std::scoped_lock hold(lock); held = nullptr; ball_keys = 0; const auto kept = machine->memory(); hands.reset(); scene.reset(); machine.reset();
    if (keep == Keep::MEMORY) game.memory = kept; else { game.memory = fresh.memory; game.settings = fresh.settings; game.small = fresh.small; game.card = fresh.card; memory_saved.clear(); }
    machine = make_machine(game, why); scene = std::make_unique<Scene>(game.layout); hands = std::make_unique<Controls>(*scene, *machine); for (bool &p : parts_on) p = false;
    forget(); InvalidateRect(window, nullptr, FALSE);
}
static void act(int r);
enum { FULL = 1, NORMAL, HALF, TWICE, SOUND, REST, RESTART, DOOR, CASH, REFILL, TEST, CLEAR, FIRST, LOUD, CLOSE = LOUD + 20, ABOUT, KEYS = 100, SWITCHES = 200 };                               // of the menu
static void menu(POINT at) {
    HMENU m = CreatePopupMenu(), size = CreatePopupMenu(), volume = CreatePopupMenu(), behind = CreatePopupMenu(), set = CreatePopupMenu(); auto tick = [](bool b) { return MF_STRING | (b ? MF_CHECKED : 0u); };
    AppendMenuW(size, MF_STRING, HALF, L"Half"); AppendMenuW(size, MF_STRING, NORMAL, L"Normal"); AppendMenuW(size, MF_STRING, TWICE, L"Double"); for (int i = 10; i > 0; i--) { wchar_t t[8]; swprintf(t, 8, L"%d%%", i * 10); AppendMenuW(volume, tick(loudness == i * 10), (UINT_PTR)(LOUD + i), t); }
    AppendMenuW(behind, tick(parts_on[0]), DOOR, L"Back door open"); AppendMenuW(behind, tick(parts_on[1]), CASH, L"Cash box open"); AppendMenuW(behind, tick(parts_on[2]), REFILL, L"Refill key turned"); AppendMenuW(behind, MF_STRING, TEST, L"Press the test button");
    { static const wchar_t *const names[3] = { L"Stake", L"Jackpot", L"Percentage" }; for (size_t i = 0; i < 3; i++) { HMENU k = CreatePopupMenu(); for (size_t n = 0; n < choices[i].size(); n++) AppendMenuW(k, tick((size_t)game.chosen[i] == n), KEYS + i * 20 + n, choices[i][n]); AppendMenuW(set, MF_POPUP, (UINT_PTR)k, names[i]); } }
    for (size_t i = 0; i < 3; i++) { HMENU k = CreatePopupMenu(); wchar_t t[24]; for (size_t n = 0; n < 8; n++) { swprintf(t, 24, L"Switch %d", (int)n + 1); AppendMenuW(k, tick(game.switches[i] >> n & 1), SWITCHES + i * 8 + n, t); } swprintf(t, 24, L"Switches, row %d", (int)i + 1); AppendMenuW(set, MF_POPUP, (UINT_PTR)k, t); }
    AppendMenuW(set, MF_SEPARATOR, 0, nullptr); AppendMenuW(set, MF_STRING, CLEAR, L"Clear the machine's memory..."); AppendMenuW(set, MF_STRING, FIRST, L"Go back to how the game came...");
    AppendMenuW(m, tick(full), FULL, L"Full screen\tF11"); AppendMenuW(m, MF_POPUP, (UINT_PTR)size, L"Size"); AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, tick(muted), SOUND, L"No sound"); AppendMenuW(m, MF_POPUP, (UINT_PTR)volume, L"Volume"); AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, tick(resting), REST, L"Pause\tPause"); AppendMenuW(m, MF_POPUP, (UINT_PTR)behind, L"Behind the door"); AppendMenuW(m, MF_POPUP, (UINT_PTR)set, L"Set up the machine"); AppendMenuW(m, MF_STRING, RESTART, L"Switch the machine off and on"); AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, MF_STRING, ABOUT, L"About OpenFruit"); AppendMenuW(m, MF_STRING, CLOSE, L"Close");
    all_up(); int r = TrackPopupMenu(m, TPM_RETURNCMD, at.x, at.y, 0, window, nullptr); DestroyMenu(m); act(r);
}
static void act(int r) {
    switch (r) {
    case FULL: full_screen(); break; case HALF: case NORMAL: case TWICE: if (full) full_screen(); if (IsZoomed(window)) ShowWindow(window, SW_RESTORE); size_window(r == HALF ? 0.5f : r == TWICE ? 2.f : 1.f); break;
    case SOUND: muted = !muted; break; case REST: resting = !resting; break; case RESTART: { std::scoped_lock hold(lock); machine->reset(); break; } case CLOSE: DestroyWindow(window); break; case ABOUT: MessageBoxW(window, ABOUT_TEXT, L"About OpenFruit", MB_OK); break;
    case DOOR: part(Machine::BACK_DOOR); break; case CASH: part(Machine::CASH_DOOR); break; case REFILL: part(Machine::REFILL_KEY); break;
    case TEST: { { std::scoped_lock hold(lock); machine->turn(Machine::TEST_BUTTON, true); } SetTimer(window, 2, 500, nullptr); break; }
    case CLEAR: if (MessageBoxW(window, L"The machine forgets everything: credit, bank, meters and its own settings. Some machines then ask to be set up or filled again.\n\nIf it does not work after that, choose \"Go back to how the game came\" here.", L"Clear the memory?", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) { build(Keep::NOTHING); save_memory(); } break;
    case FIRST: if (MessageBoxW(window, L"The machine goes back to the memory and settings in the folder of the game. What you won since then is gone.", L"Go back to how the game came?", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
        Game fresh; std::string why; if (load_game(game_file, fresh, why)) { game.switches = fresh.switches; for (int i = 0; i < 3; i++) choose(game, i, fresh.chosen[(size_t)i]); std::error_code e; fs::remove(choices_file(), e); build(Keep::FIRST); save_memory(); } } break;
    default: if (r >= SWITCHES) { const int n = r - SWITCHES; game.switches[(size_t)n / 8] ^= (uint8_t)(1 << (n & 7)); write_choices(choices_file(), game); build(Keep::MEMORY); }
        else if (r >= KEYS) { choose(game, (r - KEYS) / 20, (r - KEYS) % 20); write_choices(choices_file(), game); build(Keep::MEMORY); }
        else if (r > LOUD && r <= LOUD + 10) { loudness = (r - LOUD) * 10; muted = false; }
    }
}
static LRESULT CALLBACK handle(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case FRAME: frame(); return 0;
    case WM_PAINT: paint(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: if (target && a != SIZE_MINIMIZED) { D2D1_SIZE_U s = { LOWORD(b), HIWORD(b) }; target->Resize(&s); InvalidateRect(w, nullptr, FALSE); } return 0;
    case WM_DPICHANGED: { const RECT *r = (const RECT *)b; SetWindowPos(w, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_KEYDOWN: case WM_SYSKEYDOWN: {
        if (m == WM_SYSKEYDOWN && a != VK_MENU && a != VK_F10) break;                   // Alt with another key is for Windows
        if (b & 1 << 30) return 0;                                                      // it was down already
        if (a == VK_F11) { full_screen(); return 0; } if (a == VK_PAUSE) { resting = !resting; return 0; } if (a == VK_ESCAPE && full) { full_screen(); return 0; }
        { std::scoped_lock hold(lock); if (!hands->key((int)a, true) && a >= VK_LEFT && a <= VK_DOWN) ball_keys |= 1 << (a - VK_LEFT); } return 0;
    }
    case WM_KEYUP: case WM_SYSKEYUP: { std::scoped_lock hold(lock); hands->key((int)a, false); if (a >= VK_LEFT && a <= VK_DOWN) ball_keys &= ~(1 << (a - VK_LEFT)); return 0; }
    case WM_MOUSEMOVE: if (machine && machine->has_ball()) mouse_moved(b); return 0;
    case WM_KILLFOCUS: if (hands) all_up(); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: if (SceneItem *i = item_at(b)) { SetCapture(w); held = i; std::scoped_lock hold(lock); hands->press(*i, true); } return 0;
    case WM_COMMAND: act(LOWORD(a)); return 0;                                          // from other programs, such as the tests
    case WM_LBUTTONUP: let_go(); if (GetCapture() == w) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: let_go(); return 0;
    case WM_CONTEXTMENU: { POINT p = { GET_X_LPARAM(b), GET_Y_LPARAM(b) }; if (b == -1) { p = { 20, 20 }; ClientToScreen(w, &p); } menu(p); return 0; }
    case WM_SETCURSOR: if (LOWORD(b) == HTCLIENT) { POINT p; GetCursorPos(&p); ScreenToClient(w, &p); SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(item_at(MAKELPARAM(p.x, p.y)) ? 32649 /* hand */ : 32512 /* arrow */))); return TRUE; } break;
    case WM_TIMER: if (a == 1) save_memory(); else { KillTimer(w, 2); std::scoped_lock hold(lock); machine->turn(Machine::TEST_BUTTON, false); } return 0;
    case WM_QUERYENDSESSION: save_memory(); return TRUE;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
// Once for each game that is not in the list of those that were tried. Which ones it told about is in the data folder.
static void warn(const fs::path &gam) {
    const uint64_t mark = fingerprint(game); if (std::binary_search(std::begin(tested), std::end(tested), mark)) return; const fs::path usual = usual_memory(gam); if (usual.empty()) return; const fs::path list = usual.parent_path().parent_path() / L"untested.txt"; char t[20]; snprintf(t, sizeof t, "%016llX", (unsigned long long)mark);
    { std::ifstream f(list); for (std::string line; std::getline(f, line);) if (line == t) return; }
    MessageBoxW(nullptr, UNTESTED_TEXT, wide(game.name.empty() ? "OpenFruit" : game.name).c_str(), MB_ICONINFORMATION | MB_SETFOREGROUND); std::error_code e; fs::create_directories(list.parent_path(), e); std::ofstream(list, std::ios::app) << t << '\n';
}
static int stop(const wstring &why) { MessageBoxW(nullptr, why.c_str(), game.name.empty() ? L"OpenFruit" : wide(game.name).c_str(), MB_ICONERROR | MB_SETFOREGROUND); return 3; }        // 3: the user knows
int WINAPI wWinMain(HINSTANCE self, HINSTANCE, PWSTR, int show) {
    int n; wchar_t **a = CommandLineToArgvW(GetCommandLineW(), &n); fs::path gam; bool edit = false; std::vector<wstring> steps; wstring png; for (int i = 1; i < n; i++) { wstring s = a[i]; if (s == L"--memory" && i + 1 < n) memory_file = a[++i]; else if (s == L"--muted") muted = true; else if (s == L"--edit") edit = true; else if (s == L"--test-picture" && i + 1 < n) png = a[++i]; else if (s.starts_with(L"--do=")) steps.push_back(s.substr(5)); else if (s == L"--volume" && i + 1 < n) loudness = std::clamp(_wtoi(a[++i]), 0, 100); else gam = s; }
    if (gam.empty()) return stop(L"This program plays one game. Start OpenFruitLauncher.exe to choose one, or drag a .gam file onto this program.");
    if (HMODULE u = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) if (auto f = (int(WINAPI *)(int))(void *)GetProcAddress(u, MAKEINTRESOURCEA(135))) f(2);       // dark menus. Windows has no official way to ask for them
    if (edit) { const bool alone = !_wcsicmp(gam.extension().c_str(), L".fml"); std::string name; const fs::path layout = alone ? gam : layout_of(gam, name); if (layout.empty()) return stop(L"This game has no layout to edit."); return edit_layout(self, layout, name, show, steps, png); }
    std::string why; if (!load_game(gam, game, why)) return stop(wide(why)); if (memory_file.empty()) memory_file = usual_memory(gam);
    warn(gam);
    game_file = gam; read_choices(choices_file(), game);
    if (std::error_code e; fs::exists(memory_file, e)) game.memory = read_file(memory_file);
    machine = make_machine(game, why); if (!machine) return stop(wide(why)); memory_saved = machine->memory();
    scene = std::make_unique<Scene>(game.layout); hands = std::make_unique<Controls>(*scene, *machine); size_t bytes = scene->canvas.pixels.size() * 4 + 12; wchar_t name[40]; swprintf(name, 40, L"OpenFruitPicture%lu", GetCurrentProcessId());
    if (HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD)bytes, name)) if ((shared = (uint32_t *)MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, bytes))) { shared[0] = (uint32_t)scene->canvas.width; shared[1] = (uint32_t)scene->canvas.height; share(); }
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory), nullptr, (void **)&factory))) return stop(L"Windows could not start Direct2D, which OpenFruit draws with.");
    WNDCLASSEXW c = {}; c.cbSize = sizeof c; c.style = CS_DBLCLKS; c.lpfnWndProc = handle; c.hInstance = self; c.hIcon = LoadIconW(self, MAKEINTRESOURCEW(1)); c.lpszClassName = L"OpenFruitPlayer"; RegisterClassExW(&c);
    window = CreateWindowExW(0, c.lpszClassName, wide(game.name.empty() ? "OpenFruit" : game.name).c_str(), WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 800, 600, nullptr, nullptr, self, nullptr); if (!window) return stop(L"Windows could not open a window.");
    BOOL on = TRUE; COLORREF bar = RGB(0x12, 0x0F, 0x0D); DwmSetWindowAttribute(window, 20 /* dark title bar */, &on, sizeof on); DwmSetWindowAttribute(window, 35 /* its colour, Windows 11 */, &bar, sizeof bar);
    size_window((float)GetDpiForWindow(window) / 96); ShowWindow(window, show); SetTimer(window, 1, 30000, nullptr); std::thread worker(run);
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    closing = true; worker.join(); save_memory(); forget(); drop(factory); return 0;
}
