/* PCL's board of the Maxi machines: an INS8060 (SC/MP II), 256 bytes of memory and 64 that a battery keeps. The reels tell their place with two sensors that read a strip of codes.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "machine.h"
#include <algorithm>
#include "../../src/cpu/ins8060/ins8060.h"
namespace {
enum Setting { REEL_SENSORS = 0x82 };                                                   // 0: three reels in one row of inputs, 1: four reels in two rows
constexpr int CLOCK = 500000, TICK = 10000, MAINS = 5000, NONE = 0xFF;

class PclMaxi final : public Machine {
public:
    explicit PclMaxi(const Game &g) : game(g), sensors(g.setting(REEL_SENSORS)) {
        size_t at = 0; for (const auto &f : g.roms) { const size_t n = std::min(f.size(), rom.size() - at); std::copy_n(f.begin(), n, rom.begin() + (ptrdiff_t)at); at += n; }
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), kept.size()), kept.begin());
        for (size_t i = 0; i < reel.size(); i++) { reel[i].setup_usual(g.reel[i], 2); out.reel[i] = reel[i].shown(); }
        // The strip has 20 symbols: a start mark and five bits, the other way up.
        for (int symbol = 20; symbol; symbol--) { strip[(size_t)symbol * 12 % 240] = 3; for (int i = 0; i < 5; i++) strip[(size_t)(symbol * 12 - 2 - 2 * i)] = (uint8_t)(2 - (symbol << i >> 4 & 1)); }
        // The sound is an oscillator with six resistors that the program connects.
        static constexpr double ohms[6] = { 33000, 16000, 8200, 3900, 2000, 1000 };
        for (size_t i = 1; i < half_waves.size(); i++) { double total = 0; for (size_t k = 0; k < 6; k++) if (i >> k & 1) total += 1 / ohms[k]; half_waves[i] = (int)(CLOCK * 0.0024 / (15 * 160 / (1 / total + 160) * 2) / 2); }
        reset();
    }
    void reset() override {
        ins8060_reset(&cpu, &wait); out.lamp = {}; out.digit = {}; out.meters = meters = 0; tick = mains = 0; ticked = false; line = 0; half_wave = tone_left = 0; high = false;
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) {
            const int cycles = std::max(1, (int)ins8060_step(&cpu, &wait, &host, this)); budget -= cycles;
            if ((tick += cycles) >= TICK) { tick -= TICK; ticked = true; }
            if ((mains += cycles) >= MAINS) { mains -= MAINS; line ^= 0x40; }
            hear(cycles);
        }
    }
    std::vector<uint8_t> memory() const override { return { kept.begin(), kept.end() }; }
    uint32_t place() const override { return cpu.pc & 0xFFFF; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }                  // coins are inputs like any other
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    void hear(int cycles) {
        if (tone_left > 0 && (tone_left -= cycles) <= 0) { high = half_wave && !high; tone_left = half_wave ? std::max(1, tone_left + half_wave) : 0; }
        level += high * cycles; heard += cycles; constexpr double each = CLOCK / (double)SOUND_RATE;
        while (heard >= each) { heard -= each; const float v = std::min(1.f, (float)(level / each)); level = std::max(0.0, level - each); rest += (v - rest) * 0.001f; sound.push_back((int16_t)((v - rest) * 0x4000)); }
    }
    int code(size_t n) const { return reel[n].present() ? strip[(size_t)(reel[n].at() / 2) % strip.size()] : 0; }
    uint8_t row(int n) const {
        if (n == 1 && sensors == 0) return (uint8_t)(code(2) << 4 | code(1) << 2 | code(0)); if (n == 1 && sensors == 1) return (uint8_t)(code(1) << 2 | code(0));
        if (n == 1) return 0; if (n == 2 && sensors == 1) return (uint8_t)(code(3) << 2 | code(2)); return inputs[(size_t)n] & 0x3F;
    }
    uint8_t read(uint32_t a) {
        switch (a >> 10) {
        case 0: case 1: case 2: case 3: return rom[a]; case 4: return ram[a & 0xFF]; case 5: return kept[a & 0x3F];
        case 6: if ((a & 0x140) == 0x140) return (uint8_t)((inputs[0] & 0x3F) | line); break;
        case 7: if ((a & 0x140) == 0x40) { for (int i = 0; i < 6; i++) if ((a & 0x3F) == 1u << i) return (uint8_t)(row(i + 1) | line); return 0; } break;
        }
        strange++; return 0;
    }
    void write(uint32_t a, uint8_t v) {
        static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F };
        if (a >> 10 == 4) { ram[a & 0xFF] = v; return; } if (a >> 10 == 5) { kept[a & 0x3F] = v; return; } if (a >> 10 == 6) return; if (a >> 10 != 7) { strange++; return; }
        const size_t group = a >> 3 & 7, n = a & 7; v &= 0x3F;
        switch (group) {
        case 0: lamps(n * 8, v); if (n == 3) meters = (meters & 0x3F) | (uint32_t)v << 6; else if (n == 4) meters = (meters & 0xFC0) | v; out.meters = meters; break;
        case 1: lamps(0x30 + n * 8, v); break;
        case 2: if (n < 4 && reel[n].drive_bfm((uint8_t)~v)) out.reel[n] = reel[n].shown(); break;
        case 3: case 4: out.digit[group - 3] = shapes[v & 15]; out.digit_light[group - 3] = 255; break;
        case 6: half_wave = half_waves[v]; if (tone_left < 1) tone_left = half_wave; break;
        case 7: break; default: strange++;
        }
    }
    void lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 6; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    static uint8_t bus_read(void *m, uint32_t a) { return ((PclMaxi *)m)->read(a & 0x1FFF); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((PclMaxi *)m)->write(a & 0x1FFF, v); }
    static uint8_t alarm(void *m) { PclMaxi &p = *(PclMaxi *)m; return p.ticked || p.inputs[0] & 0x3F; }
    static void flags(void *m, uint8_t v) { if (v & 2) ((PclMaxi *)m)->ticked = false; }
    static void nothing(void *, uint8_t) {}
    static uint8_t none(void *) { return 0; }
    static constexpr Ins8060Host host = { bus_read, bus_write, nothing, none, nothing, alarm, none, flags };
    const Game &game; uint32_t sensors; std::array<uint8_t, 0x1000> rom{}; std::array<uint8_t, 0x100> ram{}; std::array<uint8_t, 0x40> kept{}; std::array<uint8_t, 240> strip{}; std::array<int, 64> half_waves{};
    Ins8060Registers cpu{}; uint8_t wait = 0, line = 0; std::array<Reel, 4> reel; double budget = 0, heard = 0, level = 0; float rest = 0; int tick = 0, mains = 0, half_wave = 0, tone_left = 0, strange = 0; uint32_t meters = 0; bool ticked = false, high = false;
};
}
std::unique_ptr<Machine> make_pcl_maxi(const Game &g) { return std::make_unique<PclMaxi>(g); }
