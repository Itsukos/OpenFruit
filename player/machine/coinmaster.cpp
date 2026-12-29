/* Coinmaster's board with a screen, from quiz and poker machines: a Z80 at 3.5 MHz, three 6821s, an AY-3-8910 and a picture of 46 by 32 characters in two bits. Questions are in a memory of their own.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. Written without a game to try. */
#include "../sound/chips.h"
#include "machine.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/pia6821.h"
}
#include "../../src/cpu/z80/z80.h"
namespace {
constexpr int CLOCK = 3500000, SOUND_CLOCK = 1750000, FRAME = 64814, COIN_SEEN = 500000, COLUMNS = 46, ROWS = 32, NONE = 0xFF;
constexpr uint32_t RAM = 0xC000, SHAPES = 0x20000, QUESTIONS = 0xA0000, CHARACTERS = 0xE240, COLOURS = 0xEA40, MORE_COLOURS = 0xF240;

class Coinmaster final : public Machine {
public:
    explicit Coinmaster(const Game &g) : game(g), shapes(SHAPES, 0), questions(QUESTIONS, 0) {
        const auto joined = [](const std::vector<std::vector<uint8_t>> &files) { std::vector<uint8_t> all; for (const auto &f : files) all.insert(all.end(), f.begin(), f.end()); return all; };
        const auto put = [](const std::vector<uint8_t> &from, auto &to, size_t room) { std::copy_n(from.begin(), std::min(from.size(), room), to.begin()); };
        put(joined(g.roms), memory_, RAM); std::copy_n(g.memory.begin(), std::min<size_t>(g.memory.size(), memory_.size() - RAM), memory_.begin() + RAM);
        std::vector<uint8_t> a = joined(g.video_roms), b = joined(g.slave_roms); if (a.size() > b.size()) std::swap(a, b); if (a.empty()) std::swap(a, b);      // the questions need more room than the shapes of the letters
        put(a, shapes, SHAPES); put(b, questions, QUESTIONS);
        static constexpr uint8_t order[8] = { 3, 2, 4, 1, 5, 0, 6, 7 }; for (uint8_t &v : questions) { uint8_t r = 0; for (int i = 0; i < 8; i++) if (v >> order[i] & 1) r |= (uint8_t)(0x80 >> i); v = r; }
        out.video[0] = { COLUMNS * 8, ROWS * 8, std::vector<uint32_t>((size_t)COLUMNS * ROWS * 64, 0xFF000000), 1 };
        for (size_t i = 0; i < 3; i++) pia_connect(&pia[i], (uint8_t)i, nullptr);
        reset();
    }
    void reset() override {
        cpu = {}; hidden = {}; cpu.sp = cpu.af = 0xFFFF; tones.reset(); for (Pia6821 &p : pia) pia_reset(&p); chosen = 0; row = 0; question = {}; turn_ = 0; coin_seen = 0; coin_wait = 0; elapsed = 0; out.lamp = {}; out.meters = 0;
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { memory_.begin() + RAM, memory_.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 7, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum { COINS_AND_LAMPS, METERS, PAYS };                                             // the three 6821s
    int instruction() {
        if (pia[METERS].interrupt[0] && cpu.iff1 && !hidden.after_ei) if (const uint32_t t = z80_interrupt(&cpu, &hidden, 0xFF, &host, this)) return (int)t;
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        if ((elapsed += cycles) >= FRAME) { elapsed -= FRAME; pia_set_ca1(&pia[METERS], 1); pia_set_ca1(&pia[METERS], 0); turn_ = (turn_ + 1) & 3; picture(); }
        if (coin_wait > 0 && (coin_wait -= cycles) <= 0) coin_seen = 0;
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    void picture() {
        static constexpr uint32_t colours[8] = { 0xFF000000, 0xFF0000FF, 0xFF00FF00, 0xFF00FFFF, 0xFFFF0000, 0xFFFF00FF, 0xFFFFFF00, 0xFFFFFFFF };
        Video &v = out.video[0]; for (size_t n = 0; n < (size_t)COLUMNS * ROWS; n++) {
            const uint32_t a = memory_[COLOURS + n], b = memory_[MORE_COLOURS + n], shape = (memory_[CHARACTERS + n] | (a & 0x80) << 1 | (b & 0x80) << 2) * 8; const uint32_t shades[4] = { colours[b >> 3 & 7], colours[b & 7], colours[a >> 3 & 7], colours[a & 7] };
            uint32_t *to = &v.pixels[n / COLUMNS * 8 * (size_t)v.width + n % COLUMNS * 8];
            for (uint32_t y = 0; y < 8; y++, to += v.width) for (int x = 0; x < 8; x++) to[x] = shades[(shapes[shape + y] >> (7 - x) & 1) | (shapes[shape + y + 0x2000] >> (7 - x) & 1) << 1];
        }
        v.turn++;
    }
    uint8_t in(uint32_t p) {
        p &= 0xFF; if (p == 0) return questions[(question[0] | question[1] | question[2]) % QUESTIONS]; if (p == 0x40 || p == 0x70) return 0xFF;
        if (p == 0x41) return chosen == 14 ? (uint8_t)~game.switches[0] : tones.read();
        if (p >= 0x48 && p < 0x4C) {                                                    // coins, coins paid out and switches take turns on the same lines
            const uint8_t coins = inputs[7] & 15; if (coins) turn_ = 1; else if (turn_ == 1) turn_ = 2;
            const unsigned lines = turn_ == 1 ? coins : turn_ == 2 ? ~coin_seen & 7u : ~inputs[(size_t)turn_ + 6] & 7u;
            pia[0].input[0] = (uint8_t)(~inputs[row] & ~(lines | (unsigned)turn_ << 3 | inputs[0])); return pia_read(&pia[0], p & 3);
        }
        if (p >= 0x50 && p < 0x54) return pia_read(&pia[1], p & 3);
        if (p >= 0x58 && p < 0x5C) { pia[2].input[0] = (uint8_t)(~inputs[row + 1] & ~inputs[1]); return pia_read(&pia[2], p & 3); }
        strange++; return 0xFF;
    }
    void lamps(size_t first, uint8_t v, size_t count) { for (size_t i = 0; i < count; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void choose_row() { row = pia[0].line[1].c2 ? 2 : pia[0].line[0].c2 ? 4 : pia[2].line[1].c2 ? 6 : pia[2].line[0].c2 ? 8 : 0; }
    void write_port(uint32_t p, uint8_t v) {
        p &= 0xFF; const uint32_t x = v;
        switch (p) {
        case 0: { const uint8_t k = v; static constexpr uint32_t weights[7] = { 0x10, 0x800, 8, 4, 0x400, 2, 1 }; question[0] = 0; for (int i = 0; i < 7; i++) if (k >> i & 1) question[0] |= weights[i]; return; }
        case 1: question[1] = (x & 3) << 12 | (x & 12) << 5 | (x & 16) << 2 | (x & 32) << 4 | (x & 64) >> 1 | (x & 128) << 7; return;
        case 2: if ((x & 7) < 7) question[2] = (x & 7) << 15; if ((x >> 3 & 7) < 7) question[2] = (x >> 3 & 7) * 0x8000 + 0x38000; return;
        case 3: if ((x & 7) < 7) question[2] = (x & 7) * 0x8000 + 0x70000; return;
        case 0x40: chosen = v & 15; tones.select(chosen); return; case 0x41: tones.write(v); return;
        case 0x70: case 0x71: case 0xC1: return;                                         // the size of the picture. We always show all of it
        }
        const size_t n = p >= 0x48 && p < 0x4C ? 0 : p >= 0x50 && p < 0x54 ? 1 : p >= 0x58 && p < 0x5C ? 2 : 3; if (n == 3) { strange++; return; }
        Pia6821 &c = pia[n]; pia_write(&c, p & 3, v);
        if (n == METERS) { if (c.changed[0]) { out.meters = (uint8_t)~c.output[0]; pia_set_cb1(&c, c.output[0] == 0xFF); } if (c.changed[1]) lamps(0x40, c.output[1], 4); return; }
        if (c.changed[1]) lamps(n == PAYS ? 8 : 0, c.output[1], 8);
        if (n == PAYS && c.changed[1]) if (const uint8_t fell = (uint8_t)((c.changed[1] & ~c.output[1]) >> 5)) { coin_seen = fell; coin_wait = COIN_SEEN; }
        if (c.c2_changed[0] || c.c2_changed[1]) choose_row();
    }
    static uint8_t bus_read(void *m, uint32_t a) { return ((Coinmaster *)m)->memory_[a & 0xFFFF]; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { if ((a &= 0xFFFF) >= RAM) ((Coinmaster *)m)->memory_[a] = v; }
    static uint8_t bus_in(void *m, uint32_t p) { return ((Coinmaster *)m)->in(p); }
    static void bus_out(void *m, uint32_t p, uint8_t v) { ((Coinmaster *)m)->write_port(p, v); }
    static void bus_nothing(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, bus_nothing, bus_nothing };
    const Game &game; std::array<uint8_t, 0x10000> memory_{}; std::vector<uint8_t> shapes, questions; Z80Registers cpu{}; Z80Hidden hidden{}; std::array<Pia6821, 3> pia{}; Ay8910 tones{ SOUND_CLOCK }; std::array<uint32_t, 3> question{};
    double budget = 0, heard = 0; float rest = 0; size_t row = 0; int turn_ = 0, elapsed = 0, coin_wait = 0, strange = 0; uint8_t chosen = 0, coin_seen = 0;
};
}
std::unique_ptr<Machine> make_coinmaster(const Game &g) { return std::make_unique<Coinmaster>(g); }
