/* Astra's first board of its own (about 1996): a 68340, lamps and digits that share eight strobes, a YMZ280B for sound, and speech that the DMA copies from the program ROM to a small decoder.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "m68340.h"
#include "secmeter.h"
#include "smallparts.h"
#include <algorithm>
namespace {
enum Setting { HAS_SEC = 0x1E, OTHER_MACHINES = 0x75, OTHER_PLACES = 0x7C, NEW_LIGHTS = 0x7D, HOPPER_KIND = 0x7E, OPTION_KIND = 0x7F, REEL_SENSORS = 0x99 };
constexpr int REELS = 6, HOPPER_TICK = 0x4083, LAMP_TICK = 0x20C1, VOLUME_TICK = 10000;
using Places = std::array<uint8_t, 128>;
constexpr Places usual_places(bool writing) {                                // some boards have the same things at other addresses: the second half
    Places p{}; for (size_t i = 0; i < 64; i++) { p[i] = (uint8_t)i; p[64 + i] = (uint8_t)(i < 0x20 ? i & 15 : i); } p[64 + 0x31] = 0x21; p[64 + 0x33] = 0x23;
    if (writing) { p[64 + 0x30] = 0x20; p[64 + 0x34] = 0x24; p[64 + 0x35] = 0x25; p[64 + 0x36] = 0x26; p[64 + 0x37] = 0x2E; } return p;
}
constexpr Places reads = usual_places(false), writes = usual_places(true);

class Astra1 final : public Machine68340 {
public:
    explicit Astra1(const Game &g) : game(g), places(g.setting(OTHER_PLACES) ? 1 : 0), new_lights(g.setting(NEW_LIGHTS)), hopper_kind(g.setting(HOPPER_KIND)), options(g.setting(OPTION_KIND)), other(g.setting(OTHER_MACHINES)), later_sensors(g.setting(REEL_SENSORS)), has_sec(g.setting(HAS_SEC)) {
        // Of two files each one has half of a word. The even bytes of both are the first half of the ROM.
        if (g.roms.size() == 1) rom = g.roms[0];
        else for (size_t k = 0; k < g.roms.size(); k++) { const auto &f = g.roms[k]; if (!k) half = f.size(); rom.resize(std::max(rom.size(), half + f.size()), 0); for (size_t i = 0; i < f.size(); i++) if (const size_t to = (i & ~(size_t)1) + (k & 1) + (i & 1 ? half : 0); to < rom.size()) rom[to] = f[i]; }
        rom.resize(std::max<size_t>(rom.size(), 0x1000)); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin()); if (g.memory.size() >= ram.size() + small.bytes.size()) std::copy_n(g.memory.begin() + (std::ptrdiff_t)ram.size(), small.bytes.size(), small.bytes.begin());      // the small memory follows in our own files
        for (size_t i = 0; i < REELS; i++) { reel[i].setup_usual(g.reel[i], -1); fitted += reel[i].present(); } three = reel[0].present() && reel[1].present() && reel[2].present() && fitted == 3;
        for (Hopper &h : hopper) { h.coin = 26; h.pause = 200; }
        for (Switch s : { BACK_DOOR, CASH_DOOR }) turn(s, false);
        reset();
    }
    void reset() override {
        now = 0; port.reset(); samples = Ymz280b(game.sound); speech.reset(); small.reset(); display = {}; dots.reset(); for (Hopper &h : hopper) h.drive(false); latch = {}; lamp_buffer = {}; out.lamp = {}; out.digit = {}; out.meters = 0;
        strobe = 0; row = 0; number = 0; route = 0; light = 15; lines = 0xFF; rate = 520; option_line = options == 1 && other < 3 ? 0 : 8; speaking = wants_byte = wants_lamps = second = false; volume = target = 0; sec.on(false); reset_chip();
    }
    bool coin_input(int input) const override { return input == 0x12; }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> m(ram.begin(), ram.end()); m.insert(m.end(), small.bytes.begin(), small.bytes.end()); return m; }
    uint8_t coin_lines(uint8_t v) const override { return (uint8_t)((v & 1) << 2 | (v & 2) << 3 | (v & 4) << 1 | (v & 8) >> 2 | (v & 0x10) >> 4); }
    CoinTimes coin_times() const override { return { 2, 120, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT };
        if (const uint32_t n = game.setting(settings[which], 0xFF); n != 0xFF) press((int)n, on != (which == BACK_DOOR || which == CASH_DOOR));       // the contacts of a door are closed while it is shut
    }
private:
    // What the chip selects reach: ROM, RAM, the board, and the sound chip.
    uint32_t outside_read(int s, uint32_t a, int size) override {
        uint32_t v = 0;
        switch (s) {
        case 1: a &= 0x7FFFFF; for (int i = 0; i < size; i++, a++) v = v << 8 | (a < rom.size() ? rom[a] : 0); return v;
        case 2: a -= sim.base[1]; for (int i = 0; i < size; i++, a++) v = v << 8 | ram[a & 0xFFFF]; return v;
        case 3: { const int n = where(reads, a); if (size == 1) return board_read(n); if (n >= 8) { strange++; return 0; } for (int i = 0; i < size; i++) v = v << 8 | (n + i < 8 ? switches(n + i) : 0); return size == 4 ? ~v : v; }
        case 4: return size > 1 ? 0 : (a - sim.base[3]) & 1 ? samples.status() : samples.read();
        }
        return 0;
    }
    void outside_write(int s, uint32_t a, int size, uint32_t v) override {
        switch (s) {
        case 2: a -= sim.base[1]; for (int i = 0; i < size; i++) ram[(a + (uint32_t)i) & 0xFFFF] = (uint8_t)(v >> 8 * (size - 1 - i)); return;
        case 3:
            if (size == 1) { const int n = where(writes, a); if (n < 16 && n & 1) set((size_t)n / 2, (uint8_t)v); else if (n >= 0x20) board_write(n, (uint8_t)v); return; }
            if (const uint32_t o = (a - sim.base[2]) & 0xFFFF; size == 2 && o >= 0x80) { lights(o, (uint8_t)v, (uint8_t)(v >> 8)); return; }
            if (const int n = where(writes, a); n < 16 && !(n & 1)) { if (size == 4) { set((size_t)n / 2, (uint8_t)(v >> 16)); if (n < 14) set((size_t)n / 2 + 1, (uint8_t)v); } else set((size_t)n / 2, (uint8_t)v); }
            return;
        case 4: if (size == 1) { if (a == sim.base[3]) samples.select((uint8_t)v); else samples.write((uint8_t)v); } return;
        }
    }
    int where(const Places &p, uint32_t a) const { const uint32_t o = ((a - sim.base[2]) & 0xFFFF) + (uint32_t)places * 64; return o < p.size() ? p[o] : 0xFF; }

    uint8_t board_read(int n) {
        if (n < 8) return (uint8_t)~switches(n);
        if (n == 0x21) return lines;
        if (n == 0x22) {                                                                // which coin, and where the program wants it to go
            static constexpr uint8_t ways[4] = { 0, 1, 2, 4 }; static constexpr uint8_t coin[5] = { 0, 1, 4, 2, 3 }; uint8_t v = 0; route = 0;
            if (number & 8) for (size_t i = 0; i < 5; i++) if ((inputs[2] & 0x1F) == 1 << i) { v = (uint8_t)(1 << coin[i]); route = coin_ways[coin[i]]; }
            return (uint8_t)(v | ways[route & 3] << 5);
        }
        return 0;
    }
    uint8_t switches(int n) {
        const uint8_t options_1 = turned(game.switches[0]), options_2 = turned(game.switches[1]);
        switch (n) {
        case 0: return options_1 & 15; case 2: return options_1 >> 4; case 4: return options_2 & 15; case 6: return options_2 >> 4; case 5: return inputs[2];
        case 1: return (uint8_t)((~(option_line | sensors()) & 15) | ((inputs[0] | (row == 0 ? inputs[10] : row == 1 ? inputs[11] : 0)) & 0xF0));
        case 3: {
            const bool inverted = !(hopper_kind & 1), swapped = hopper_kind & 2; uint8_t v = inputs[1]; if (hopper_kind < 4) v ^= (uint8_t)((hopper[0].blocked != inverted) << (swapped ? 0 : 1) | (hopper[1].blocked != inverted) << (swapped ? 1 : 0));
            if (has_sec && !sec.answer) v |= 0x80; return v;
        }
        case 7: {
            uint8_t v = inputs[7]; if (row < 0) return v; v |= row == 4 ? inputs[8] : inputs[(size_t)(3 + row)];
            if (fitted > 4) v |= later_sensors == 0 ? ~sensors() >> 2 & 12 : later_sensors == 1 ? ~sensors() >> 3 & 6 : 0;
            if (row == 0) v |= (uint8_t)(game.percentage << 4); else if (row == 1) v |= turned(game.jackpot & 15); else if (row == 2) v |= (uint8_t)((game.stake & 3) << 6 | (game.stake & 4) << 2);
            else if (row == 3 && options == 2 && other > 1 && other < 6) v |= (uint8_t)(other - 1);
            return v;
        }
        }
        return 0;
    }
    int sensors() const { int v = 0; for (size_t i = 0; i < REELS; i++) if (reel[i].present()) v |= reel[i].tab() << i; return v; }
    void board_write(int n, uint8_t v) {
        switch (n) {
        case 0x20: next_byte = v; return;
        case 0x21:
            if ((lines ^ v) & 0xE0) { const bool c = !(v & 0x40), d = !(v & 0x80); display.reset_line(v & 0x20); display.clock(c, d); dots.reset_line(v & 0x20); dots.clock(c, d); out.letters[0] = display.shown; out.letters[0].dots = dots.dots; out.letters[0].has_dots = true; }
            lines = v; return;
        case 0x25: number = v & 15; return;
        case 0x26: if (number & 4) light = v & 15; return;
        case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: coin_ways[(size_t)n - 0x28] = v & 3; return;
        }
    }
    // Lamps and digits. A lamp is written twice for each turn of the strobes, and shines for a short and a long part of the time: which ones depends on the brightness that the program chose.
    static constexpr uint8_t lamp_levels[16] = { 50, 80, 100, 120, 140, 160, 180, 205, 210, 215, 220, 225, 230, 235, 242, 255 }, digit_levels[16] = { 10, 50, 100, 145, 160, 170, 200, 205, 210, 215, 220, 225, 230, 235, 242, 255 };
    void mux_lamps(size_t first, uint8_t before, uint8_t v) { for (size_t i = 0; i < 8; i++) { const bool a = before >> i & 1, b = v >> i & 1; out.lamp[first + i] = a && b ? 255 : a ? lamp_levels[light] : b ? lamp_levels[15 - light] : 0; } }
    void mux_digit(size_t n, uint8_t before, uint8_t v) { out.digit[n] = before | v; out.digit_light[n] = before & v ? 255 : before ? digit_levels[light] : digit_levels[15 - light]; }
    void lights(uint32_t o, uint8_t low, uint8_t high) {
        uint8_t *b = lamp_buffer.data();
        if (!new_lights) {
            if (o > 0xBF) return;
            const size_t n = o >> 3 & 7; const bool shows = o & 4;
            if (o & 2) { if (shows) { mux_lamps(n * 8, b[0], low); mux_lamps(0x40 + n * 16, b[1], high); } else { b[0] = low; b[1] = high; } }
            else if (shows) { mux_digit(n, b[3], (uint8_t)~low); mux_lamps(0x48 + n * 16, b[2], high); } else { b[2] = high; b[3] = (uint8_t)~low; }
            return;
        }
        if (o > 0xFF) return;
        const size_t n = o >> 4 & 7; const bool shows = o & 8;
        switch (o & 7) {
        case 0: if (shows) { mux_digit(n, b[3], (uint8_t)~low); mux_digit(8 + n, b[4], high); } else { b[3] = (uint8_t)~low; b[4] = high; } return;
        case 2: if (shows) { mux_lamps(n * 8, b[0], low); mux_lamps(0x40 + n * 16, b[1], high); } else { b[0] = low; b[1] = high; } return;
        case 4: if (shows) mux_lamps(0x48 + n * 16, b[2], high); else b[2] = high; return;
        }
    }
    void lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void two_reels(size_t first, uint8_t v) { for (size_t i = 0; i < 2; i++) if (reel[first + i].drive_bfm(v >> i * 4 & 15)) out.reel[first + i] = reel[first + i].shown(); }
    void choose() { static constexpr int8_t rows[32] = { -1, 0, 1, -1, 2, -1, -1, -1, 3, -1, -1, -1, -1, -1, -1, -1, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; row = rows[strobe & 31]; }
    // The eight latches.
    void set(size_t n, uint8_t v) {
        const uint8_t before = latch[n], changed = before ^ v; if (!changed) return; latch[n] = v;
        switch (n) {
        case 0: two_reels(0, v); return;
        case 1:
            two_reels(2, v);
            if (options == 1) { if (v >> 4 && other > 2) { const uint32_t code = other < 8 ? other - 2 : other == 8 ? 8 : other < 12 ? other + 4 : 0; option_line = v >> 4 & code ? 0 : 8; } }
            else option_line = three ? 8 : 0;
            return;
        case 2: if (fitted < 5) lamps(0xC0, v); else two_reels(4, v); return;
        case 3: strobe = (strobe & 0x10) | v >> 4; choose(); lamps(0xC8, v); if (changed & 15) { const size_t d = 16 + (~v & 15); out.digit[d] = (uint8_t)~latch[2]; out.digit_light[d] = 255; } return;
        case 4: lamps(0xD0, v & 0xBF); if (changed & 0x40) { strobe = (strobe & 15) | (v & 0x40) >> 2; choose(); } return;
        case 5:
            if (has_sec) { sec.on(!(v & 0x20)); sec.clock(!(v & 0x10), !(v & 0x40), now); } else out.meters = (uint32_t)(v >> 4 | (v & 8) << 1);
            hopper[0].drive((~v & 7) == 0); hopper[1].drive((~v & 7) == 1); return;
        }
    }
    void port_a_out(uint8_t v) override { small.lines(v & 0x40, v & 0x20); static constexpr int rates[4] = { 4166, 2083, 1041, 520 }; rate = rates[v >> 3 & 3]; }
    uint8_t port_a_in() override { return (uint8_t)(0xDB | small.answer << 5 | (out.meters ? 4 : 0)); }
    void serial_b(uint8_t v) override { port.receive(v, (int64_t)now, (int32_t)clock); }
    // The first channel copies lamps and wants to start at fixed times. The second one brings the speech.
    bool dma_waits(int channel) override { bool &wants = channel ? wants_byte : wants_lamps; if (!wants) return true; wants = false; return false; }
    void dma_started(int channel) override { if (channel) { wants_byte = speaking = true; second = false; speech.reset(); speech_time = 0; } }
    void dma_stopped(int channel) override { if (channel) speaking = false; }
    void devices(int cycles) override {
        if (speaking && (speech_time += cycles) >= rate) {
            speech_time -= rate; if (!second) playing = next_byte;
            speech_now = (float)speech.next(playing >> 4) / 2048 * (float)volume / 255; playing = (uint8_t)(playing << 4); second = !second; if (second) wants_byte = true;
        }
        if ((lamp_time += cycles) >= LAMP_TICK) { lamp_time -= LAMP_TICK; if (number & 4) wants_lamps = true; }
        if ((hopper_time += cycles) >= HOPPER_TICK) { hopper_time -= HOPPER_TICK; for (Hopper &h : hopper) h.tick(); }
        const Timer68340Registers &t = timer.timer[0]; target = t.status & 0x400 ? timer.state[0].duty : (t.control & 3) == 2 ? 255 : 0;       // the first timer sets how loud the speech is
        if ((volume_time += cycles) >= VOLUME_TICK) { volume_time -= VOLUME_TICK; volume = volume < target ? std::min(volume + 5, target) : std::max(volume - 5, target); }
        if (samples.interrupt()) interrupt(6, 0x1E);
        if (port.answers((int64_t)now) && game.data_port) uart68340_receive_b(&uart, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= (double)clock / SOUND_RATE; heard -= (double)clock / SOUND_RATE) { if (!speaking) speech_now *= 0.99f; sound.push_back((int16_t)std::clamp(samples.next(1.0 / SOUND_RATE) * 24000 + speech_now * 28000, -32767.0f, 32767.0f)); }
    }

    const Game &game; const int places; const uint32_t new_lights, hopper_kind, options, other, later_sensors; const bool has_sec; std::vector<uint8_t> rom; std::array<uint8_t, 0x10000> ram{}; size_t half = 0;
    std::array<Reel, REELS> reel; int fitted = 0; bool three = false; std::array<Hopper, 2> hopper; SecMeter sec; SmallMemory small; LetterDisplay display; DotLetters dots; Ymz280b samples; Speech speech; DataPort port;
    std::array<uint8_t, 8> latch{}; std::array<uint8_t, 5> lamp_buffer{}, coin_ways{}; int strobe = 0, row = 0; uint8_t number = 0, route = 0, light = 15, lines = 0xFF, option_line = 8, next_byte = 0, playing = 0;
    int rate = 520, speech_time = 0, lamp_time = 0, hopper_time = 0, volume_time = 0, volume = 0, target = 0; bool speaking = false, wants_byte = false, wants_lamps = false, second = false; float speech_now = 0; double heard = 0;
};
}
std::unique_ptr<Machine> make_astra1(const Game &g) { return std::make_unique<Astra1>(g); }
