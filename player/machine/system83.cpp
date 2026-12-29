/* Bell-Fruit System 83 (1983), two boards before the Scorpion 1: a 6808 at 1 MHz, a 6840, a 6850, an AY-3-8910 and rows of latches that are written one bit at a time.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "acia6850.h"
#include "dataport.h"
#include "machine.h"
#include "scorpionrom.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/ptm6840.h"
}
#include "../../src/cpu/m6800/m6800.h"
namespace {
constexpr int CLOCK = 1000000, TICK = 10000, LETTERS_BUSY = 150, NONE = 0xFF;
constexpr RomLines LINES{ { 0x200, 0x400, 0x20, 1, 2, 0x80, 0x10, 0x100, 0x800, 8, 0x40, 0x1000, 4, 0x2000, 0x4000, 0x8000 }, { 0x80, 4, 0x40, 0x10, 8, 1, 0x20, 2 } };

class System83 final : public Machine {
public:
    explicit System83(const Game &g) : game(g), rom(scorpion_rom(g, true, LINES)) {
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 7);
        turn(BACK_DOOR, false); reset();
    }
    void reset() override {
        now = 0; ptm_reset(&timer, 1720000); serial.reset(); port.reset(); tones.reset(); display.reset_line(false); display.reset_line(true); ay = latch = flags = coils = extra = 0; lamps_low = {}; pairs = {}; letters_busy = elapsed = 0; waiting = false;
        out.lamp = {}; out.meters = 0; cpu = {}; m6800_reset(&cpu, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    bool coin_input(int input) const override { return input >= 0x1B && input <= 0x1E; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 3, 100, 50, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0xD, NONE, 0x1F, NONE }; int n = (int)game.setting(settings[which], NONE); if (n == NONE) n = usual[which]; if (n != NONE) press(n, on != (which == BACK_DOOR || which == CASH_DOOR));
    }
private:
    int interrupt(uint32_t vector) { const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, vector, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME; }
    int instruction() {
        if (elapsed >= TICK) { elapsed -= TICK; return interrupt(0xFFFC); }
        if (timer.status & 0x80 && !(cpu.cc & 0x10)) return interrupt(0xFFF8);
        return waiting ? 4 : (int)m6800_step(&cpu, M6800_6800, &host, this);
    }
    void devices(int cycles) {
        elapsed += cycles; if (letters_busy > 0) letters_busy -= cycles;
        for (int i = 0; i < cycles; i++) {
            ptm_step(&timer); level += (timer.timer[0].pin || timer.timer[2].pin) ? 1.f : 0.f;
            if (timer.timer[1].pin_fell) { timer.timer[1].pin_fell = 0; serial.run(1, [this](uint8_t v) { if (game.data_port) port.receive(v, (int64_t)now, CLOCK); }); }
            if ((heard += 1) >= CLOCK / (double)SOUND_RATE) { const float v = level / (float)counted_time() * 0.4f + tones.next(1.0 / SOUND_RATE); heard -= CLOCK / (double)SOUND_RATE; level = 0; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
        }
        if (port.answers((int64_t)now)) serial.receive(DataPort::ACKNOWLEDGE);
    }
    static constexpr double counted_time() { return CLOCK / (double)SOUND_RATE; }
    static uint8_t turned(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) if (v >> i & 1) r |= (uint8_t)(0x80 >> i); return r; }
    uint8_t sensors() const { uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v |= (uint8_t)(1 << i); return v; }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a >= 0x4000) return rom[a]; if (a < 0x800) return ram[a];
        const auto line = [a](unsigned v) { return (uint8_t)(v << (~a & 7) & 0x80); };                    // one switch at a time
        switch (a >> 10) {
        case 2:
            switch (a >> 6 & 15) {
            case 11: return ptm_read(&timer, a & 7);
            case 12: return ay < 14 ? tones.read() : (uint8_t)~turned(game.switches[ay - 14u]);
            case 13: return a & 1 ? serial.read() : serial.status();
            case 14: return 0;
            case 15: return line((inputs[0] & 0xF7u) | (flags & 8 ? 0 : 0x40u) | (sensors() >> 3 & 1u) | (letters_busy > 0 ? 0 : 8u));
            } break;
        case 3: case 4: case 5: return line(inputs[(a >> 10) - 2]);
        case 6: return line((unsigned)(sensors() & 7) << 4 | inputs[4]);
        }
        strange++; return 0;
    }
    // The value of the latch chooses a bit of the addressed one, and whether it goes on: twice, for the two halves of the lamps.
    uint8_t with_bit(uint8_t v) const { const int bit = 1 << (latch >> 1 & 7); return (uint8_t)(latch & 1 ? v | bit : v & ~bit); }
    uint8_t with_other_bit(uint8_t v) const { const int bit = 1 << (latch >> 5); return (uint8_t)(latch & 0x10 ? v | bit : v & ~bit); }
    void lamps(size_t first, uint32_t v, size_t count = 8) { for (size_t i = 0; i < count; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void digits(size_t first) {
        static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7C, 7, 0x7F, 0x67 };
        for (size_t i = 0; i < 2; i++) { out.digit[first + i] = shapes[latch >> 4 * i & 15]; out.digit_light[first + i] = 255; }
    }
    void drive(size_t first) { if (reel[first].drive_bfm(latch & 15)) out.reel[first] = reel[first].shown(); if (reel[first + 1].drive_bfm(latch >> 4)) out.reel[first + 1] = reel[first + 1].shown(); }
    void pair(size_t n) { auto &p = pairs[n]; p[0] = with_bit(p[0]); p[1] = with_other_bit(p[1]); lamps(0x28 + 16 * n, p[0] | (uint32_t)p[1] << 8, 16); }
    void pay() { lamps(0x80, (uint32_t)(flags >> 6 | coils << 2), 10); }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x800) { ram[a] = v; return; } const uint32_t group = a >> 10;
        switch (a >= 0x4000 ? 16 : group) {
        case 2:
            switch (a >> 6 & 15) {
            case 0: digits(8); letters_busy = LETTERS_BUSY; display.byte(latch); out.letters[0] = display.shown; return;
            case 1: digits(6); return; case 2: drive(2); return; case 3: drive(0); return; case 4: digits(4); return; case 5: digits(2); return; case 6: digits(0); return;
            case 7: digits(12); pair(0); return; case 8: digits(10); pair(1); return; case 9: pair(2); return; case 10: pair(3); return;
            case 11: ptm_write(&timer, a & 7, v); return;
            case 12: if (a & 2) { ay = v & 15; tones.select(ay); } else tones.write(v); return;
            case 13: if (a & 1) serial.write(v); else serial.set(v); return;
            case 14: latch = v; return;
            } return;
        case 7: coils = with_bit(coils); pay(); return;
        case 8: flags = with_bit(flags); lamps(0x68, flags >> 1 & 3, 2); pay(); return;
        case 9: extra = with_bit(extra); lamps(0x78, extra); return;
        case 10: { const uint32_t bit = 4u << (latch >> 1 & 7) & 0xFF; out.meters = (out.meters & ~bit) | (latch & 1 ? bit : 0); return; }
        case 11: lamps_low[4] = with_bit(lamps_low[4]); out.meters = (out.meters & 0xFC) | lamps_low[4] >> 6; lamps(0x20, lamps_low[4] & 0x3F); return;
        case 12: case 13: case 14: case 15: { const size_t n = 15 - group; lamps_low[n] = with_bit(lamps_low[n]); lamps(8 * n, lamps_low[n]); return; }
        }
        strange++;
    }
    static uint8_t bus_read(void *m, uint32_t a) { return ((System83 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((System83 *)m)->write(a, v); }
    static void bus_wait(void *m) { ((System83 *)m)->waiting = true; }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    const Game &game; const std::vector<uint8_t> rom; std::array<uint8_t, 0x800> ram{}; M6800Registers cpu{}; Ptm6840 timer{}; Acia6850 serial{ 1 }; DataPort port; Ay8910 tones{ CLOCK }; std::array<Reel, 4> reel; LetterDisplay display;
    std::array<uint8_t, 5> lamps_low{}; std::array<std::array<uint8_t, 2>, 4> pairs{}; uint64_t now = 0; double budget = 0, heard = 0; float level = 0, rest = 0; int elapsed = 0, letters_busy = 0, strange = 0; uint8_t ay = 0, latch = 0, flags = 0, coils = 0, extra = 0; bool waiting = false;
};
}
std::unique_ptr<Machine> make_system83(const Game &g) { return std::make_unique<System83>(g); }
