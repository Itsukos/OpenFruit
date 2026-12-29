/* Ace's video board (about 1980): a Z80 at 2.5 MHz, 256 bytes of memory and a picture of 32 columns made of characters and one row of moving objects per column.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "machine.h"
#include <algorithm>
#include "../../src/cpu/z80/z80.h"
namespace {
constexpr int CLOCK = 2500000, COLUMN = 1500, BLANK = 100, NONE = 0xFF, WIDTH = 256, HEIGHT = 512;

class AceVideo final : public Machine {
public:
    explicit AceVideo(const Game &g) : game(g) {
        join(g.roms, rom.data(), rom.size()); join(g.video_roms, shapes.data(), shapes.size());
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        out.video[0].width = WIDTH; out.video[0].height = HEIGHT; out.video[0].pixels.assign((size_t)WIDTH * HEIGHT, 0xFF000000);
        reset();
    }
    void reset() override {
        cpu = {}; hidden = {}; cpu.sp = cpu.af = 0xFFFF; screen = {}; colours = {}; meters = 0; out.lamp = {}; out.meters = 0;
        column = blank = 0; column_left = 0; wanted = in_blank = high = false; half_wave = tone_left = 0;
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { picture(); const int cycles = instruction(); budget -= cycles; blank -= cycles; column_left -= cycles; hear(cycles); } }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }                  // coins are inputs like any other
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    static void join(const std::vector<std::vector<uint8_t>> &files, uint8_t *to, size_t room) { for (const auto &f : files) { const size_t n = std::min(f.size(), room); to = std::copy_n(f.begin(), n, to); room -= n; } }
    int instruction() {
        if (wanted && cpu.iff1 && !hidden.after_ei) { wanted = false; if (const uint32_t t = z80_interrupt(&cpu, &hidden, 0xFF, &host, this)) return (int)t; }
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void picture() {
        if (blank < 1) in_blank = false;
        if (column_left > 0) return;
        column_left += COLUMN; if (draw(column)) changed = true;
        for (size_t i = 0; i < 32; i++) if (screen[0x400 + column + i * 32] == 12) { wanted = true; break; }       // a mark that asks for an interrupt
        if (++column == 32) { column = 0; in_blank = true; blank = BLANK; if (changed) out.video[0].turn++; changed = false; }
    }
    void hear(int cycles) {
        if (tone_left > 0 && (tone_left -= cycles) <= 0) { high = half_wave && !high; tone_left = half_wave ? std::max(1, tone_left + half_wave) : 0; }
        level += high * cycles; heard += cycles; constexpr double each = CLOCK / (double)SOUND_RATE;
        while (heard >= each) { heard -= each; const float v = std::min(1.f, (float)(level / each)); level = std::max(0.0, level - each); rest += (v - rest) * 0.001f; sound.push_back((int16_t)((v - rest) * 0x4000)); }
    }

    // One column of 32 characters. The top of the screen is the end of memory. Each line of a character is two lines here.
    bool draw(size_t c) {
        static constexpr uint32_t plain[4] = { 0xFFFFFFFF, 0xFFFF0000, 0xFF00FF00, 0xFF0000FF }, mixed[8] = { 0xFF000000, 0xFFFF0000, 0xFF00FF00, 0xFFFFFFFF, 0xFF0000FF, 0xFFFFFF00, 0xFFFF7F00, 0xFF7F3F1F };
        bool other = false, second = false; Object o;
        for (size_t x = 0; x < 8; x++) {
            uint32_t *to = out.video[0].pixels.data() + (HEIGHT - 1) * WIDTH + c * 8 + x; o.planes = {};
            auto put = [&](uint32_t colour) { if (*to != colour) { *to = colour; other = true; } to -= WIDTH; };
            for (size_t i = 0; i < 32; i++) {
                const uint8_t shape = screen[c + i * 32], kind = screen[0x400 + c + i * 32];
                if (kind < 4) { const uint8_t bits = shapes[0x1800 + ((shape * 8u + x) & 0x7FF)]; for (int k = 0; k < 16; k++) put(bits >> (7 - k / 2) & 1 ? plain[kind] : 0xFF000000); continue; }
                if (kind > 4 && kind < 8) { for (int k = 0; k < 16; k++) { put(mixed[o.planes[0] >> 7 | (o.planes[1] >> 6 & 2) | (o.planes[2] >> 5 & 4)]); move(o, 2, kind, x); } continue; }
                for (int k = 0; k < 16; k++) put(0xFF000000);
                if (!(kind & 8)) continue;
                if (second) { o.row = (uint8_t)((shape & 3) << 5); o.at = (uint8_t)(o.at + (shape & 4) * 4); o.wait = 15; move(o, 12, kind, x); } else o.at = shape & 15;
                second = !second;
            }
        }
        return other;
    }
    struct Object { std::array<uint8_t, 3> planes{}; uint8_t at = 0, wait = 0, row = 0; };                        // where the drawing of the objects is
    void move(Object &o, int steps, uint8_t kind, size_t x) const {
        for (; steps; steps--) {
            if (o.wait != 15) { o.wait++; continue; }
            o.wait = kind == 12 ? 0 : (uint8_t)(12 | (kind & 3));                          // how much taller than its data the object is
            if ((o.at & 7) == 7) { const size_t a = (size_t)(colours[o.at >> 5] ^ 15) * 128 + (uint8_t)((o.at >> 3 & 3) + o.row + x * 4); for (size_t p = 0; p < 3; p++) o.planes[p] = shapes[(a + p * 0x800) & 0x1FFF]; }
            else for (uint8_t &p : o.planes) p = (uint8_t)(p << 1);
            o.at++;
        }
    }

    static uint8_t mixed_up(uint8_t v) { return (uint8_t)((v & 1) << 3 | (v & 2) << 1 | (v & 4) << 2 | (v & 8) >> 2 | (v & 16) >> 4 | (v & 0xE0)); }       // how the switches are connected
    uint8_t read(uint32_t a) {
        switch (a >> 13) {
        case 0: return rom[a]; case 1: return ram[a & 0xFF]; case 2: return a < 0x4800 ? screen[a & 0x7FF] : 0;
        case 4: {
            const int n = a & 7; auto bit = [&](uint8_t v) { return v >> n & 1; };
            return (uint8_t)~(bit(inputs[0]) | bit(inputs[1]) << 1 | bit(inputs[2]) << 2 | bit(mixed_up(game.switches[0])) << 3 | bit(mixed_up(game.switches[1])) << 4 | (in_blank ? 0 : 0x20));
        }
        }
        strange++; return 0;
    }
    void write(uint32_t a, uint8_t v) {
        static constexpr uint8_t first[5] = { 0, 8, 0x18, 0x20, 0x10 };
        switch (a >> 13) {
        case 1: ram[a & 0xFF] = v; return; case 2: if (a < 0x4800) screen[a & 0x7FF] = v; return; case 3: colours[a & 7] = v & 15; return; case 6: return;
        case 5: {
            const size_t n = a & 7; if (n < 5) for (size_t i = 0; i < 8; i++) out.lamp[first[n] + i] = v >> i & 1 ? 255 : 0;
            if (n == 2) out.meters = meters = (meters & 0x100) | (v & 0x2E); if (n == 3) out.meters = meters = (meters & 0x2E) | (v & 1u) << 8;
            if (n == 6) { half_wave = (0xFF - ((v & 0x3F) * 4 + 3)) << 6; if (tone_left < 1) tone_left = half_wave; }
            return;
        }
        }
        strange++;
    }
    static uint8_t bus_read(void *m, uint32_t a) { return ((AceVideo *)m)->read(a & 0xFFFF); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((AceVideo *)m)->write(a & 0xFFFF, v); }
    static uint8_t bus_in(void *m, uint32_t) { ((AceVideo *)m)->strange++; return 0xFF; }
    static void bus_out(void *m, uint32_t, uint8_t) { ((AceVideo *)m)->strange++; }
    static void nothing(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, nothing, nothing };
    const Game &game; std::array<uint8_t, 0x2000> rom{}, shapes{}; std::array<uint8_t, 0x100> ram{}; std::array<uint8_t, 0x800> screen{}; std::array<uint8_t, 8> colours{}; Z80Registers cpu{}; Z80Hidden hidden{};
    double budget = 0, heard = 0, level = 0; float rest = 0; size_t column = 0; int column_left = 0, blank = 0, half_wave = 0, tone_left = 0, strange = 0; uint32_t meters = 0; bool wanted = false, in_blank = false, high = false, changed = false;
};
}
std::unique_ptr<Machine> make_ace_video(const Game &g) { return std::make_unique<AceVideo>(g); }
