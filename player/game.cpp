#include "game.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
std::vector<uint8_t> read_file(const std::filesystem::path &path) { std::ifstream f(path, std::ios::binary); return { std::istreambuf_iterator<char>(f), {} }; }
static std::wstring wide(const std::string &s, unsigned from) { std::wstring w((size_t)MultiByteToWideChar(from, 0, s.data(), (int)s.size(), nullptr, 0), 0); MultiByteToWideChar(from, 0, s.data(), (int)s.size(), w.data(), (int)w.size()); return w; }
static std::string utf8(const std::wstring &w) { std::string s((size_t)WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr), 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), (int)s.size(), nullptr, nullptr); return s; }

// The switches and keys are numbered from the choices in MFME's menus.
static constexpr uint8_t stakes[8] = { 0, 0, 1, 2, 3, 4, 5, 6 }, jackpots[15] = { 0, 8, 6, 5, 7, 9, 10, 12, 13, 1, 2, 3, 4, 11, 14 };
const std::vector<const wchar_t *> choices[3] = { { L"None", L"5p", L"10p", L"20p", L"25p", L"30p", L"50p", L"\u00A31" },
    { L"None", L"\u00A35", L"\u00A38 token", L"\u00A38", L"\u00A310", L"\u00A315", L"\u00A325", L"\u00A335", L"\u00A370", L"\u00A33", L"\u00A34", L"\u00A36", L"\u00A36 token", L"\u00A325 LBO", L"\u00A3100" },
    { L"None", L"70%", L"72%", L"74%", L"76%", L"78%", L"80%", L"82%", L"84%", L"86%", L"88%", L"90%", L"92%", L"94%", L"96%", L"98%" } };
void choose(Game &g, int what, int n) {
    n = std::clamp(n, 0, (int)choices[what].size() - 1); g.chosen[(size_t)what] = n;
    if (what == STAKE) g.stake = stakes[n]; else if (what == JACKPOT) g.jackpot = jackpots[n]; else g.percentage = n;
}
static constexpr const char *words[3] = { "Stake", "Jackpot", "Percentage" };
static bool choice(Game &g, const std::string &word, const std::string &rest) {
    for (int i = 0; i < 3; i++) if (word == words[i]) { choose(g, i, atoi(rest.c_str()) + 1); return true; }
    if (word != "DIP") return false;
    int n = atoi(rest.c_str()); size_t at = rest.find(' '); if (n < 1 || n > 3 || at == std::string::npos) return true;
    uint8_t v = 0; for (size_t i = 0; i < 8 && at + 1 + i < rest.size(); i++) if (rest[at + 1 + i] == '1') v |= 1 << i;
    g.switches[(size_t)n - 1] = v; return true;
}
void read_choices(const std::filesystem::path &path, Game &g) {
    std::ifstream f(path); for (std::string line; std::getline(f, line);) if (size_t space = line.find(' '); space != std::string::npos) choice(g, line.substr(0, space), line.substr(space + 1));
}
bool write_choices(const std::filesystem::path &path, const Game &g) {
    std::error_code e; std::filesystem::create_directories(path.parent_path(), e); std::ofstream f(path);
    for (size_t i = 0; i < 3; i++) f << words[i] << ' ' << g.chosen[i] - 1 << '\n';
    for (size_t i = 0; i < 3; i++) { f << "DIP " << i + 1 << ' '; for (int b = 0; b < 8; b++) f << (g.switches[i] >> b & 1); f << '\n'; }
    return (bool)f.flush();
}
static ReelSetup reel_setup(const Item &i) {
    ReelSetup r; r.present = true; const Settings &s = i.own; r.inverted = i.common.number(0x3C) || s.number(2);
    if (i.kind == Kind::reel) { r.tab = (int)s.number(1); r.stops = (int)s.number(4, 16); r.steps = (int)s.number(5, 96); }
    else if (i.kind == Kind::band_reel) { r.stops = (int)s.number(1, 16); r.steps = (int)s.number(2, 320); r.tab = (int)s.number(0xE); r.inverted = i.common.number(0x3C) || s.number(0xF); }
    else if (i.kind == Kind::disc_reel) { r.stops = (int)s.number(2, 12); r.steps = (int)s.number(1, 96); r.tab = (int)s.number(0x96); r.inverted = i.common.number(0x3C) || s.number(4); }
    else if (i.kind == Kind::flip_reel) { r.stops = (int)s.number(1, 12); r.steps = (int)s.number(2, 96); r.inverted = false; r.flip = true; }
    else if (i.kind == Kind::bonus_reel) { r.steps = 96; r.inverted = false; }
    if (r.steps <= 0) r.steps = 96;
    return r;
}
// A few well-known games were saved in a state in which they cannot be played.
static void mend(Game &g, const std::string &rom) {
    if (g.system == "SCORPION4" && rom == "95426016.lo") g.switches[1] |= 16;            // Family Guy: the switch for its kind of note reader
    if (g.system == "SCORPION4" && rom == "95426300.lo") g.switches[0] |= 128;           // Double Deal or No Deal: the same
    if (g.system != "M1AB") return;
    if (rom == "sa6-533") choose(g, JACKPOT, 0);                                        // Nudge Banker: the layout has the jackpot key too, and two keys are a fault
    else if (rom == "sa5-515") g.memory.clear();                                        // Eastenders: locked until the maker is called
    else if (rom == "tric0-7p.p1") { for (Item &i : g.layout.items) if (i.kind == Kind::check_box && i.common.number(0x18) == 0x19) i.common.numbers[0x3C] = !i.common.number(0x3C); }     // Trick or Treat: waits for coins in the tube
}
std::filesystem::path layout_of(const std::filesystem::path &gam, std::string &name) {
    const std::vector<uint8_t> text = read_file(gam); std::istringstream lines(std::string(text.begin(), text.end())); std::filesystem::path found; std::error_code e;
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && (unsigned char)line.back() <= ' ') line.pop_back();
        if (line.starts_with("Game ")) name = utf8(wide(line.substr(5), 1252)); else if (line.starts_with("Layout ")) { const std::wstring n = wide(line.substr(7), 1252); found = gam.parent_path() / n; if (const auto above = gam.parent_path().parent_path() / n; !std::filesystem::exists(found, e) && std::filesystem::exists(above, e)) found = above; }
    }
    return found;
}
uint64_t fingerprint(const Game &g) {
    uint64_t h = 14695981039346656037u; const auto add = [&](uint8_t b) { h = (h ^ b) * 1099511628211u; }; for (char c : g.system) add((uint8_t)c); for (const auto &r : g.roms) { for (int i = 0; i < 4; i++) add((uint8_t)(r.size() >> 8 * i)); for (uint8_t b : r) add(b); } return h;
}
bool load_game(const std::filesystem::path &gam, Game &g, std::string &why) {
    std::vector<uint8_t> text = read_file(gam); if (text.empty()) { why = "The game cannot be read."; return false; }
    std::istringstream lines(std::string(text.begin(), text.end())); std::filesystem::path folder = gam.parent_path(), layout; std::vector<std::filesystem::path> roms, sounds, video; std::array<int, 12> positions; positions.fill(-1);
    for (std::string line; std::getline(lines, line);) {
        while (!line.empty() && (unsigned char)line.back() <= ' ') line.pop_back();
        size_t space = line.find(' '); if (space == std::string::npos) continue;
        std::string word = line.substr(0, space), rest = line.substr(space + 1); auto file = [&] { std::error_code e; const std::wstring name = wide(rest, 1252); const std::filesystem::path here = folder / name, above = folder.parent_path() / name; return !std::filesystem::exists(here, e) && std::filesystem::exists(above, e) ? above : here; };   // people keep spare saves in a folder inside that of the game
        if (word == "System") g.system = rest; else if (word == "Game") g.name = utf8(wide(rest, 1252)); else if (word == "Layout") layout = file(); else if (word == "ROM") roms.push_back(file()); else if (word == "Sound") sounds.push_back(file()); else if (word == "VIDROM") video.push_back(file()); else if (word == "SLAVEROM" && (g.system == "MPU4PLASMA" || g.system == "M1VIDEO" || g.system == "M1AB")) video.push_back(file()); else if (word == "SLAVEROM") { g.slave_roms.push_back(read_file(file())); g.matrix_rom = g.slave_roms.back(); }
        else if (choice(g, word, rest)) continue;
        else if (word == "Protocol") g.data_port = atoi(rest.c_str()) == 1; else if (word.ends_with("BNVkey") || word.ends_with("Deskey")) { const bool secret = word.ends_with("Deskey"); size_t n = word.starts_with("Mech") ? 0 : word.starts_with("BNV") ? 1 : word.starts_with("Hop1") ? 2 : 3; (secret ? g.secret_keys : g.code_keys)[n] = rest; }
        else if (word == "REEL") { int n = atoi(rest.c_str()); size_t at = rest.find(' '); if (n >= 1 && n <= 12 && at != std::string::npos) positions[(size_t)n - 1] = atoi(rest.c_str() + at); }
    }
    if (roms.empty()) { why = "This game has no program. Its file names no ROM, so there is nothing to run."; return false; }
    std::string missing, empty; auto need = [&](const std::filesystem::path &p) {                             // all of them at once, so nobody has to look for them one by one
        std::vector<uint8_t> b = read_file(p); std::error_code e; if (b.empty()) (std::filesystem::exists(p, e) ? empty : missing) += "\n    " + utf8(p.filename().wstring()); return b;
    };
    for (const auto &r : roms) g.roms.push_back(need(r));
    for (const auto &r : video) g.video_roms.push_back(need(r));
    if (layout.empty()) { why = "This game has no layout, so there is nothing to show."; return false; }
    for (const auto &s : sounds) { std::vector<uint8_t> b = read_file(s); g.sound.insert(g.sound.end(), b.begin(), b.end()); }
    std::vector<uint8_t> b = need(layout);
    if (!missing.empty() || !empty.empty()) {
        if (!missing.empty()) why = "The game needs these files, but they are not in its folder:" + missing + "\n\nPut them next to the game in your games folder and play it again. If you have them under another name, rename them.";
        if (!empty.empty()) why += std::string(why.empty() ? "" : "\n\n") + "These files are empty or cannot be read:" + empty + "\n\nCopy them again from where you got the game.";
        return false;
    }
    if (!read_layout(b, g.layout, why)) return false;
    auto kept = [ram = gam](const char *kind) mutable { return read_file(ram.replace_extension(kind)); }; g.memory = kept(".ram"); g.clock = kept(".rtc"); g.settings = kept(".eep"); g.small = kept(".e2p"); g.card = kept(".wsp"); g.answers = kept(".chr");
    for (const Item &i : g.layout.items) if ((i.kind == Kind::reel || i.kind == Kind::band_reel || i.kind == Kind::disc_reel || i.kind == Kind::flip_reel || i.kind == Kind::bonus_reel) && i.number >= 0 && i.number < 12) g.reel[(size_t)i.number] = reel_setup(i);
    for (size_t i = 0; i < 12; i++) g.reel[i].position = positions[i];
    std::string first = utf8(roms[0].filename().wstring()); for (char &c : first) if (c >= 'A' && c <= 'Z') c += 32;
    mend(g, first);
    return true;
}
