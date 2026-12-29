#include "library.h"
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <wincodec.h>
namespace fs = std::filesystem;

/* ---- Text and paths ---- */
std::string to_utf8(const std::wstring &s) {
    std::string r((size_t)WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr), 0);
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), (int)r.size(), nullptr, nullptr); return r;
}
static std::wstring from_bytes(const std::string &s, UINT encoding) {
    std::wstring r((size_t)MultiByteToWideChar(encoding, 0, s.data(), (int)s.size(), nullptr, 0), 0);
    MultiByteToWideChar(encoding, 0, s.data(), (int)s.size(), r.data(), (int)r.size()); return r;
}
std::wstring from_utf8(const std::string &s) { return from_bytes(s, CP_UTF8); }
static std::wstring variable(const wchar_t *name) { wchar_t b[1024]; DWORD n = GetEnvironmentVariableW(name, b, 1024); return n && n < 1024 ? std::wstring(b, n) : L""; }
bool exists(const std::wstring &path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::wstring data_folder() {
    static const std::wstring f = [] { std::wstring r = variable(L"OPENFRUIT_DATA"); if (r.empty()) r = variable(L"LOCALAPPDATA") + L"\\OpenFruit"; std::error_code e; fs::create_directories(fs::path(r) / L"covers", e); return r; }();
    return f;
}
std::wstring program_folder() { wchar_t b[1024]; DWORD n = GetModuleFileNameW(nullptr, b, 1024); return fs::path(std::wstring(b, n)).parent_path().wstring(); }
static std::wstring short_name(const std::wstring &file) {      /* CRC-32 of the path */
    uint32_t c = ~0u; for (unsigned char b : to_utf8(file)) { c ^= b; for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); }
    wchar_t t[9]; swprintf(t, 9, L"%08x", ~c); return t;
}
std::wstring cover_path(const std::wstring &file) { return data_folder() + L"\\covers\\" + short_name(file) + L".jpg"; }

std::wstring machine_name(const std::wstring &m) {
    static const std::map<std::wstring, const wchar_t *> names = {
        { L"MPU2", L"Barcrest MPU2" }, { L"MPU3", L"Barcrest MPU3" }, { L"MPU4", L"Barcrest MPU4" }, { L"MPU4VIDEO", L"Barcrest MPU4 Video" }, { L"MPU4PLASMA", L"Barcrest MPU4 Plasma" }, { L"MPU5", L"Barcrest MPU5" },
        { L"SCORPION1", L"BFM Scorpion 1" }, { L"SCORPION2", L"BFM Scorpion 2" }, { L"SCORPION4", L"BFM Scorpion 4" }, { L"SCORPION5", L"BFM Scorpion 5" }, { L"ADDER5", L"BFM Adder 5" }, { L"SYS83", L"BFM System 83" }, { L"SYS85", L"BFM System 85" },
        { L"IMPACT", L"JPM Impact" }, { L"MPS2", L"JPM MPS2" }, { L"SYS5", L"JPM System 5" }, { L"SYSTEM80", L"JPM System 80" }, { L"SRU", L"JPM SRU" },
        { L"EPOCH", L"Maygay Epoch" }, { L"M1AB", L"Maygay M1" }, { L"M1VIDEO", L"Maygay M1 Video" }, { L"MMM", L"Maygay MMM" },
        { L"SYS1", L"System 1" }, { L"PROCONN", L"Proconn" }, { L"ASTRASYSA1", L"Astra System A1" }, { L"ELECTROCOIN", L"Electrocoin" }, { L"spACE", L"Ace spACE" }, { L"ACEVIDEO", L"Ace Video" }, { L"PHOENIX", L"Phoenix" }, { L"PHOENIX2", L"Phoenix 2" }, { L"BLACKBOX", L"Black Box" }, { L"PLUTO5", L"Pluto 5" }, { L"PCLMAXI", L"PCL Maxi" },
        { L"INDER", L"Inder" }, { L"COINMASTER", L"Coinmaster" }, { L"MACH2000A", L"Mach2000 A" }, { L"MACH2000E", L"Mach2000 E" }, { L"MACH2000S", L"Mach2000 S" }, { L"IGTS+", L"IGT S-Plus" }, { L"IGTS2000", L"IGT S2000" }, { L"ELECTRO", L"Relay machine" } };
    auto i = names.find(m); return i != names.end() ? i->second : m.empty() ? L"Unknown machine" : m;
}

/* ---- Finding the games ---- */
bool scan(const std::wstring &folder, std::vector<Game> &found) {
    std::error_code e; fs::directory_iterator top(folder, fs::directory_options::skip_permission_denied, e); if (e) return false;
    auto is_game = [](const fs::path &p) { return !_wcsicmp(p.extension().c_str(), L".gam"); };
    auto add = [&](const fs::path &p, const std::wstring &name) {
        Game g; g.file = p.lexically_relative(folder).wstring(); g.name = name; std::replace(g.name.begin(), g.name.end(), L'_', L' ');
        std::ifstream in(p, std::ios::binary); std::string line;
        while (std::getline(in, line)) if (!line.compare(0, 7, "System ")) { while (!line.empty() && (unsigned char)line.back() <= 32) line.pop_back(); g.machine = from_bytes(line.size() > 7 ? line.substr(7) : "", 1252); break; }
        found.push_back(std::move(g));
    };
    /* Only one level deep: the folders inside the games' own folders hold older copies of their settings. */
    for (; top != fs::directory_iterator(); top.increment(e)) {
        if (e) return false;
        std::error_code ignore; if (!top->is_directory(ignore)) { if (is_game(top->path())) add(top->path(), top->path().stem().wstring()); continue; }
        std::vector<fs::path> here; for (fs::directory_iterator i(top->path(), ignore); !ignore && i != fs::directory_iterator(); i.increment(ignore)) if (is_game(i->path())) here.push_back(i->path());
        for (auto &p : here) add(p, here.size() == 1 ? top->path().filename().wstring() : p.stem().wstring());
    }
    return !e;
}

/* ---- Remembering ---- */
static void write_safely(const std::wstring &path, const std::string &text) {      /* never leaves half a file */
    std::wstring part = path + L".new"; { std::ofstream o(fs::path(part), std::ios::binary); o << text; o.flush(); if (!o) return; }
    MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}
static std::vector<std::string> fields(const std::string &line) { std::vector<std::string> r; std::stringstream s(line); std::string f; while (std::getline(s, f, '\t')) r.push_back(f); return r; }
void Library::load() {
    std::string line; std::ifstream s(fs::path(data_folder() + L"\\launcher.txt"), std::ios::binary);
    while (std::getline(s, line)) {
        auto f = fields(line); if (f.size() == 2 && f[0] == "games") folder = from_utf8(f[1]);
        if (f.size() == 5 && f[0] == "game") { Game g; g.file = from_utf8(f[1]); g.favourite = f[2] == "1"; g.played = atoll(f[3].c_str()); g.seconds = atoi(f[4].c_str()); remembered[g.file] = g; }
    }
    std::ifstream l(fs::path(data_folder() + L"\\games.txt"), std::ios::binary); std::vector<Game> found;
    while (std::getline(l, line)) { auto f = fields(line); if (f.size() == 3) { Game g; g.file = from_utf8(f[0]); g.name = from_utf8(f[1]); g.machine = from_utf8(f[2]); found.push_back(g); } }
    replace(std::move(found));
}
void Library::replace(std::vector<Game> found) {
    for (auto &g : games) if (g.favourite || g.played || remembered.count(g.file)) remembered[g.file] = g;
    for (auto &g : found) if (auto i = remembered.find(g.file); i != remembered.end()) { g.favourite = i->second.favourite; g.played = i->second.played; g.seconds = i->second.seconds; }
    games = std::move(found);
}
void Library::save() const {
    std::ostringstream s, l; auto all = remembered; for (auto &g : games) if (g.favourite || g.played) all[g.file] = g; else all.erase(g.file);
    s << "games\t" << to_utf8(folder) << "\n"; for (auto &[file, g] : all) if (g.favourite || g.played) s << "game\t" << to_utf8(file) << "\t" << g.favourite << "\t" << g.played << "\t" << g.seconds << "\n";
    for (auto &g : games) l << to_utf8(g.file) << "\t" << to_utf8(g.name) << "\t" << to_utf8(g.machine) << "\n";
    write_safely(data_folder() + L"\\launcher.txt", s.str()); write_safely(data_folder() + L"\\games.txt", l.str());
}

/* ---- Playing ---- */
std::wstring play(const std::wstring &folder, const Game &game, bool edit, Session &session) {
    std::wstring engine = program_folder() + L"\\OpenFruitPlayer.exe";
    if (!exists(engine)) return L"OpenFruitPlayer.exe is missing. It belongs in the same folder as this program.";
    fs::path from = fs::path(folder) / game.file, home = fs::path(data_folder()) / L"games" / short_name(game.file); bool alone = !fs::path(game.file).has_parent_path();
    /* The folder keeps its name, because some games look for files by it. */
    fs::path copy = alone ? home / L"game" : home / fs::path(game.file).parent_path(), start = copy / from.filename(); std::error_code e;
    if (!exists(start.wstring())) {
        if (!exists(from.wstring())) return L"The game is not in your games folder any more. Is the drive connected?";
        if (alone) return L"This game is not in a folder of its own. Put it in one, with its other files, and choose the games folder again.";
        /* Copied under another name first, so a copy that was interrupted is never played. */
        fs::path part = copy; part += L".part"; fs::remove_all(part, e); e.clear(); fs::create_directories(home, e);
        if (!e) fs::copy(from.parent_path(), part, fs::copy_options::recursive, e);
        if (!e) for (fs::recursive_directory_iterator i(part, e); !e && i != fs::recursive_directory_iterator(); i.increment(e)) SetFileAttributesW(i->path().c_str(), GetFileAttributesW(i->path().c_str()) & ~(DWORD)FILE_ATTRIBUTE_READONLY);
        if (!e) fs::rename(part, copy, e);
        if (e) return L"Copying the game failed: " + from_bytes(e.message(), CP_ACP);
    } else if (!alone) {
        /* Files that were added to the game since then. Nothing that is there already changes. */
        for (fs::recursive_directory_iterator i(from.parent_path(), e); !e && i != fs::recursive_directory_iterator(); i.increment(e)) {
            std::error_code one; const fs::path to = copy / fs::relative(i->path(), from.parent_path(), one); if (one || !i->is_regular_file(one) || fs::exists(to, one)) continue;
            fs::create_directories(to.parent_path(), one); if (fs::copy_file(i->path(), to, one)) SetFileAttributesW(to.c_str(), GetFileAttributesW(to.c_str()) & ~(DWORD)FILE_ATTRIBUTE_READONLY);
        }
    }
    std::wstring line = L"\"" + engine + L"\"" + (edit ? L" --edit" : L"") + L" \"" + start.wstring() + L"\"" + (edit ? L"" : L" --memory \"" + fs::path(start).replace_extension(L".ram").wstring() + L"\""), where = program_folder(); STARTUPINFOW si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi;
    if (!CreateProcessW(engine.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, where.c_str(), &si, &pi)) return L"Windows could not start " + fs::path(engine).filename().wstring() + L" (error " + std::to_wstring(GetLastError()) + L").";
    CloseHandle(pi.hThread); session = { game.file, game.name, pi.hProcess, pi.dwProcessId }; return L"";
}

/* ---- Pictures of games ---- */
static bool save_picture(const std::wstring &path, const uint32_t *p, int w, int h) {
    bool good = false, ours = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); IWICImagingFactory *f = nullptr; CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, __uuidof(IWICImagingFactory), (void **)&f);
    if (f) {
        IWICBitmap *b = nullptr; IWICBitmapScaler *sc = nullptr; IWICFormatConverter *fc = nullptr; IWICStream *st = nullptr; IWICBitmapEncoder *en = nullptr; IWICBitmapFrameEncode *fr = nullptr;
        double k = std::min(1.0, 640.0 / std::max(w, h)); UINT tw = std::max(1u, (UINT)(w * k)), th = std::max(1u, (UINT)(h * k)); WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR; std::wstring part = path + L".new";
        f->CreateBitmapFromMemory((UINT)w, (UINT)h, GUID_WICPixelFormat32bppBGR, (UINT)w * 4, (UINT)w * 4 * (UINT)h, (BYTE *)p, &b); f->CreateBitmapScaler(&sc); f->CreateFormatConverter(&fc); f->CreateStream(&st); f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &en);
        good = b && sc && fc && st && en && SUCCEEDED(sc->Initialize(b, tw, th, WICBitmapInterpolationModeFant)) && SUCCEEDED(fc->Initialize(sc, format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) && SUCCEEDED(st->InitializeFromFilename(part.c_str(), GENERIC_WRITE))
            && SUCCEEDED(en->Initialize(st, WICBitmapEncoderNoCache)) && SUCCEEDED(en->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(tw, th)) && SUCCEEDED(fr->SetPixelFormat(&format)) && SUCCEEDED(fr->WriteSource(fc, nullptr)) && SUCCEEDED(fr->Commit()) && SUCCEEDED(en->Commit());
        for (IUnknown *u : { (IUnknown *)fr, (IUnknown *)en, (IUnknown *)st, (IUnknown *)fc, (IUnknown *)sc, (IUnknown *)b, (IUnknown *)f }) if (u) u->Release();
        if (good) good = MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING); else DeleteFileW(part.c_str());
    }
    if (ours) CoUninitialize();
    return good;
}
// The player shares its picture. See player/windows/player.cpp.
static bool shared_picture(HANDLE process, int &w, int &h, std::vector<uint32_t> &p) {
    HANDLE m = OpenFileMappingW(FILE_MAP_READ, FALSE, (L"OpenFruitPicture" + std::to_wstring(GetProcessId(process))).c_str()); if (!m) return false;
    const uint32_t *b = (const uint32_t *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0); if (b) { w = (int)b[0]; h = (int)b[1]; if (b[2] && w > 0 && h > 0 && w <= 8192 && h <= 8192) p.assign(b + 3, b + 3 + (size_t)w * (size_t)h); UnmapViewOfFile(b); }
    CloseHandle(m); return !p.empty();
}
bool take_cover(const Session &session) {
    int w, h; std::vector<uint32_t> p; if (!shared_picture(session.process, w, h, p)) return false;
    int shades[16] = {}, n = 0; for (size_t i = 0; i < p.size(); i += 97) { uint32_t c = p[i]; shades[((c >> 16 & 255) + (c >> 8 & 255) * 2 + (c & 255)) / 64]++; n++; }
    return *std::max_element(shades, shades + 16) < n * 97 / 100 /* not one colour: the game is still loading */ && save_picture(cover_path(session.file), p.data(), w, h);
}
