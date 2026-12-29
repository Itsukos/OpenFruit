/* The board of Inder, from Spain: a Z80 at 3.68 MHz with an SN76489, lamps, two digits and two hoppers.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. Written without a game to try. */
#include "../sound/chips.h"
#include "hopper.h"
#include "machine.h"
#include <algorithm>
#include "../../src/cpu/z80/z80.h"
namespace {
constexpr int CLOCK = 3680000, TICK = 15000, MILLISECOND = CLOCK / 1000, NONE = 0xFF;

class Inder final : public Machine {
public:
    explicit Inder(const Game &g) : game(g) {
        size_t total = 0; for (const auto &r : g.roms) { const size_t n = std::min(r.size(), memory_.size() - total); std::copy_n(r.begin(), n, memory_.begin() + (ptrdiff_t)total); total += n; }
        std::fill(memory_.begin() + RAM, memory_.begin() + RAM_END, uint8_t(0)); std::copy_n(g.memory.begin(), std::min<size_t>(g.memory.size(), SAVED), memory_.begin() + SAVED_AT);
        for (Hopper &h : hopper) { h.coin = 60; h.pause = 190; }
        reset();
    }
    void reset() override { cpu = {}; hidden = {}; cpu.sp = cpu.af = 0xFFFF; tones.reset(); for (Hopper &h : hopper) h.drive(false); row = 0; elapsed = part = 0; wanted = false; out.lamp = {}; out.digit = {}; out.meters = 0; }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { memory_.begin() + SAVED_AT, memory_.begin() + SAVED_AT + SAVED }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }                  // coins are inputs like any other
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum { RAM = 0x4000, RAM_END = 0x4500, SAVED_AT = 0x4400, SAVED = 0x100, INPUTS = 0x4800, OUTPUTS = 0x4900, SOUND = 0x4B00 };
    int instruction() {
        if (wanted && cpu.iff1 && !hidden.after_ei) if (const uint32_t t = z80_interrupt(&cpu, &hidden, 0xFF, &host, this)) { wanted = false; return (int)t; }
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        if ((elapsed += cycles) >= TICK) { elapsed -= TICK; wanted = true; }
        if ((part += cycles) >= MILLISECOND) { part -= MILLISECOND; for (Hopper &h : hopper) h.tick(); }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < 0x3000 || (a >= RAM && a < RAM_END)) return memory_[a];
        if (a < INPUTS || a > INPUTS + 6) { strange++; return 0xFF; }
        if (!row) return (uint8_t)~game.switches[0];
        uint8_t v = inputs[row]; if (row == 5) v = (uint8_t)((v & 0xF5) | hopper[0].blocked << 3 | hopper[1].blocked << 1);
        return (uint8_t)~v;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a >= RAM && a < RAM_END) { memory_[a] = v; return; }
        if (a >= INPUTS && a < INPUTS + 8) { row = a & 7; return; }
        if (a == SOUND) { uint8_t r = 0; for (int i = 0; i < 8; i++) r = (uint8_t)(r << 1 | (v >> i & 1)); tones.write(r); return; }         // its lines are in the other order
        if (a < OUTPUTS || a >= OUTPUTS + 8) { strange++; return; }
        const size_t n = a & 7; if (n == 0) { hopper[0].drive(!(v & 2)); hopper[1].drive(!(v & 1)); out.meters = (v >> 5 & 1u) | (v >> 6 & 2u); }
        if (n == 4) {
            static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F };
            out.digit[0] = shapes[v >> 4]; out.digit[1] = shapes[v & 15] | 0x80u; out.digit_light[0] = out.digit_light[1] = 255;
        }
        for (size_t i = 0; i < 8; i++) out.lamp[n * 8 + i] = v >> i & 1 ? 255 : 0;
    }
    static uint8_t bus_read(void *m, uint32_t a) { return ((Inder *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Inder *)m)->write(a, v); }
    static uint8_t bus_in(void *m, uint32_t) { ((Inder *)m)->strange++; return 0xFF; }
    static void bus_out(void *, uint32_t, uint8_t) {}
    static void bus_nothing(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, bus_nothing, bus_nothing };
    const Game &game; std::array<uint8_t, 0x10000> memory_{}; Z80Registers cpu{}; Z80Hidden hidden{}; Sn76489 tones{ 2000000 }; std::array<Hopper, 2> hopper;
    double budget = 0, heard = 0; float rest = 0; size_t row = 0; int elapsed = 0, part = 0, strange = 0; bool wanted = false;
};
}
std::unique_ptr<Machine> make_inder(const Game &g) { return std::make_unique<Inder>(g); }
