/* The board that MFME calls Blackbox (about 1980), of Fiesta and Fire Cracker: a 6800 at 1 MHz, a 6821, 64 half bytes of memory with a battery, and latches that are written one bit at a time.
   A motor turns the reels until a latch stops them. MFME also knows a kind with stepper motors (setting 0x65), which no known game has: its reels stand still here.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "machine.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/pia6821.h"
}
#include "../../src/cpu/m6800/m6800.h"
namespace {
enum Setting { KEEPS_MEMORY = 0x64, REEL_KIND = 0x65, SOUND_KIND = 0x68, MOTOR_LINE = 0x79, TWO_WAYS, SPARE_ROW };
constexpr int CLOCK = 1000000, NMI_TIME = 10000, IRQ_TIME = 2000, REEL_STEP = 6000, NONE = 0xFF;

class Blackbox final : public Machine {
public:
    explicit Blackbox(const Game &g) : game(g), sound_kind(g.setting(SOUND_KIND)), keeps(g.setting(KEEPS_MEMORY)), steppers(g.setting(REEL_KIND)), two_ways(g.setting(TWO_WAYS, 1)), motor((uint8_t)(0x10 << (g.setting(MOTOR_LINE) & 3))), spare((uint8_t)(8 << (g.setting(SPARE_ROW, 1) & 7))) {
        for (const auto &r : g.roms) rom.insert(rom.begin(), r.begin(), r.end()); if (rom.size() < 0x10000) rom.insert(rom.begin(), 0x10000 - rom.size(), 0xFF);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), kept.size()), kept.begin());
        for (size_t i = 0; i < reel.size(); i++) { reel[i].setup_usual(g.reel[i], 0); turning[i] = reel[i].present() && reel[i].at() % detent(i); }
        reset();
    }
    void reset() override {
        now = 0; pia_connect(&pia, 0, &interrupts); pia_reset(&pia); nmi = irq = reel_wait = 0; address = chosen = bit = value = 0; latch = {}; period = half_wave = 0; high = false; out.lamp = {}; out.digit = {}; out.meters = 0; waiting = false; cpu = {}; m6800_reset(&cpu, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { kept.begin(), kept.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum Latch { COILS, MOTORS, METERS, LAMPS, MORE_LAMPS, STROBES, LATCHES };
    int interrupt(uint32_t vector) { const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, vector, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME; }
    int instruction() {
        if (nmi > NMI_TIME) { nmi -= NMI_TIME; return interrupt(0xFFFC); }
        if (irq > IRQ_TIME) { irq -= IRQ_TIME; if (!(cpu.cc & 0x10)) return interrupt(0xFFF8); }
        return waiting ? 4 : (int)m6800_step(&cpu, M6800_6800, &host, this);
    }
    int detent(size_t i) const { return std::max(1, game.reel[i].steps / std::max(1, game.reel[i].stops)); }
    void devices(int cycles) {
        nmi += cycles; irq += cycles;
        if (!steppers && (reel_wait += cycles) > REEL_STEP) {
            reel_wait -= REEL_STEP; const int way = two_ways && latch[METERS] & 0x80 ? -1 : 1;
            if (latch[MOTORS] & motor) for (size_t i = 0; i < 4; i++) {
                if (!reel[i].present()) continue; if (latch[MOTORS] >> i & 1) turning[i] = true; if (!turning[i]) continue;
                reel[i].move(way); out.reel[i] = reel[i].shown(); if (reel[i].at() % detent(i) == 0) turning[i] = false;
            }
        }
        for (int i = 0; i < cycles; i++) {
            if (half_wave > 0 && --half_wave == 0) { high = period && !high; half_wave = period; }
            level += high ? 1.f : 0.f; if ((heard += 1) >= CLOCK / (double)SOUND_RATE) { const float v = level / (float)(CLOCK / (double)SOUND_RATE); heard -= CLOCK / (double)SOUND_RATE; level = 0; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 9000, -32767.f, 32767.f)); }
        }
    }
    void tone(int cycles) { period = cycles / 2; if (half_wave < 1) half_wave = period; }
    // Two sensors for each reel: one at each stop, and one at the first.
    uint8_t sensors() const {
        uint8_t v = 0; for (size_t i = 0; i < 4; i++) { if (!reel[i].present()) continue; const int at = reel[i].at(), past = at % detent(i), left = game.reel[i].steps - at; if (past >= 4 && past <= 6) { v |= (uint8_t)(2 << 2 * i); if (left >= 4 && left <= 6) v |= (uint8_t)(1 << 2 * i); } } return v;
    }
    uint8_t read(uint32_t a) {
        const uint32_t n = a & 7; const uint8_t strobes = latch[STROBES]; const auto line = [n](unsigned v) { return (uint8_t)((v >> n & 1) << 7); };
        switch (a >> 11 & 15) {
        case 0: return (a & 0xFFFF) < 0x80 ? ram[a & 0x7F] : 0;
        case 1: return 2;                                                               // a 6850 that nothing is connected to
        case 2: pia.input[1] = keeps && pia.output[0] & 0x40 ? kept[address] : 15; return pia_read(&pia, a & 3);
        case 3: return line((strobes & 1 ? inputs[2] : 0u) | (strobes & 2 ? inputs[4] : 0u) | (strobes & 4 ? sensors() : 0u) | (strobes & spare && n < 2 ? inputs[5] : 0u));
        case 4: return line(inputs[0] | (strobes & 1 ? inputs[1] : 0u) | (strobes & 2 ? inputs[3] : 0u));
        case 12: case 13: case 14: case 15: return rom[0x8000 | (a & 0x7FFF)];
        }
        strange++; return 0;
    }
    void lamps(size_t first, uint32_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void lamp(size_t first) { out.lamp[first + chosen] = bit ? 255 : 0; }
    void digit(size_t n) { static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F }; out.digit[n] = shapes[value]; out.digit_light[n] = 255; }
    bool store(Latch n) { const uint8_t before = latch[n]; if (bit) latch[n] |= (uint8_t)(1 << chosen); else latch[n] &= (uint8_t)~(1 << chosen); return latch[n] != before; }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x80) { ram[a] = v; return; }
        switch (a >> 11 & 15) {
        case 0:
            switch (a >> 7 & 15) {
            case 2: case 3: return;                                                     // the stepper motors
            case 4: digit(2); lamp(0x48); return; case 5: lamp(0x40); return; case 6: lamp(0x38); return;
            case 7: { static constexpr int tones[8] = { 5000, 1333, 1136, 791, 666, 500, 357, 270 }; const size_t n = chosen * 2u | bit; if (sound_kind == 2) tone(n && n >= 8 ? tones[15 - n] : 0); lamp(0x30); return; }
            case 8: lamp(0x28); return; case 9: digit(3); lamp(0x20); return;
            case 10: {
                static constexpr int usual[8] = { 5000, 1333, 1136, 791, 666, 500, 357, 270 }, other[16] = { 0, 400, 430, 460, 490, 520, 550, 650, 770, 890, 1020, 1160, 1300, 2800, 4500, 7000 };
                digit(4); if (sound_kind == 0) tone(value < 8 ? 0 : usual[value - 8]); else if (sound_kind == 1) tone(other[value]); return;
            }
            case 11: digit(1); return; case 12: digit(0); return;
            } break;
        case 1: case 3: case 4: return;
        case 2:
            pia_write(&pia, a & 3, v); if (pia.changed[1] & 0xF0) { value = pia.output[1] >> 4; chosen = value >> 1; bit = value & 1; }
            if (pia.changed[0] & pia.output[0] & 0x40) address = pia.output[0] & 0x3F;
            if (pia.changed[0] & 0x80 && (pia.output[0] & 0xC0) == 0x40 && keeps) kept[address] = pia.output[1] & 15;
            return;
        case 5: if (store(COILS)) lamps(0x10, latch[COILS]); return;
        case 6: if (store(MOTORS)) lamps(0x18, latch[MOTORS]); return;
        case 7: if (store(METERS)) { lamps(0x50, latch[METERS]); out.meters = latch[METERS]; } return;
        case 8: if (store(LAMPS)) lamps(0, latch[LAMPS]); return;
        case 9: if (store(MORE_LAMPS)) lamps(8, latch[MORE_LAMPS]); return;
        case 10: if (store(STROBES)) { out.lamp[0x58] = latch[STROBES] & 0x80 ? 255 : 0; out.lamp[0x59] = latch[STROBES] & 0x40 ? 255 : 0; } return;
        }
        strange++;
    }
    static uint8_t bus_read(void *m, uint32_t a) { return ((Blackbox *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Blackbox *)m)->write(a, v); }
    static void bus_wait(void *m) { ((Blackbox *)m)->waiting = true; }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    const Game &game; const uint32_t sound_kind; const bool keeps, steppers, two_ways; const uint8_t motor, spare; std::vector<uint8_t> rom; std::array<uint8_t, 0x80> ram{}; std::array<uint8_t, 0x40> kept{}; M6800Registers cpu{}; Pia6821 pia{}; uint32_t interrupts = 0;
    std::array<Reel, 5> reel; std::array<bool, 5> turning{}; std::array<uint8_t, LATCHES> latch{}; uint64_t now = 0; double budget = 0, heard = 0; float level = 0, rest = 0; int nmi = 0, irq = 0, reel_wait = 0, period = 0, half_wave = 0, strange = 0; uint8_t address = 0, chosen = 0, bit = 0, value = 0; bool high = false, waiting = false;
};
}
std::unique_ptr<Machine> make_blackbox(const Game &g) { return std::make_unique<Blackbox>(g); }
