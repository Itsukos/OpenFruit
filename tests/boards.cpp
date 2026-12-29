// Tries the machines that we have no games for. A few hand-written instructions copy a button to a lamp on each of them. Then come random programs, which must do no harm.
#include "../player/machine/machine.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <random>
#include <thread>
extern "C" { void chip_message(const char *, ...) {} void *draw_memory(uint32_t n) { return malloc(n); } void draw_free(void *p) { free(p); } }
using Rom = std::vector<uint8_t>;
struct Try { const char *system; std::vector<Rom> roms, more; int input, lamp; bool lit_when_down; };
static Rom rom(size_t size, size_t at, Rom code, size_t vector = 0, Rom start = {}) { Rom r(size, 0xFF); std::copy(code.begin(), code.end(), r.begin() + (ptrdiff_t)at); std::copy(start.begin(), start.end(), r.begin() + (ptrdiff_t)vector); return r; }
static Rom words(std::initializer_list<uint32_t> w) { Rom r; for (uint32_t v : w) for (int i = 0; i < 32; i += 8) r.push_back((uint8_t)(v >> i)); return r; }
static Game game_of(const Try &t) { Game g; g.system = t.system; g.roms = t.roms; g.slave_roms = t.more; for (size_t i = 0; i < 5; i++) g.reel[i] = { true, false, false, 20, 200, 0, -1 }; return g; }
static bool lamp_follows(const Try &t) {
    const Game g = game_of(t); std::string why; auto m = make_machine(g, why); if (!m) { printf("bad  %-10s %s\n", t.system, why.c_str()); return false; }
    bool good = true; for (int i = 0; i < 3; i++) for (bool down : { false, true }) { m->press(t.input, down); m->play(200000); good &= (m->out.lamp[(size_t)t.lamp] > 100) == (down == t.lit_when_down); }
    good &= m->alive() && m->sound.size() > 50000; printf("%s %-10s a button lights a lamp, %zu samples of sound\n", good ? "ok  " : "bad ", t.system, m->sound.size()); fflush(stdout); return good;
}
static bool survives(const char *system, unsigned seed) {
    std::mt19937 random(seed); Try t{ system, {}, {}, 0, 0, true }; for (int i = 0; i < 4; i++) { Rom r(0x8000u << (random() % 5)); for (uint8_t &v : r) v = (uint8_t)random(); t.roms.push_back(r); t.more.push_back(r); }
    if (!strcmp(system, "ELECTRO")) {                                                    // words of the text in any order
        static const char *w[] = { "Switch", "Motor", "Rail", "Lamp", "Relay", "Cam", "Fuse", "Reel", "Wiper", "Contact", "ReelWiper", "Stepper", "ReelMech", "WiperContact", "Connections", "Node", "Diode", "Solenoid", "Hopper", "End", "End", "End Motor", "\"A\"", "\"B\"", "\"C\"", "A.B", "A.C", "1", "50", "-3", "400", "\"10-200,350-900\"" };
        std::string s; for (int i = 0; i < 3000; i++) s += std::string(w[random() % std::size(w)]) + (random() % 3 ? " " : "\n"); t.roms = { Rom(s.begin(), s.end()) };
    }
    const Game g = game_of(t); std::string why; auto m = make_machine(g, why); if (!m) return false;
    for (int i = 0; i < 100; i++) { m->press((int)(random() % 128), random() & 1); m->play(5000); m->sound.clear(); if (random() % 40 == 0) m->reset(); } (void)m->memory(); return true;
}
int main(int argc, char **argv) {
    const Rom mach = { 0x7F, 0, 0, 0xB6, 0, 0x30, 0xB7, 0, 0x31, 0x20, 0xF8 }, late_mach = { 0xB6, 0, 0x36, 0xB7, 0, 0x31, 0x20, 0xF8 };
    static const char relays[] = R"(
Rail "Power" 50 End Rail   Rail "Return" 0 End Rail
Switch "Coin" 0 Contact "K" "C" "NO" "NC" End Contact End Switch
Relay "A" "X" "Y" 50 200 Contact "K" "C" "NO" "NC" End Contact End Relay
Lamp "Win" "X" "Y" 50 300 End Lamp
Connections Node Power.+VE Node Coin.K.C Node A.K.C End Connections
Connections Node Coin.K.NO Node A.X End Connections
Connections Node A.K.NO Node Win.X End Connections
Connections Node Return.+VE Node A.Y Node Win.Y End Connections
)";
    const std::vector<Try> all = {
        { "INDER", { rom(0x3000, 0, { 0x31, 0, 0x45, 0x3E, 0x8E, 0x32, 0, 0x4B, 0x32, 1, 0x48, 0x3A, 0, 0x48, 0x2F, 0x32, 1, 0x49, 0x18, 0xF4 }) }, {}, 10, 10, true },
        { "COINMASTER", { rom(0x8000, 0, { 0xAF, 0xD3, 0x4B, 0x3E, 0xFF, 0xD3, 0x4A, 0x3E, 4, 0xD3, 0x4B, 0xD3, 0x49, 0xDB, 0x48, 0x2F, 0xD3, 0x4A, 0x18, 0xF9 }) }, {}, 6, 6, true },
        { "MACH2000A", { rom(0x10000, 0x8000, mach, 0xFFFE, { 0x80, 0 }) }, {}, 33, 0x101, true },
        { "MACH2000E", { rom(0x10000, 0x8000, late_mach, 0xFFFE, { 0x80, 0 }) }, { rom(0x10000, 0x8000, { 0x20, 0xFE }, 0xFFFE, { 0x80, 0 }) }, 33, 0x101, true },
        { "MACH2000S", { rom(0x10000, 0x8000, late_mach, 0xFFFE, { 0x80, 0 }) }, { rom(0x10000, 0x8000, { 0x20, 0xFE }, 0xFFFE, { 0x80, 0 }) }, 34, 0x102, true },
        { "IGTS+", { rom(0x10000, 0, { 0x90, 0x60, 0, 0xF0, 0x90, 0, 0, 0xE0, 0xFF, 0x7E, 100, 0xDE, 0xFE, 0xEF, 0xF0, 0xE0, 0x7E, 100, 0xDE, 0xFE, 0x80, 0xEA }) }, {}, 3, 2, true },
        { "IGTS2000", { rom(0x80000, 0x100, words({ 0x80203000, 0x28020020, 0x82203000, 0x28020060, 0x08FFFFF0 }), 0, words({ 0x40, 0x40, 0, 0x100 })) }, {}, 33, 1, false },
        { "ELECTRO", { Rom(relays, relays + sizeof relays - 1) }, {}, 0, 0, true },
    };
    std::atomic<int> bad = 0; std::vector<std::thread> threads;
    for (const Try &t : all) if (argc < 2 || !strcmp(argv[1], t.system)) threads.emplace_back([&] {
        bad += !lamp_follows(t); int n = 0; for (unsigned s = 0; s < 20; s++) n += survives(t.system, s);
        printf("%s %-10s %d random programs did no harm\n", n == 20 ? "ok  " : "bad ", t.system, n); fflush(stdout); bad += n != 20;
    });
    for (std::thread &t : threads) t.join();
    return bad;
}
