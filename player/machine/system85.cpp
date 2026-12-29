/* Bell-Fruit System 85 (1985), the board before the Scorpion 1: a 6809 at 1 MHz, an 8279 for lamps and switches, a 6850 and an AY-3-8910.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../../src/cpu/m6809/m6809.h"
#include "../sound/chips.h"
#include "acia6850.h"
#include "bd1.h"
#include "dataport.h"
#include "i8279.h"
#include "machine.h"
#include "scorpionrom.h"
#include <algorithm>
namespace {
enum Setting { ANSWERS_AT_6000 = 0x9F };
constexpr int CLOCK = 1000000, TICK = 1024, NONE = 0xFF;

class System85 final : public Machine {
public:
    explicit System85(const Game &g) : game(g), rom(scorpion_rom(g, true)) {
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 6);
        turn(BACK_DOOR, false); turn(CASH_DOOR, false); reset();
    }
    void reset() override {
        now = 0; pending = fast = false; elapsed = 0; meters = display_port = 0; keys.reset(); serial.reset(); port.reset(); tones.reset(); newer.reset(); display = {}; dim = {}; out.lamp = {}; out.meters = 0;
        cpu = {}; state = 0; cpu.cc = 0x50; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    bool coin_input(int input) const override { return input == 3; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 0, 100, 50, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x1D, 0x1E, 0x1C, NONE }; uint32_t n = game.setting(settings[which], NONE); if (n == NONE) n = (uint32_t)usual[which]; if (n != NONE) press((int)n, on != (which == BACK_DOOR || which == CASH_DOOR));
    }
private:
    int instruction() {
        if (fast && !(cpu.cc & 0x40)) { fast = false; if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_FIRQ, &host, this)) return (int)t; }
        if (pending || serial.interrupt()) { if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this)) return (int)t; state &= ~M6809_SYNCING; }
        if (state & (M6809_WAITING | M6809_SYNCING)) return 4;
        return (int)m6809_step(&cpu, &state, &host, this);
    }
    void devices(int cycles) {
        if ((elapsed += cycles) >= TICK) { elapsed -= TICK; pending = true; }
        newer.run(cycles); if (newer.changed) { newer.changed = false; out.letters[0] = newer.shown; }
        serial.run(cycles, [this](uint8_t v) { if (game.data_port) port.receive(v, (int64_t)now, CLOCK); }); if (port.answers((int64_t)now)) serial.receive(DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    uint8_t switches(int row) const {
        if (row == 5) { uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v |= (uint8_t)(1 << i); return v; }
        return (uint8_t)~(row < 5 ? inputs[(size_t)row] : game.switches[(size_t)(7 - row)]);
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < 0x2000) return ram[a]; if (a == 0x6000 && game.setting(ANSWERS_AT_6000)) return 0x5A; if (a >= 0x4000) return rom[a];
        switch (a) {
        case 0x2600: return meters; case 0x2E00: return pending ? 1 : serial.interrupt() ? 2 : 0; case 0x3402: return serial.status(); case 0x3403: return serial.read();
        case 0x2A00: case 0x2A01: return keys.read((int)a, [this](int row) { return switches(row); });
        }
        strange++; return 0;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x2000) { ram[a] = v; return; } if (a >= 0x8000) { pending = false; return; }
        switch (a) {
        case 0x2000: drive(2, v); return; case 0x2200: drive(0, v); return; case 0x3404: drive(4, v); return;
        case 0x2400:                                                                  
            if ((display_port ^ v) & 0xA0) { newer.reset_line(v & 0x20); newer.clock(!(v & 0x80), !(v & 0x40)); display.reset_line(v & 0x20); display.clock(!(v & 0x80), !(v & 0x40)); out.letters[1] = display.shown; }
            for (size_t i = 0; i < 5; i++) out.lamp[0x100 + i] = v >> i & 1 ? 255 : 0; display_port = v; return;
        case 0x2600: if (v) fast = true; meters = out.meters = v; return;
        case 0x2800: return;                                                            // pushes coins out of the slides that the sound chip's port chooses
        case 0x2A00: case 0x2A01: if (const int n = keys.write((int)a, v); n == 16) { for (size_t i = 0; i < 16; i++) dim.write(i * 8, 0, out.lamp.data()); } else if (n >= 0) dim.write((size_t)n * 8, v, out.lamp.data()); return;
        case 0x3000: tones.write(v); return; case 0x3200: tones.select(v & 15); return;
        case 0x3402: serial.set(v); return; case 0x3403: serial.write(v); return;
        }
        strange++;
    }
    void drive(size_t first, uint8_t v) { if (reel[first].drive_bfm(v >> 4)) out.reel[first] = reel[first].shown(); if (reel[first + 1].drive_bfm(v & 15)) out.reel[first + 1] = reel[first + 1].shown(); }
    static uint8_t bus_read(void *m, uint32_t a) { return ((System85 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((System85 *)m)->write(a, v); }
    static constexpr M6809Host host = { bus_read, bus_write };

    const Game &game; std::vector<uint8_t> rom; std::array<uint8_t, 0x2000> ram{}; M6809Registers cpu{}; uint8_t state = 0; std::array<Reel, 6> reel; Bd1 newer{ 10000 }; LetterDisplay display; I8279 keys; Acia6850 serial{ 3 }; DataPort port; Ay8910 tones{ CLOCK }; DimLamps<128> dim;
    uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; int elapsed = 0, strange = 0; uint8_t meters = 0, display_port = 0; bool pending = false, fast = false;
};
}
std::unique_ptr<Machine> make_system85(const Game &g) { return std::make_unique<System85>(g); }
