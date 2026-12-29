/* The board of Maygay's first machines (about 1984), MMM: a Z80 at 2.5 MHz with a CTC, an AY-3-8910 and 256 bytes of memory.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "machine.h"
#include "soundports.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/z80_family.h"
}
#include "../../src/cpu/z80/z80.h"
namespace {
constexpr int CLOCK = 2500000, NONE = 0xFF;

class Mmm final : public Machine {
public:
    explicit Mmm(const Game &g) : game(g) {
        size_t total = 0; for (const auto &r : g.roms) { std::copy_n(r.begin(), std::min(r.size(), rom.size() - total), rom.begin() + (ptrdiff_t)total); total = std::min(total + r.size(), rom.size()); }
        ram_at = (uint32_t)std::min(g.roms.empty() ? 0x4000 : total / g.roms.size() * 4, rom.size() - ram.size());       // the board has room for four program chips
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 8);
        reset();
    }
    void reset() override {
        z80ctc_reset(&timer); tones.reset(); io = {}; port.reset(); row = writes = 0; coils = 0; bits = character = 0; cpu = {}; hidden = {}; cpu.sp = cpu.af = 0xFFFF; dim = {}; out.lamp = {}; out.meters = 0;
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }                  // coins are inputs like any other
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    int instruction() {
        if (cpu.iff1 && !hidden.after_ei && z80ctc_interrupt_wanted(&timer)) if (const uint32_t t = z80_interrupt(&cpu, &hidden, z80ctc_acknowledge(&timer), &host, this)) return (int)t;
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        z80ctc_run(&timer, cycles);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    // Two sensors for each reel read a strip with a different pattern for every symbol.
    uint8_t sensors() const {
        static constexpr uint8_t strip[24] = { 0, 3, 1, 3, 1, 3, 0, 3, 1, 3, 2, 3, 0, 3, 2, 3, 1, 3, 0, 3, 2, 3, 2, 3 };
        uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present()) v |= (uint8_t)(strip[(size_t)reel[i].at() / 4 % 24] << (2 * i)); return v;
    }
    uint8_t in(uint32_t p) {
        switch (p & 15) {
        case 5: return tones.read(); case 6: return (uint8_t)z80ctc_read(&timer, p >> 4 & 3); case 7: return row ? inputs[row - 1] : 0xFF;
        case 8: return sensors(); case 12: return 2; case 14: return 0;
        }
        strange++; return 0;
    }
    void write_port(uint32_t p, uint8_t v) {
        switch (p & 15) {
        case 0: row = 0; if (v) { for (size_t i = 0; i < 8; i++) if (v == 1u << i) row = i + 1; writes = 2; } return;
        case 1: if (writes) { writes--; if (row) dim.write((row - 1) * 8, v, out.lamp.data()); } return;
        case 2: if (writes) { writes--; if (row) { out.digit[row - 1] = v; out.digit_light[row - 1] = 255; } } return;
        case 3: tones.select(v & 15); io.chosen = v & 15; return;
        case 4: tones.write(v); if (io.write(v) & 1) out.meters = io.lines[0] | (uint32_t)coils << 8; return;
        case 6: z80ctc_write(&timer, p >> 4 & 3, v); return;
        case 9: case 10: if (v) { const size_t first = p & 2; if (reel[first].drive_bfm(v & 15)) out.reel[first] = reel[first].shown(); if (reel[first + 1].drive_bfm(v >> 4)) out.reel[first + 1] = reel[first + 1].shown(); } return;
        case 11: coils = v & 0x1F; out.meters = io.lines[0] | (uint32_t)coils << 8; return;            // 0x40 locks the coin slot
        case 13: serial(!(v & 1)); return;
        }
        strange++;
    }
    // The program makes the characters for the data port itself, one bit with each write.
    void serial(bool level) {
        if (!bits) { if (!level) bits = 10; }
        else { if (bits == 1) { if (level && game.data_port) port.receive(character, (int64_t)now, CLOCK); } else if (bits != 2) character = (uint8_t)(character >> 1 | (level ? 0x80 : 0)); bits--; }
    }
    static uint8_t bus_read(void *m, uint32_t a) { const Mmm &p = *(Mmm *)m; a &= 0xFFFF; return a - p.ram_at < 0x100 ? p.ram[a - p.ram_at] : p.rom[a]; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { Mmm &p = *(Mmm *)m; a &= 0xFFFF; if (a - p.ram_at < 0x100) p.ram[a - p.ram_at] = v; else p.strange++; }
    static uint8_t bus_in(void *m, uint32_t p) { return ((Mmm *)m)->in(p); }
    static void bus_out(void *m, uint32_t p, uint8_t v) { ((Mmm *)m)->write_port(p, v); }
    static void bus_reti(void *m) { z80ctc_return(&((Mmm *)m)->timer); }
    static void bus_retn(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, bus_reti, bus_retn };
    const Game &game; std::array<uint8_t, 0x10000> rom{}; std::array<uint8_t, 0x100> ram{}; uint32_t ram_at = 0; Z80Registers cpu{}; Z80Hidden hidden{}; Z80Ctc timer{}; std::array<Reel, 4> reel; SoundPorts io; Ay8910 tones{ 1789777 }; DataPort port; DimLamps<64> dim;
    uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; size_t row = 0; int writes = 0, bits = 0, strange = 0; uint8_t coils = 0, character = 0;
};
}
std::unique_ptr<Machine> make_mmm(const Game &g) { return std::make_unique<Mmm>(g); }
