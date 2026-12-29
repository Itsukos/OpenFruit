/* Electrocoin's Phoenix board (about 1996): a Z180 at 6.1 MHz, six 8255, a YM2149 and a YM2413.
   The second one (about 2000) has an MSM6295 for all sound, one 8255 less, and digits with sixteen segments.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "machine.h"
#include "port8255.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/z180_chip.h"
}
namespace {
constexpr int CLOCK = 6144000, FAST_TICK = 0x3000, SLOW_TICK = 0xF000, NONE = 0xFF;

class Phoenix final : public Machine {
public:
    Phoenix(const Game &g, bool later) : game(g), second(later) {
        std::vector<uint8_t> all; for (const auto &r : g.roms) all.insert(all.end(), r.begin(), r.end()); std::copy_n(all.begin(), std::min(all.size(), rom.size()), rom.begin());
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) {
            static constexpr int tabs[5][2] = { { 0x5E, 2 }, { 0x5F, 1 }, { 3, 5 }, { 1, 3 }, { 5, 7 } }; const int t = g.reel[i].tab; const auto &p = tabs[t >= 0 && t < 5 ? t : 0]; reel[i].setup(g.reel[i], p[0], p[1], 0);
        }
        reset();
    }
    void reset() override {
        now = 0; chip = {}; z180_chip_reset(&chip); for (Port8255 &p : ports) p.reset(); port.reset(); tones.reset(); fm.reset(); samples.reset(); samples.set_rate(7575); set_bank(0); mains = false; segments = 0; ay = 0; fast = slow = 0; column = 0; row_lamps = 0; shown = {}; lamps_taken = false; digit_parts = 0; out.lamp = {}; out.digit = {}; out.meters = 0;
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = z180_chip_run(&chip, &host, this); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return chip.registers.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum { ROWS, METERS, SWITCHES, REELS, DIGITS, MORE_REELS };                         // the 8255s
    void devices(int cycles) {
        if (second) { if ((slow += cycles) >= SLOW_TICK) { slow -= SLOW_TICK; mains = !mains; } }
        else if ((fast += cycles) >= FAST_TICK) { fast -= FAST_TICK; z180_chip_line(&chip, Z180_INT0, 1); }
        if (!second && (slow += cycles) >= SLOW_TICK) { slow -= SLOW_TICK; z180_chip_line(&chip, Z180_INT1, 1); }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) {
            const double t = 1.0 / SOUND_RATE; const float v = second ? samples.next(t) * 2 : tones.next(t) * 0.5f + fm.next(t); rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f));
        }
    }
    uint8_t sensors() const { uint8_t v = 0xFF; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v &= (uint8_t)~(1 << i); return v; }
    static int which(uint32_t p) { p &= 0xFF; return p == 0x54 || p < 0x40 || p > 0x5F ? -1 : p < 0x54 ? (int)(p - 0x40) >> 2 : p >= 0x5C ? MORE_REELS : -1; }
    uint8_t in(uint32_t p) {
        p &= 0xFF; if (p < 0x40) return 0; const int n = which(p);
        if (second && p >= 0x54) { if (p == 0x5C) return samples.playing(); if (p < 0x58) return (uint8_t)~reversed(game.switches[0]); if (p > 0x5F) strange++; return 0; }
        switch (n) {
        case ROWS: ports[ROWS].in[2] = out.meters ? 0x30 : 0x20; break;                  // the program feels that a meter takes current
        case SWITCHES: ports[SWITCHES].in = { (uint8_t)~inputs[2], (uint8_t)~inputs[0], (uint8_t)(second ? (~inputs[1] & 0x9F) | (mains ? 0x40 : 0) | (out.meters ? 0x20 : 0) : ~inputs[3]) }; break;
        case REELS: ports[REELS].in[2] = (uint8_t)((second ? ~missing() & sensors() : sensors()) << 4 | (second ? percentage() : inputs[4] & 15)); break;
        case DIGITS: if (second) ports[DIGITS].in[2] = (uint8_t)~inputs[3]; else ports[DIGITS].in[1] = ports[DIGITS].lines[2] == 1 ? percentage() : (uint8_t)~inputs[1]; break;
        case MORE_REELS: ports[MORE_REELS].in[2] = sensors() & 0xF0; break;
        case -1: if ((p & 0xFD) == 0x54) return ay < 14 ? tones.read() : (uint8_t)~game.switches[ay - 14u]; if (p < 0x54 || p > 0x5B) strange++; return 0;
        }
        return ports[(size_t)n].read((int)p & 3);
    }
    uint8_t missing() const { uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (!reel[i].present()) v |= (uint8_t)(1 << i); return v; }
    uint8_t percentage() const { static constexpr uint8_t turned[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 }; return ~turned[game.percentage & 15] & 15; }
    static uint8_t reversed(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) if (v >> i & 1) r |= (uint8_t)(0x80 >> i); return r; }
    static uint32_t sixteen(uint32_t v) { static constexpr uint8_t to[16] = { 4, 5, 3, 13, 14, 15, 6, 9, 8, 2, 12, 11, 10, 7, 1, 0 }; uint32_t r = 0; for (int i = 0; i < 16; i++) if (v >> i & 1) r |= 1u << to[i]; return r; }
    void set_bank(size_t n) { const size_t at = n * 0x40000; samples.rom = at < game.sound.size() ? std::span<const uint8_t>(game.sound).subspan(at) : std::span<const uint8_t>(); }
    void lamps(size_t first, uint32_t v, size_t count = 8) { for (size_t i = 0; i < count; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void drive(size_t first, uint8_t v) { for (size_t i = first; i < first + 2; i++, v >>= 4) if (reel[i].drive(v & 15)) out.reel[i] = reel[i].shown(); }
    void write_port(uint32_t p, uint8_t v) {
        const uint32_t high = p >> 8 & 0xFF; p &= 0xFF; if (p < 0x40) return; const int n = which(p);
        if (second && p >= 0x54) { if (p == 0x5C && high == 0x10) samples.write(v); else if (p > 0x5F) strange++; return; }
        if (n < 0) {
            switch (p) {
            case 0x54: case 0x56: ay = v & 15; tones.select(ay); return; case 0x55: case 0x57: tones.write(v); return;
            case 0x58: return; case 0x59: z180_chip_line(&chip, Z180_INT0, 0); return; case 0x5A: z180_chip_line(&chip, Z180_INT1, 0); return; case 0x5B: fm.select(v); return; case 0xDB: fm.write(v); return;
            } strange++; return;
        }
        Port8255 &o = ports[(size_t)n]; o.write((int)p & 3, v);
        switch (n) {
        case ROWS:
            if (o.changed[2] & 15) { if (shown[column] != row_lamps) { shown[column] = row_lamps; lamps(column * 16, row_lamps, 16); } column = o.lines[2] & 15; lamps_taken = false; digit_parts = 0; }
            if (second) set_bank(o.lines[2] >> 4 & 3);
            if (o.written[0] && !lamps_taken) row_lamps = (uint16_t)((row_lamps & 0xFF00) | o.lines[0]);
            if (o.written[1] && !lamps_taken) { lamps_taken = true; row_lamps = (uint16_t)((row_lamps & 0xFF) | o.lines[1] << 8); }
            return;
        case METERS: if (o.changed[0]) out.meters = o.lines[0]; if (o.changed[1]) lamps(0x110, o.lines[1]); if (o.changed[2]) lamps(0x100, o.lines[2]); return;
        case REELS: case MORE_REELS: { const size_t first = n == REELS ? 0 : 4; if (o.changed[0]) drive(first, o.lines[0]); if (o.changed[1]) drive(first + 2, o.lines[1]); return; }
        case DIGITS:
            if (second) {
                if (o.written[0] && !digit_parts) { digit_parts = 1; segments = o.lines[0]; }
                if (o.written[1] && digit_parts == 1) { digit_parts = 2; out.digit[column] = column < 14 ? sixteen((uint32_t)(segments << 8 | o.lines[1])) : reversed(o.lines[1]); out.digit_light[column] = 255; } return;
            }
            if (o.written[0] && !digit_parts) { digit_parts = 1; out.digit[column] = o.lines[0]; out.digit_light[column] = 255; } if (o.changed[2]) lamps(0x108, o.lines[2]); return;
        }
    }
    static uint8_t bus_read(void *m, uint32_t a) { const Phoenix &p = *(Phoenix *)m; return a < 0xE000 ? p.rom[a] : p.ram[a & 0x1FFF]; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { if (a >= 0xE000) ((Phoenix *)m)->ram[a & 0x1FFF] = v; }
    static uint8_t bus_in(void *m, uint32_t p) { return ((Phoenix *)m)->in(p); }
    static void bus_out(void *m, uint32_t p, uint8_t v) { ((Phoenix *)m)->write_port(p, v); }
    static void bus_sent(void *m, uint32_t line, uint8_t v) { Phoenix &p = *(Phoenix *)m; if (line == 1 && p.game.data_port) p.port.receive(v, (int64_t)p.now, CLOCK); }
    static constexpr Z180ChipHost host = { bus_read, bus_write, bus_in, bus_out, bus_sent };
    const Game &game; const bool second; std::array<uint8_t, 0x10000> rom{}; std::array<uint8_t, 0x2000> ram{}; Z180Chip chip{}; std::array<Port8255, 6> ports; std::array<Reel, 8> reel; DataPort port; Ay8910 tones{ 1536000 }; Ym2413 fm; Oki6295 samples;
    std::array<uint16_t, 16> shown{}; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; int fast = 0, slow = 0, strange = 0; size_t column = 0; uint16_t row_lamps = 0; uint8_t ay = 0, segments = 0; bool mains = false, lamps_taken = false; int digit_parts = 0;
};
}
std::unique_ptr<Machine> make_phoenix(const Game &g) { return std::make_unique<Phoenix>(g, g.system == "PHOENIX2"); }
