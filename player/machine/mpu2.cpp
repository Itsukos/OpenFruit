/* Barcrest MPU2 (about 1979), the board before MPU3: a 6800 at 1 MHz, four 6821, 128 bytes of memory without a battery, and reels that a motor turns until a latch stops them.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "machine.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/pia6821.h"
}
#include "../../src/cpu/m6800/m6800.h"
namespace {
enum Setting { LAMP_COIL = 0x59, REEL_KIND = 0x65 };                                    // the coil that moves the lamps to their second set, from 1, and whether the reels have stepper motors
constexpr int CLOCK = 1000000, MAINS = 10000, MAINS_HIGH = 9000, REEL_STEP = 6000, SETTLE = 30, FELT = 15000, NONE = 0xFF;

class Mpu2 final : public Machine {
public:
    explicit Mpu2(const Game &g) : game(g), lamp_coil(g.setting(LAMP_COIL, 3)), steppers(g.setting(REEL_KIND) == 1) {
        rom.fill(0xFF); const auto put = [&](size_t file, size_t at) { if (file < g.roms.size()) std::copy_n(g.roms[file].begin(), std::min<size_t>(g.roms[file].size(), 0x800), rom.begin() + (ptrdiff_t)at); };
        if (g.roms.size() == 2) { put(0, 0); put(1, 0x800); put(1, 0x1000); } else { put(2, 0); put(1, 0x800); put(0, 0x1000); }      // the last one also has the vectors
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup(g.reel[i], 4, 8, 7);
        reset();
    }
    void reset() override {
        now = 0; interrupts = 0; for (size_t i = 0; i < 4; i++) { pia_connect(&pia[i], (uint8_t)i, &interrupts); pia_reset(&pia[i]); }
        pia_set_ca1(&pia[METERS], 1); pia_set_cb1(&pia[METERS], 0); pia_set_ca1(&pia[REELS], 0); pia_set_cb1(&pia[REELS], 0);
        coils = 0; moved = false; mains = MAINS; reel_wait = REEL_STEP; settle = 0; finger = 0; felt = false; asked = 0; direction = 1; for (size_t i = 0; i < 3; i++) turning[i] = true;
        out.lamp = {}; out.meters = 0; waiting = false; cpu = {}; m6800_reset(&cpu, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return {}; }
    uint32_t place() const override { return cpu.pc; }
    CoinTimes coin_times() const override { return { 2, 100, 50, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum { COILS, LAMPS, METERS, REELS };                                               // the four 6821
    int interrupt(uint32_t vector) { const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, vector, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME; }
    int instruction() {
        if (mains <= 0) { mains += MAINS; return interrupt(0xFFFC); }
        if (!(cpu.cc & 0x10) && (pia[COILS].interrupt[0] || pia[COILS].interrupt[1] || pia[LAMPS].interrupt[0] || pia[LAMPS].interrupt[1])) return interrupt(0xFFF8);
        return waiting ? 4 : (int)m6800_step(&cpu, M6800_6800, &host, this);
    }
    void devices(int cycles) {
        mains -= cycles; buttons(cycles);
        if (settle > 0 && (settle -= cycles) <= 0) { if (steppers) drive(0, wired[late & 15]); else lamps(0x68, late, 4); }
        if (!steppers && (reel_wait -= cycles) <= 0) {
            reel_wait += REEL_STEP;
            for (size_t i = 0; i < 3; i++) {
                if (!reel[i].present()) continue; const ReelSetup &s = game.reel[i]; if (coils >> (1 + i) & 1) turning[i] = true; if (!turning[i]) continue;
                reel[i].move(direction); out.reel[i] = reel[i].shown(); if (reel[i].at() % std::max(1, s.steps / std::max(1, s.stops)) == 0) turning[i] = false;
            }
        }
        for (int i = 0; i < cycles; i++) if (level += pia[COILS].line[0].c2 ? 1.f : 0.f; (heard += 1) >= CLOCK / (double)SOUND_RATE) { const float v = level / (float)(CLOCK / (double)SOUND_RATE); heard -= CLOCK / (double)SOUND_RATE; level = 0; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 9000, -32767.f, 32767.f)); }
    }
    // Four of the buttons have their own lines and are only felt when current flows through them, for a part of each wave of the mains.
    void buttons(int cycles) {
        const uint8_t down = inputs[2] & 15; const auto set = [this](uint8_t v) { pia_set_ca1(&pia[COILS], v & 1); pia_set_cb1(&pia[COILS], v >> 1 & 1); pia_set_ca1(&pia[LAMPS], v >> 2 & 1); pia_set_cb1(&pia[LAMPS], v >> 3 & 1); };
        if (!down) { if (finger < FELT && (finger += cycles) >= FELT) { finger = FELT; felt = false; set(0); } }
        else if (mains > MAINS - MAINS_HIGH) { if ((finger -= cycles * 3) <= 0) { finger = 0; if (!felt) { felt = true; set(down); } } }
        else finger += cycles;
    }
    uint8_t reel_place() const {
        if (steppers) { uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v |= (uint8_t)(1 << i); return v; }
        if (!asked) return 0; const size_t i = asked - 1u; const ReelSetup &s = game.reel[i]; return (uint8_t)((s.steps - reel[i].at()) % s.steps / std::max(1, s.steps / std::max(1, s.stops)) + 1);
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; Pia6821 *p = nullptr;
        switch (a >> 11 & 15) {
        case 0: return a < 0x80 ? ram[a] : 0;
        case 1: case 5: case 9: return rom[a & 0x7FF]; case 2: case 6: case 14: return rom[0x800 | (a & 0x7FF)]; case 3: case 7: case 15: return rom[0x1000 | (a & 0x7FF)];
        case 4: if (a & 4) { p = &pia[LAMPS]; if (steppers || !(a & 3)) place_now = reel_place(); p->input[0] = (uint8_t)((place_now & 0x1F) | (felt ? 0 : 0x80)); } else { p = &pia[COILS]; p->input[0] = inputs[1]; } return pia_read(p, a & 3);
        case 8: if (a & 8) { p = &pia[REELS]; p->input[0] = inputs[0]; } else { p = &pia[METERS]; p->input[0] = (uint8_t)(inputs[3] << 6); } return pia_read(p, a & 3);
        }
        return 0;
    }
    void lamps(size_t first, uint32_t v, size_t count = 8) { for (size_t i = 0; i < count; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    // Three rows of lamps, and each again in two sets that a relay chooses between.
    void row(size_t first, size_t set, uint32_t v, size_t count) { lamps(first, v, count); lamps(first + set, moved ? 0 : v, count); lamps(first + 2 * set, moved ? v : 0, count); }
    void rows(int which) {
        if (which & 1) row(0, 0x18, pia[LAMPS].output[1], 8);
        if (which & 2) row(8, 0x18, (uint32_t)(pia[COILS].line[0].c2 | pia[COILS].line[1].c2 << 1 | pia[LAMPS].line[0].c2 << 2 | pia[LAMPS].line[1].c2 << 3), 4);
        if (which & 4) row(0x10, 0x18, pia[METERS].output[1], 8);
    }
    void drive(size_t i, uint8_t v) { if (reel[i].drive(v)) out.reel[i] = reel[i].shown(); }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x80) { ram[a] = v; return; }
        const int which = (a & 0xE000) == 0x2000 ? (a & 4 ? LAMPS : COILS) : (a & 0xE000) == 0x4000 ? (a & 8 ? REELS : METERS) : -1; if (which < 0) return;
        Pia6821 &p = pia[(size_t)which]; pia_write(&p, a & 3, v); const bool lines = p.c2_changed[0] || p.c2_changed[1];
        switch (which) {
        case COILS:
            if (p.changed[1]) {
                const uint16_t before = coils; coils = p.output[1] & 0x80 ? (uint16_t)((p.output[1] & 0x7F) << 7) : p.output[1] & 0x7F; const uint16_t on = coils & ~before; if (on & 1) direction = -1; else if (on & 0x20) direction = 1;
                lamps(0x48, coils, 16); out.meters = coils; if (lamp_coil && (coils ^ before) >> (lamp_coil - 1) & 1) { moved = coils >> (lamp_coil - 1) & 1; rows(7); }
            }
            if (lines) rows(2); return;
        case LAMPS: if (p.changed[0] & 0x60) asked = p.output[0] >> 5 & 3; if (p.changed[1]) rows(1); if (lines) rows(2); return;
        case METERS: if (p.changed[0]) lamps(0x58, p.output[0]); if (p.changed[1]) rows(4); break;
        case REELS: if (p.changed[1]) { if (steppers) { drive(1, wired[p.output[1] & 15]); drive(2, wired[p.output[1] >> 4]); } else lamps(0x60, p.output[1]); } break;
        }
        if (lines) { late = (uint8_t)(pia[METERS].line[0].c2 | pia[METERS].line[1].c2 << 1 | pia[REELS].line[0].c2 << 2 | pia[REELS].line[1].c2 << 3); settle = SETTLE; }
    }
    static constexpr uint8_t wired[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 };
    static uint8_t bus_read(void *m, uint32_t a) { return ((Mpu2 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Mpu2 *)m)->write(a, v); }
    static void bus_wait(void *m) { ((Mpu2 *)m)->waiting = true; }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    const Game &game; const uint32_t lamp_coil; const bool steppers; std::array<uint8_t, 0x1800> rom; std::array<uint8_t, 0x80> ram{}; M6800Registers cpu{}; std::array<Pia6821, 4> pia{}; uint32_t interrupts = 0; std::array<Reel, 3> reel; std::array<bool, 3> turning{};
    uint64_t now = 0; double budget = 0, heard = 0; float level = 0, rest = 0; int mains = 0, reel_wait = 0, settle = 0, finger = 0, direction = 1; uint16_t coils = 0; uint8_t asked = 0, late = 0, place_now = 0; bool moved = false, felt = false, waiting = false;
};
}
std::unique_ptr<Machine> make_mpu2(const Game &g) { return std::make_unique<Mpu2>(g); }
