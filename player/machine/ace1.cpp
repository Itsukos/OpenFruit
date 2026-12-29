/* Ace Coin Equipment's System 1: a Z80 at 4 MHz, three 8255s, which have all the lines of the machine, and an AY-3-8910.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../../src/cpu/z80/z80.h"
#include "../sound/chips.h"
#include "bd1.h"
#include "dataport.h"
#include "machine.h"
#include "port8255.h"
namespace {
enum Setting { REEL_WIRING = 0x37, HALF_STEPS = 0x83 };
enum Wiring { STEP_AND_DIRECTION, COILS, TWO_BANKS };                                   // how the reels are connected
constexpr int CLOCK = 4000000, REELS = 8, WATCHDOG = 0xC00, ALARM = 80000, NONE = 0xFF;

class Ace1 final : public Machine {
public:
    explicit Ace1(const Game &g) : game(g), wiring((int)g.setting(REEL_WIRING)), step_size(2 - std::min(1, (int)g.setting(HALF_STEPS))) {
        for (const auto &f : g.roms) rom.insert(rom.end(), f.begin(), f.end());
        rom.resize(0x8000, 0xFF); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], 0);
        for (const Item &i : g.layout.items) if (i.kind == Kind::bfm_letters) newer_display = true;
        reset();
    }
    void reset() override {
        now = 0; cpu = {}; cpu.sp = 0xF000; hidden = {}; for (Port8255 &p : ports) p.reset(); port.reset(); tones.reset(); chosen = 0; lamps = {}; out.lamp = {}; out.digit = {}; out.meters = 0;
        row = digit_kept = lamps_kept = character = 0; has_digit = has_lamps = blank = stuck = alarm = false; line = true; watchdog = alarm_time = bits_seen = bit_time = 0;
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = std::max(1, instruction()); budget -= cycles; now += (uint64_t)cycles; devices(cycles); }
        for (size_t i = 0x50; i < 0x68; i++) out.lamp[i] = lamps[i].shown(now);
        out.letters[0] = newer_display ? newer.shown : display.shown;
    }
    bool coin_input(int input) const override { return input < 5; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    void turn(Switch which, bool on) override { static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const uint32_t n = game.setting(settings[which], NONE); n != NONE) press((int)n, on); }
private:
    enum { ROWS, REEL_PORT, SWITCHES };
    int instruction() {
        if (stuck) { stuck = false; return (int)z80_interrupt(&cpu, &hidden, Z80_NMI, &host, this); }
        if (alarm && cpu.iff1 && !hidden.after_ei) { alarm = false; if (const uint32_t t = z80_interrupt(&cpu, &hidden, 0xFF, &host, this)) return (int)t; }
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        if ((watchdog += cycles) >= WATCHDOG) { watchdog -= WATCHDOG; stuck = true; }
        if ((alarm_time += cycles) >= ALARM) { alarm_time -= ALARM; alarm = true; }
        newer.run(cycles); if (bit_time && (bit_time -= cycles) <= 0) next_bit();
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = tones.next(1.0 / SOUND_RATE); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    // The data port has one line. The program sends the bits itself, at 1200 a second.
    void data_line(bool v) { if (line && !v && !bit_time) { bits_seen = 0; bit_time = CLOCK / 1200 / 2; } line = v; }
    void next_bit() {
        if (!bits_seen && line) { bit_time = 0; return; }
        if (bits_seen > 8) { bit_time = 0; port.receive(character, (int64_t)now, CLOCK); return; }
        if (bits_seen) character = (uint8_t)(character >> 1 | line << 7); bits_seen++; bit_time += CLOCK / 1200;
    }
    bool at_tab(const Reel &r) const { return r.present() && (r.flips() ? r.at() == 2 : r.at() == 0); }
    uint8_t sensors() const { uint8_t v = 0; for (size_t i = 0; i < REELS; i++) v |= (uint8_t)((wiring == COILS ? reel[i].present() && reel[i].tab() : at_tab(reel[i])) << i); return v; }
    uint8_t switches() {
        Port8255 &p = ports[SWITCHES]; p.in[0] = (uint8_t)~(inputs[0] ^ 0x80); p.in[1] = row > 0 && row < 7 ? (uint8_t)~inputs[(size_t)row] : 0xFF;
        const uint8_t s = sensors(); if (reel[3].present() && reel[3].flips()) p.in[1] = (uint8_t)((p.in[1] & 0x7F) | (~s & 8) << 4);
        if (wiring == COILS) p.in[2] = (uint8_t)(ports[REEL_PORT].lines[1] & 0x40 ? s >> 3 : s);
        else { const size_t bank = second_bank() ? 4 : 0; uint8_t v = (uint8_t)((s >> bank & 15) << 4); for (size_t i = 0; i < 4; i++) v |= (uint8_t)((reel[bank + i].at() % 10 == 0) << i); p.in[2] = v; }
        return 0;
    }
    bool second_bank() const { return wiring == TWO_BANKS && ports[REEL_PORT].lines[0] & 0x20; }
    void lamp_set(size_t n, bool v) { lamps[n].set(v, now); }
    void four_lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 4; i++) lamp_set(first + i, v >> i & 1); }
    void reel_port(int r, uint8_t v) {
        Port8255 &p = ports[REEL_PORT]; p.write(r, v); const uint8_t a = p.lines[0], b = p.lines[1], c = p.lines[2], pulses = p.changed[2] & c;
        if (p.changed[0]) for (size_t i = 0; i < 8; i++) lamp_set(0x60 + i, a >> i & 1);
        if (p.changed[1] & 0x22) { display.reset_line(!(b & 0x20)); display.clock(!(b & 2), !(b & 8)); newer.reset_line(b & 0x20); newer.clock(!(b & 2), !(b & 8)); }
        if (p.changed[1] & 0xF5) out.meters = (uint32_t)((b & 5) | (b & 0x10) >> 3 | (b & 0xE0) >> 2);
        if (wiring == COILS) {
            if (!(pulses & 8)) return;
            if (!(c & 1) || (c & 7) == 1) { const size_t first = b & 0x40 ? 12 : 0; const uint8_t n = (uint8_t)(~c >> 4 & 7); switch (c & 15) { case 10: four_lamps(0x58 + first, n); break; case 12: four_lamps(0x54 + first, n); break; case 14: four_lamps(0x50 + first, n); break; } return; }
            const size_t n = (size_t)((b & 0x40 ? 6 : 3) - (c >> 1 & 3)); if (reel[n].drive_bfm((uint8_t)(~c >> 4 & 15))) out.reel[n] = reel[n].shown();
            return;
        }
        if (wiring == STEP_AND_DIRECTION && p.changed[1] & 10) { const size_t n = c >> 4 & 7; if (!(b & 2)) lamp_set(0x57 - n, c & 0x80); if (!(b & 8)) lamp_set(0x5F - n, c & 0x80); }
        const size_t bank = second_bank() ? 4 : 0;
        for (size_t i = 0; i < 4; i++) if (pulses >> i & 1) { Reel &m = reel[bank + i]; const int size = m.flips() ? 1 : step_size; m.move(c >> (4 + i) & 1 ? -size : size); if (size == 2) m.move(-(m.at() & 1)); out.reel[bank + i] = m.shown(); }
    }
    void row_port(int r, uint8_t v) {
        Port8255 &p = ports[ROWS]; p.write(r, v); const bool lit = p.lines[2] & 15;
        if (p.changed[2] & 15) {
            row = p.lines[2] & 15; blank = true;
            if (lit && row < 11) { if (has_digit) digit(digit_kept); if (has_lamps) lamp_rows.write(row - 1, lamps_kept, now, out.lamp.data()); has_digit = has_lamps = false; }
        }
        if (p.written[0]) { const uint8_t d = p.lines[0] & 0x7F; if (!row) { digit_kept = d; has_digit = true; } else if (blank && row < 11) digit(d); blank = false; }
        data_line(!(p.lines[0] & 0x80));
        if (p.written[1]) { if (!row) { lamps_kept = p.lines[1]; has_lamps = true; } else if (row < 11) lamp_rows.write(row - 1, p.lines[1], now, out.lamp.data()); }
    }
    void digit(uint8_t v) { const size_t n = (size_t)row - 1; out.digit[n] = v; out.digit_light[n] = 255; }
    static uint8_t bus_read(void *m, uint32_t a) {
        Ace1 &e = *(Ace1 *)m; a &= 0xFFFF; if (a < 0x8000) return e.rom[a]; if (a < 0xA000) return e.ram[a & 0x7FF]; if (a >= 0xE000) { e.watchdog = 0; e.stuck = false; return 0xFF; } if (a >= 0xC000) return 0xFF;
        if (!(a & 0x40)) { e.ports[ROWS].in[2] = e.row == 10 ? 0xF0 : 0xB0; return e.ports[ROWS].read((int)a); }
        if (!(a & 0x20)) return e.ports[REEL_PORT].read((int)a); if (!(a & 0x10)) { e.switches(); return e.ports[SWITCHES].read((int)a); }
        if (a & 0x200) return 0xFF; if (e.chosen == 14 && !(e.directions & 0x40)) return (uint8_t)~e.game.switches[0]; if (e.chosen == 15 && !(e.directions & 0x80)) return (uint8_t)~e.game.switches[1]; return e.tones.read();
    }
    static void bus_write(void *m, uint32_t a, uint8_t v) {
        Ace1 &e = *(Ace1 *)m; a &= 0xFFFF; if (a < 0x8000) return; if (a < 0xA000) { e.ram[a & 0x7FF] = v; return; } if (a >= 0xE000) { e.watchdog = 0; return; } if (a >= 0xC000) return;
        if (!(a & 0x20)) e.reel_port((int)a, v); else if (!(a & 0x40)) e.row_port((int)a, v);
        else if (!(a & 0x200)) { if (a & 1) { if (e.chosen == 7) e.directions = v; e.tones.write(v); } else { e.chosen = v & 15; e.tones.select(e.chosen); } } else if (!(a & 0x10)) e.ports[SWITCHES].write((int)a, v);
    }
    static uint8_t bus_in(void *m, uint32_t) { ((Ace1 *)m)->strange++; return 0xFF; }
    static void bus_out(void *m, uint32_t, uint8_t) { ((Ace1 *)m)->strange++; }
    static void nothing(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, nothing, nothing };

    const Game &game; const int wiring, step_size; bool newer_display = false; std::vector<uint8_t> rom; std::array<uint8_t, 0x800> ram{}; Z80Registers cpu{}; Z80Hidden hidden{}; std::array<Port8255, 3> ports; DataPort port; Ay8910 tones{ 1000000 };
    std::array<Reel, REELS> reel; std::array<SwitchedLamp, 0x70> lamps; LampRow lamp_rows; LetterDisplay display; Bd1 newer{ 10000 }; uint8_t chosen = 0, directions = 0, digit_kept = 0, lamps_kept = 0, character = 0;
    int row = 0, watchdog = 0, alarm_time = 0, bits_seen = 0, bit_time = 0, strange = 0; bool has_digit = false, has_lamps = false, blank = false, stuck = false, alarm = false, line = true; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0;
};
}
std::unique_ptr<Machine> make_ace1(const Game &g) { return std::make_unique<Ace1>(g); }
