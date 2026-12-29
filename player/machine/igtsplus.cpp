/* The S-Plus of IGT (1980s and 90s): an 80C32 at 10 MHz, two serial lines, an AY-3-8910, five reels, a hopper that pays coins, and a small memory on two wires. Lamps, coils and buttons hang on long shift registers.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. Written without a game to try. */
#include "../sound/chips.h"
#include "hopper.h"
#include "machine.h"
#include "smallparts.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/mcs51_chip.h"
}
namespace {
constexpr int CRYSTAL = 10000000, CLOCK = CRYSTAL / 12, REELS = 5, NONE = 0xFF, SHIFT_TIME = 171, FIRST = 28;        // shift time: for eight bits

class IgtSPlus final : public Machine {
public:
    explicit IgtSPlus(const Game &g) : game(g) {
        const auto put = [](const std::vector<std::vector<uint8_t>> &files, uint8_t *to, size_t room) { for (const auto &f : files) { const size_t n = std::min(f.size(), room); to = std::copy_n(f.begin(), n, to); room -= n; } };
        put(g.roms, rom.data(), rom.size()); put(g.slave_roms, more.data(), more.size()); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        if (g.memory.size() > ram.size()) std::copy_n(g.memory.begin() + (ptrdiff_t)ram.size(), std::min(g.memory.size() - ram.size(), settings.bytes.size()), settings.bytes.begin()); else std::copy_n(g.settings.begin(), std::min(g.settings.size(), settings.bytes.size()), settings.bytes.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup(g.reel[i], 0, 0, FIRST);
        reset();
    }
    void reset() override {
        chip = {}; chip.features = MCS51_80C52; chip.ram_top = 0xFF; chip.interrupts = 6; duart_reset(&duart, 1); duart.cycles_per_clock = (int32_t)((int64_t)CRYSTAL * 64 / 3686400); duart_update_timing(&duart);
        tones.reset(); settings.reset(); hopper.drive(false); shifted = latched = 0; next_out = reel_lines = digit = digit_value = coin = 0; next_in = 0; shift_wait = 0; coin_wait = 0; part = 0; out.lamp = {}; out.digit = {}; out.meters = 0; mcs51_chip_reset(&chip, &host, this);
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = std::max(1, (int)mcs51_chip_run(&chip, &host, this)); budget -= cycles; devices(cycles); }
        for (size_t i = 0; i < REELS; i++) out.reel[i] = reel[i].shown();
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> v(ram.begin(), ram.end()); v.insert(v.end(), settings.bytes.begin(), settings.bytes.end()); return v; }
    uint32_t place() const override { return chip.pc; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int numbers[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(numbers[which], NONE); n != NONE) press(n, on);
    }
private:
    enum Page { SWITCHES_AND_LAMPS, RAM_LOW, DIGITS, SERIAL, SOUND, MEMORY_AND_REELS, STROBE, RAM_HIGH };       // the upper four bits of an address
    enum Bits : uint32_t { LAMPS = 0xFC3FE, TOP_LAMP = 0x1000, DOOR_LAMP = 0x100000, MOTOR = 0x10002000, FORWARD = 0x20000000 };
    void devices(int cycles) {
        if (duart.busy) duart_run(&duart, cycles * 12);
        mcs51_chip_line(&chip, MCS51_INT0, (duart.isr & duart.imr) != 0);
        if (shift_wait && (shift_wait -= cycles) <= 0) { shift_wait = 0; shifted = shifted << 8 | next_out; }
        if ((part += cycles) >= CLOCK / 1000) { part -= CLOCK / 1000; hopper.tick(); }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    uint8_t second_row() {                                                              // a coin passes three sensors, one after another
        static constexpr uint8_t sensors[7] = { 0, 1, 3, 7, 6, 4, 0 };
        if (!(inputs[0] & 1)) { if (coin > 5) coin = 0; } else if (!coin && latched & TOP_LAMP) { coin = 1; coin_wait = 10; }
        if (coin_wait && !--coin_wait && ++coin < 6) coin_wait = 10;
        return (uint8_t)((hopper.blocked ? 0x10 : 0) | (inputs[1] & 0xE8) | sensors[coin] | (latched & DOOR_LAMP ? 8 : 0));
    }
    // The wheels have a slot for each half stop, and a wider one where the first stop is.
    bool slot(size_t i) const { int k = reel[i].at() / 2; if (k == 90 || k > 192) return false; if (k > 90) k--; k %= 18; return k == 2 || k > 10; }
    uint8_t read_external(uint32_t a) {
        switch (a >> 12) {
        case SWITCHES_AND_LAMPS: { shift_wait = SHIFT_TIME; const uint8_t v = next_in == 1 ? second_row() : inputs[(size_t)next_in & 31]; next_in++; return v; }
        case RAM_LOW: return ram[a & 0xFFF]; case RAM_HIGH: return ram[0x1000 | (a & 0xFFF)];
        case SERIAL: return duart_read(&duart, a & 15); case SOUND: return chosen == 14 ? game.switches[0] : tones.read();
        case MEMORY_AND_REELS: { uint8_t v = 0x40; for (size_t i = 0; i < REELS; i++) if (reel[i].present() && slot(i)) v |= (uint8_t)(1 << i); return settings.answer ? v | 0x80 : v; }
        }
        return a >= 0x8000 ? more[a & 0x7FFF] : 0xFF;
    }
    void write_external(uint32_t a, uint8_t v) {
        switch (a >> 12) {
        case SWITCHES_AND_LAMPS: next_out = v; return; case RAM_LOW: ram[a & 0xFFF] = v; return; case RAM_HIGH: ram[0x1000 | (a & 0xFFF)] = v; return;
        case DIGITS: digit_value = ~v & 15; digit = v >> 4; return; case SERIAL: duart_write(&duart, a & 15, v); return;
        case SOUND: if (a & 1) tones.write(v); else { chosen = v & 15; tones.select(chosen); } return; case MEMORY_AND_REELS: settings.lines(v & 4, v & 1); return; case STROBE: strobe(); return;
        }
    }
    void strobe() {
        static constexpr uint8_t lamps[15] = { 2, 1, 3, 4, 6, 7, 8, 5, 9, 15, 16, 17, 18, 19, 14 }; next_in = 0; const uint32_t changed = shifted ^ latched;
        for (size_t i = 0; i < 15; i++) if (LAMPS >> lamps[i] & 1 && !(changed >> lamps[i] & 1)) out.lamp[i] = shifted >> lamps[i] & 1 ? 255 : 0;      // one that changes each time is only tested
        out.lamp[16] = shifted & TOP_LAMP ? 255 : 0; if (changed & MOTOR) { if ((shifted & MOTOR) == MOTOR) hopper.drive(true); else hopper.drive(false); }
        out.meters = shifted >> 21 & 0x3F; latched = shifted;
    }
    void port_1(uint8_t v) {
        for (size_t i = 0; i < REELS; i++) if ((v & ~reel_lines) >> i & 1) reel[i].move(latched & FORWARD ? 1 : -1);
        static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7C, 7, 0x7F, 0x67 };
        for (size_t i = 0; i < 3; i++) if ((reel_lines & ~v) >> (5 + i) & 1) { const size_t n = (i + 1) * 16 - 1 - digit; out.digit[n] = shapes[digit_value]; out.digit_light[n] = 255; }
        reel_lines = v;
    }
    static IgtSPlus &me(void *m) { return *(IgtSPlus *)m; }
    static uint8_t bus_program(void *m, uint32_t a) { return me(m).rom[a & 0xFFFF]; }
    static uint8_t bus_port(void *m, uint32_t p) { return p == 3 ? (uint8_t)(0xF7 | (me(m).shift_wait ? 8 : 0)) : 0xFF; }
    static void bus_port_out(void *m, uint32_t p, uint8_t v) { if (p == 1) me(m).port_1(v); }
    static uint8_t bus_read(void *m, uint32_t a) { return me(m).read_external(a & 0xFFFF); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { me(m).write_external(a & 0xFFFF, v); }
    static void nothing(void *, uint32_t, uint8_t) {}
    static constexpr Mcs51ChipHost host = { bus_program, bus_port, bus_port_out, bus_read, bus_write, nothing, nothing };
    const Game &game; std::array<uint8_t, 0x10000> rom{}; std::array<uint8_t, 0x8000> more{}; std::array<uint8_t, 0x2000> ram{}; Mcs51Chip chip{}; Duart68681 duart{}; Ay8910 tones{ CRYSTAL / 8 }; SmallMemory settings; std::array<Reel, REELS> reel; Hopper hopper;
    uint32_t shifted = 0, latched = 0; uint8_t next_out = 0, reel_lines = 0, digit = 0, digit_value = 0, coin = 0, chosen = 0; int next_in = 0, shift_wait = 0, coin_wait = 0, part = 0; double budget = 0, heard = 0; float rest = 0;
};
}
std::unique_ptr<Machine> make_igt_splus(const Game &g) { return std::make_unique<IgtSPlus>(g); }
