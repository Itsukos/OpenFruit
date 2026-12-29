/* Heber's Pluto 5 (about 1996), a board that many small makers used: a 68340, lamps and digits that are written directly, a SEC meter,
   and two voices of ADPCM that the two DMA channels copy from the program ROM.
   The hardware's behaviour and where everything is connected are those of MFME. */
#include "dataport.h"
#include "hopper.h"
#include "m68340.h"
#include "secmeter.h"
#include "smallparts.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/duart68681.h"
}
namespace {
constexpr int REELS = 8, HOPPER_TICK = 0x4083, VOLUME_TICK = 10000; constexpr uint32_t PORT_CLOCK = 3686400;
struct Voice {
    Speech speech; bool playing = false, wants = false, second = false; uint8_t data = 0; int speed = 3, rate = 524, time = 0, volume = 0, volume_time = 0; float now = 0;
    void start() { static constexpr int rates[4] = { 4194, 2097, 1048, 524 }; playing = true; wants = false; rate = rates[speed]; }
    void run(int cycles, int target) {
        if (volume != target && (volume_time += cycles) >= VOLUME_TICK) { volume_time -= VOLUME_TICK; volume = volume < target ? std::min(volume + 5, target) : std::max(volume - 5, target); }
        if ((time += cycles) < rate) return;
        time -= rate; if (!playing) return;
        now = (float)speech.next(data >> 4) / 2048 * (float)volume / 255; data = (uint8_t)(data << 4); second = !second; if (!second) wants = true;
    }
};

class Pluto5 final : public Machine68340 {
public:
    explicit Pluto5(const Game &g) : game(g) {
        // Of two files each one has half of a word. The even bytes of both are the first half of the ROM.
        if (g.roms.size() == 1) rom = g.roms[0];
        else for (size_t k = 0; k < g.roms.size(); k++) { const auto &f = g.roms[k]; if (!k) half = f.size(); rom.resize(std::max(rom.size(), half + f.size()), 0); for (size_t i = 0; i < f.size(); i++) if (const size_t to = (i & ~(size_t)1) + (k & 1) + (i & 1 ? half : 0); to < rom.size()) rom[to] = f[i]; }
        rom.resize(std::max<size_t>(rom.size(), 0x1000)); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin()); if (g.memory.size() >= ram.size() + small.bytes.size()) std::copy_n(g.memory.begin() + (std::ptrdiff_t)ram.size(), small.bytes.size(), small.bytes.begin());      // the small memory follows in our own files
        for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], -1);
        hopper.coin = 25; hopper.pause = 150; for (Switch s : { BACK_DOOR, CASH_DOOR }) turn(s, false);
        uart.set_outputs = { [](void *m, uint8_t v, uint8_t) { ((Pluto5 *)m)->voice[0].speed = (v & 0x10) >> 4 | (v & 0x40) >> 5; }, this };
        reset();
    }
    void reset() override {
        now = 0; port.reset(); display = {}; dots.reset(); hopper.drive(false); voice = {}; coils = {}; out.lamp = {}; out.digit = {}; row = 0; lines = 0xFF; latch = 7; columns = 0; sec.on(false);
        for (int i = 0; i < 3; i++) { Duart68681 &d = duart[(size_t)i]; duart_reset(&d, i + 1); }
        reset_chip();
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> m(ram.begin(), ram.end()); m.insert(m.end(), small.bytes.begin(), small.bytes.end()); return m; }
    CoinTimes coin_times() const override { return { 3, 20, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT };
        if (const uint32_t n = game.setting(settings[which], 0xFF); n != 0xFF) press((int)n, on);
    }
private:
    // What the chip selects reach: ROM, RAM and the board.
    uint32_t outside_read(int s, uint32_t a, int size) override {
        uint32_t v = 0;
        switch (s) {
        case 1: a &= 0x7FFFFF; for (int i = 0; i < size; i++, a++) v = v << 8 | (a < rom.size() ? rom[a] : 0); return v;
        case 2: a -= sim.base[1]; for (int i = 0; i < size; i++, a++) v = v << 8 | ram[a & 0xFFFF]; return v;
        case 3:
            a = (a - sim.base[2]) & 0xFFFF; if (size == 1 && a < 0x30) return duart_read(&duart[a >> 4], a & 15);
            if (a < 0x40 || a >= 0x48) return 0;
            if (size == 1) return a & 1 ? switches(a - 1) & 0xFF : switches(a) >> 8;
            return size == 2 ? switches(a) : switches(a) << 16 | (a < 0x46 ? switches(a + 2) : 0xFFFF);
        }
        return 0;
    }
    void outside_write(int s, uint32_t a, int size, uint32_t v) override {
        if (s == 2) { a -= sim.base[1]; for (int i = 0; i < size; i++) ram[(a + (uint32_t)i) & 0xFFFF] = (uint8_t)(v >> 8 * (size - 1 - i)); return; }
        if (s != 3) return;
        a = (a - sim.base[2]) & 0xFFFF;
        if (size == 4) { write_word(a, (uint16_t)(v >> 16)); write_word(a + 2, (uint16_t)v); } else if (size == 2) write_word(a, (uint16_t)v); else if (a < 0x30) duart_write(&duart[a >> 4], a & 15, (uint8_t)v); else write_byte(a, (uint8_t)v);
    }
    // Inputs are low when they are on. The upper half has the option switches, two of each block at a time.
    uint32_t switches(uint32_t a) {
        const int shift = (int)(a - 0x40); uint32_t v = (uint32_t)(game.switches[0] >> shift & 3) << 8 | (uint32_t)(game.switches[1] >> shift & 3) << 10;
        switch (shift) {
        case 0: { v |= inputs[0]; for (size_t i = 0; i < 6; i++) if (reel[i].present() && !reel[i].tab()) v |= 1u << i; break; }
        case 2: { static constexpr uint8_t rows[16] = { 8, 4, 5, 8, 6, 8, 8, 8, 7, 8, 8, 8, 8, 8, 8, 8 }; v |= inputs[1] | inputs[rows[columns]]; break; }
        case 4: v |= inputs[2] | (hopper.blocked ? 0 : 0x10) | (sec.answer ? 0 : 8); break;
        case 6: v |= inputs[3]; break;
        }
        return ~v & 0xFFFF;
    }
    void two_reels(size_t first, uint8_t v) { for (size_t i = 0; i < 2; i++) if (reel[first + i].drive_bfm(v >> i * 4 & 15)) out.reel[first + i] = reel[first + i].shown(); }
    void write_byte(uint32_t a, uint8_t v) {
        switch (a) {
        case 0x31: row = (v + 1) & 15; return;
        case 0x36: case 0x37: voice[a - 0x36].data = v; return;
        case 0x41: case 0x43: case 0x45: two_reels(a - 0x41, v); return;
        }
        if (a < 0x50 || a > 0x57) return;
        const uint8_t bit = (uint8_t)(1 << (a - 0x50)), before = lines; lines = (uint8_t)((lines & ~bit) | (v & 1 ? 0 : bit)); if (!((before ^ lines) & 5)) return;
        display.reset_line(lines & 1); display.clock(lines & 4, lines & 2); dots.reset_line(lines & 1); dots.clock(lines & 4, lines & 2);
        out.letters[0] = display.shown; out.letters[0].dots = dots.dots; out.letters[0].has_dots = true;
    }
    void write_word(uint32_t a, uint16_t w) {
        const uint8_t v = (uint8_t)w;
        switch (a) {
        case 0x40: case 0x42: case 0x44: if (uint8_t &c = coils[(a - 0x40) / 2]; c != v) { c = v; two_reels(a - 0x40, v); } return;
        case 0x4A: hopper.drive(v & 0x20); return;
        case 0x4C: columns = (columns & 3) | (v & 0xC0) >> 4; return;
        case 0x4E: columns = (columns & 12) | (v & 3); sec.on(!(v & 8)); sec.clock(!(v & 4), !(v & 0x10), now); return;
        case 0x80: for (size_t i = 0; i < 16; i++) out.lamp[(size_t)row * 16 + i] = w >> i & 1 ? 255 : 0; return;
        case 0x82: out.digit[(size_t)row] = v; out.digit_light[(size_t)row] = 255; return;
        }
    }
    void port_a_out(uint8_t v) override {
        for (size_t i = 0; i < 2; i++) if (latch >> i & 1 && !(v >> i & 1)) voice[i].speech.reset();
        voice[1].speed = v >> 6; latch = v; small.lines(v & 0x10, v & 0x20);
    }
    uint8_t port_a_in() override { return (uint8_t)((latch & 0xD7) | small.answer << 5); }
    uint8_t port_b_in() override { return 0; }
    void serial_b(uint8_t v) override { port.receive(v, (int64_t)now, (int32_t)clock); }
    bool dma_waits(int channel) override { bool &wants = voice[channel ? 0 : 1].wants; if (!wants) return true; wants = false; return false; }
    void dma_started(int channel) override { voice[channel ? 0 : 1].start(); }
    void dma_stopped(int channel) override { voice[channel ? 0 : 1].playing = false; }
    void clock_changed() override { for (Duart68681 &d : duart) { d.cycles_per_clock = (int32_t)((uint64_t)clock * 64 / PORT_CLOCK); duart_update_timing(&d); } }
    // A timer makes each voice loud or quiet: how long its output is off.
    int loudness(size_t i) const { if (latch >> i & 1) return 0; const Timer68340Registers &t = timer.timer[1 - i]; const int v = t.status & 0x400 ? 255 - timer.state[1 - i].duty : (t.control & 3) == 2 ? 255 : 0; return v < 15 ? 0 : v; }
    void devices(int cycles) override {
        bool asks = false; for (Duart68681 &d : duart) { if (d.busy) duart_run(&d, cycles); asks |= (d.isr & d.imr) != 0; } if (asks) interrupt(5, 0x1D);
        for (size_t i = 0; i < 2; i++) voice[i].run(cycles, loudness(i));
        if ((hopper_time += cycles) >= HOPPER_TICK) { hopper_time -= HOPPER_TICK; hopper.tick(); }
        if (port.answers((int64_t)now) && game.data_port) uart68340_receive_b(&uart, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= (double)clock / SOUND_RATE; heard -= (double)clock / SOUND_RATE) { float v = 0; for (Voice &x : voice) { if (!x.playing) x.now *= 0.99f; v += x.now; } sound.push_back((int16_t)std::clamp(v * 28000, -32767.0f, 32767.0f)); }
    }

    const Game &game; std::vector<uint8_t> rom; std::array<uint8_t, 0x10000> ram{}; size_t half = 0;
    std::array<Reel, REELS> reel; Hopper hopper; SecMeter sec; SmallMemory small{ 0xFE }; LetterDisplay display; DotLetters dots; std::array<Voice, 2> voice; DataPort port; std::array<Duart68681, 3> duart{};
    std::array<uint8_t, 3> coils{}; int row = 0, hopper_time = 0; uint8_t lines = 0xFF, latch = 7, columns = 0; double heard = 0;
};
}
std::unique_ptr<Machine> make_pluto5(const Game &g) { return std::make_unique<Pluto5>(g); }
