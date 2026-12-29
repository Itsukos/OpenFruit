/* Barcrest MPU3 (1981): a 6808 at 1 MHz, four 6821, a 6840 that also makes the tones, and rows of lamps, digits and switches that take turns.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "machine.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/pia6821.h"
#include "../../src/chips/ptm6840.h"
}
#include "../../src/cpu/m6800/m6800.h"
namespace {
enum Setting { METER_SENSE = 0x10, CHECK_ADDRESS = 0x12, SENSED_METERS, SEGMENTS = 0x21 };                                    // where a program finds the protection, and what the lines for the segments of digits are used for
enum { SEGMENTS_USUAL, SEGMENTS_ARE_METERS, SEGMENTS_OTHER_ORDER };
constexpr int CLOCK = 1000000, STROBE_TIME = 8000, MAINS_HIGH = 1800, MAINS_LOW = 8200, TICK_HIGH = 1280, TICK_LOW = 540;
template <int N> constexpr uint8_t reorder(uint8_t v, const uint8_t (&to)[N]) { uint8_t r = 0; for (int i = 0; i < N; i++) if (v >> i & 1) r |= to[i]; return r; }

class Mpu3 final : public Machine {
public:
    explicit Mpu3(const Game &g) : game(g), check((uint16_t)g.setting(CHECK_ADDRESS)), segments(g.setting(SEGMENTS)), sense(g.setting(METER_SENSE, 0x1300)) {
        for (const auto &r : g.roms) rom.insert(rom.begin(), r.begin(), r.end());       // the first file is the end of the memory
        if (rom.size() < 0x10000) rom.insert(rom.begin(), 0x10000 - rom.size(), 0xFF);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        static constexpr int tabs[5][2] = { { 4, 8 }, { 4, 6 }, { 6, 8 }, { 8, 10 }, { 10, 12 } };
        for (size_t i = 0; i < reel.size(); i++) { const int t = g.reel[i].tab; reel[i].setup(g.reel[i], tabs[t >= 0 && t < 5 ? t : 0][0], tabs[t >= 0 && t < 5 ? t : 0][1], 7); }
        reset();
    }
    void reset() override {
        now = 0; interrupts = 0; ptm_reset(&timer, 1720000); for (size_t i = 0; i < 4; i++) { pia_connect(&pia[i], (uint8_t)i, &interrupts); pia_reset(&pia[i]); }
        strobe = 0; strobe_left = 0; mains = tick = false; mains_left = 3000; tick_left = 600; count = 0; lines = 0; display.reset_line(false); display.reset_line(true); waiting = false; cpu = {}; m6800_reset(&cpu, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    void turn(Switch which, bool on) override {
        static constexpr int tags[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 8, 0xFF, 20, 0xFF }; const uint32_t n = game.setting(tags[which], 0xFF); press(n == 0xFF ? usual[which] : (int)n, on);
    }
    CoinTimes coin_times() const override { return { 0, 100, 50, 0 }; }
    bool coin_input(int input) const override { return input >> 2 == 6 || input >> 2 == 10; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return true; }
private:
    enum { TRIACS, ROWS, REELS, DISPLAY };                                              // IC3 to IC6
    int instruction() {
        if (!(cpu.cc & 0x10) && (timer.status & 0x80 || pia[ROWS].interrupt[0] || pia[TRIACS].interrupt[1] || pia[DISPLAY].interrupts)) {
            const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, 0xFFF8, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME;
        }
        return waiting ? 4 : (int)m6800_step(&cpu, M6800_6800, &host, this);
    }
    void devices(int cycles) {
        if (strobe_left > 0 && (strobe_left -= cycles) <= 0) row_write();                // the board turns everything off after a while
        if ((mains_left -= cycles) <= 0) { mains = !mains; if (!mains) ptm_clock(&timer, 0); pia_set_cb1(&pia[TRIACS], mains); mains_left += mains ? MAINS_HIGH : MAINS_LOW; }
        if ((tick_left -= cycles) <= 0) { tick = !tick; if (!tick) ptm_clock(&timer, 1); pia_set_ca1(&pia[ROWS], tick); tick_left += tick ? TICK_HIGH : TICK_LOW; }
        for (int i = 0; i < cycles; i++) {
            ptm_step(&timer); if ((timer.pins != 0) != (pia[TRIACS].line[1].c2 != 0)) level += 1;
            if ((heard += 1) >= CLOCK / (double)SOUND_RATE) { const float v = level / (float)heard; heard = 0; level = 0; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 9000, -32767.f, 32767.f)); }
        }
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; Pia6821 *p = nullptr;
        switch (a >> 11) {
        case 0: case 16: return ram[a & 0x7FF];
        case 17: return ptm_read(&timer, a >> 2 & 7);                                    // the program sees every fourth address
        case 6: case 24: return program(a == check ? cpu.x + 1 : a);                     // the protection. Programs compare its answer with a table that X points into
        case 18: p = &pia[TRIACS]; p->input[0] = (uint8_t)(switches() | mains << 1); break;
        case 19: p = &pia[ROWS]; p->input[0] = strobe_left > 0 ? 0x80 : 0; break;
        case 20: p = &pia[REELS]; p->input[1] = 0; if (p->output[1] & 0x80) for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) p->input[1] |= 1 << i; break;
        case 21: p = &pia[DISPLAY]; p->input[0] = inputs[4]; p->input[1] = inputs[5] | lines; break;
        default: return program(a);
        }
        return pia_read(p, a & 3);
    }
    uint8_t program(uint32_t a) const { return rom[0x8000 | (a & 0x7FFF)]; }
    uint8_t switches() const {
        static constexpr uint8_t order[6] = { 0x80, 0x40, 0x20, 0x10, 8, 4 }; if (strobe < 4) return (uint8_t)(inputs[(size_t)strobe] << 2);
        const uint8_t v = game.switches[(size_t)(strobe >> 1 & 1)]; return strobe & 1 ? (uint8_t)((v & 0x80) >> 1 | (v & 0x40) << 1) : reorder(v & 0x3F, order);
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF;
        switch (a >> 11) {
        case 0: case 16: ram[a & 0x7FF] = v; return;
        case 17: ptm_write(&timer, a >> 2 & 7, v); return;
        case 18: { Pia6821 &p = pia[TRIACS]; pia_write(&p, a & 3, v); if (p.changed[1]) triacs(); if (p.c2_changed[0]) select(1, p.line[0].c2); return; }
        case 19: {
            Pia6821 &p = pia[ROWS]; pia_write(&p, a & 3, v); if (p.written[0] || p.written[1]) row_write(); if (p.c2_changed[0]) select(2, p.line[0].c2); if (p.c2_changed[1]) triacs();
            if (segments == SEGMENTS_ARE_METERS && p.changed[0]) {
                const uint8_t m = ~p.output[0]; out.meters = m & 0x40 ? 0 : m & 0x3F; for (size_t i = 0; i < 6; i++) out.lamp[0x50 + i] = out.meters >> i & 1 ? 255 : 0;
                if (sense != 0xFFFFFFFF) press((int)(sense >> 8 & 0x7F), out.meters & game.setting(SENSED_METERS, 0x3F));      // the program checks that a meter takes current
            }
            return;
        }
        case 20: {
            Pia6821 &p = pia[REELS]; pia_write(&p, a & 3, v); static constexpr uint8_t coils[4] = { 3, 9, 6, 12 };
            if (p.changed[0]) for (size_t i = 0; i < 4; i++) if (reel[i].drive(coils[p.output[0] >> i * 2 & 3])) out.reel[i] = reel[i].shown();
            if (p.c2_changed[0]) select(4, p.line[0].c2); if (p.c2_changed[1]) triacs(); return;
        }
        case 21: {
            Pia6821 &p = pia[DISPLAY]; pia_write(&p, a & 3, v);
            if (p.changed[0]) { const uint8_t o = p.output[0]; display.reset_line(o & 8); display.clock(o & 0x10, o & 0x20); out.letters[0] = display.shown; }
            if (p.c2_written[1]) { if (p.line[1].c2) lines &= 0x7F; else lines |= 0x80; }
            if (p.changed[1]) {
                for (size_t i = 0; i < 8; i++) out.lamp[0x58 + i] = p.output[1] >> i & 1 ? 0 : 255;
                const uint8_t rose = p.changed[1] & p.output[1]; if (rose & 0x20) { count >>= 1; lines = (uint8_t)((lines & 0x80) | (count & 1) << 6); } if (rose & 0x10) { count = 0x50; lines &= 0x80; }
            }
            return;
        }
        }
    }
    // One of eight rows of lamps, digits and switches.
    void select(int bit, bool high) {
        if (high) strobe |= bit; else strobe &= ~bit; if (bit == 1 && high) strobe_left = STROBE_TIME;
        lamp_row.select(strobe, now, out.lamp.data()); digit_row.select(strobe, now, out.digit.data(), out.digit_light.data());
    }
    void row_write() {
        static constexpr uint8_t usual[7] = { 4, 2, 1, 8, 0x40, 0x20, 0x10 }, other[7] = { 4, 1, 0x20, 8, 2, 0x10, 0x40 }; const Pia6821 &p = pia[ROWS]; const bool on = strobe_left > 0;
        if (p.written[0] || !on) if (segments != SEGMENTS_ARE_METERS) digit_row.write(strobe, !on ? 0 : reorder(p.output[0], segments == SEGMENTS_OTHER_ORDER ? other : usual), now, out.digit.data(), out.digit_light.data());
        if (p.written[1] || !on) lamp_row.write(strobe, on ? p.output[1] : 0, now, out.lamp.data());
    }
    void triacs() { const unsigned v = pia[TRIACS].output[1] | (pia[ROWS].line[1].c2 ? 0x100u : 0) | (pia[REELS].line[1].c2 ? 0x200u : 0); for (size_t i = 0; i < 10; i++) out.lamp[0x40 + i] = v >> i & 1 ? 255 : 0; }

    static uint8_t bus_read(void *m, uint32_t a) { return ((Mpu3 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Mpu3 *)m)->write(a, v); }
    static void bus_wait(void *m) { ((Mpu3 *)m)->waiting = true; }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    const Game &game; const uint16_t check; const uint32_t segments, sense; std::vector<uint8_t> rom; std::array<uint8_t, 0x800> ram{}; M6800Registers cpu{}; std::array<Pia6821, 4> pia{}; Ptm6840 timer{}; uint32_t interrupts = 0;
    std::array<Reel, 4> reel; LetterDisplay display; LampRow lamp_row; DigitRow digit_row; uint64_t now = 0; double budget = 0, heard = 0; int strobe = 0, strobe_left = 0, mains_left = 0, tick_left = 0; float level = 0, rest = 0; uint8_t count = 0, lines = 0; bool mains = false, tick = false, waiting = false;
};
}
std::unique_ptr<Machine> make_mpu3(const Game &g) { return std::make_unique<Mpu3>(g); }
