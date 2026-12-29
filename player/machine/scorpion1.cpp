/* Bell-Fruit Scorpion 1 (1988): a 6809 at 1 MHz, a 6850, a YM2149, and a uPD7759 or MSM6376 for speech.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "acia6850.h"
#include "bd1.h"
#include "dataport.h"
#include "dotboard.h"
#include "machine.h"
#include "scorpionrom.h"
#include "soundports.h"
#include <algorithm>
#include "../../src/cpu/m6809/m6809.h"
namespace {
enum Setting { NOT_SCRAMBLED = 0x53, SOUND_CARD = 0x54, PAYOUT_SENSE = 0x63, MATRIX_BUSY = 0x34 };
enum { SOUND_NEC, SOUND_OKI, SOUND_NEC_LARGE };                                         // the last has several banks
constexpr int CLOCK = 1000000, TICK = 1024, BLINK = 10000; constexpr uint32_t SOUND_BANK = 0x20000;

class Scorpion1 final : public Machine {
public:
    explicit Scorpion1(const Game &g) : game(g), card(g.setting(SOUND_CARD)), rom(scorpion_rom(g, !g.setting(NOT_SCRAMBLED))) {
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 7);
        sense.fill(0xFF); if (auto i = g.layout.machine.find(PAYOUT_SENSE); i != g.layout.machine.end()) for (size_t k = 0; k < sense.size() && k * 4 < i->second.size(); k++) sense[k] = i->second[k * 4];
        samples.rom = voice.rom = g.sound; matrix.rom = g.matrix_rom; if (matrix.present()) display.instead = [this](uint8_t v) { matrix.send(v); }; turn(BACK_DOOR, false); turn(CASH_DOOR, false); reset();
    }
    void reset() override {
        now = 0; status = 2; pending = false; elapsed = held = 0; fast = false; locks = 7; bank = 3; paying = 0; pay_left = 0; pay_seen = false; display_port = meters = 0; dark = true; dark_left = 0; latch = {}; row = {};
        display.reset(); digits.reset(); matrix.reset(); matrix_busy = false; serial.reset(); port.reset(); tones.reset(); io = {}; samples.reset(); samples.set_rate(16000); voice.stop(); voice_bank = 0; dim = {}; lamp = {};
        cpu = {}; state = 0; cpu.cc = 0x50; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
    }
    void run(int microseconds) override { for (budget += microseconds; budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    bool coin_input(int input) const override { return input == 1 || input == 3; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return true; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; const uint32_t n = game.setting(settings[which], 0xFF); if (n != 0xFF) press((int)n, on != (which == BACK_DOOR || which == CASH_DOOR));
    }
private:
    int instruction() {
        if (fast && !(cpu.cc & 0x40)) { fast = false; if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_FIRQ, &host, this)) return (int)t; }
        if (pending || serial.interrupt()) {
            if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this)) return (int)t;
            if (state & M6809_SYNCING) state &= ~M6809_SYNCING;
        }
        if (state & (M6809_WAITING | M6809_SYNCING)) return 4;
        return (int)m6809_step(&cpu, &state, &host, this);
    }
    void devices(int cycles) {
        if (pending && status & 1 && (held += cycles) > 9 + 19) { held = 0; pending = false; }        // a short signal
        if ((elapsed += cycles) >= TICK) { elapsed -= TICK; held = 0; status |= 1; pending = true; }
        display.run(cycles); if (display.changed) { display.changed = false; out.letters[0] = display.shown; } digits.run(cycles); if (digits.changed) { digits.changed = false; show_as_digits(digits.shown, out); }
        serial.run(cycles, [this](uint8_t v) { if (game.data_port) port.receive(v, (int64_t)now, CLOCK); }); if (port.answers((int64_t)now)) serial.receive(DataPort::ACKNOWLEDGE);
        if (matrix.present()) {
            matrix.run(cycles * (DotBoard::CLOCK / CLOCK)); if (matrix.changed) { matrix.changed = false; out.matrix = matrix.dots; }
            if (matrix.busy != matrix_busy) { matrix_busy = matrix.busy; const uint32_t n = game.setting(MATRIX_BUSY, 0xFF); press(n == 0xFF ? 14 : (int)n, matrix_busy); }
        }
        if (dark_left && (dark_left -= cycles) <= 0) { dark_left = 0; darken(true); }
        if (pay_left && (pay_left -= cycles) <= 0) { pay_left = pay_seen ? 0 : 500; if (sense[pay_slide] < 0xFF) press((int)sense[pay_slide], !pay_seen); pay_seen = !pay_seen; }       // a coin falls past the sensor of its slide
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) {
            const double t = 1.0 / SOUND_RATE; const float v = tones.next(t) * 0.5f + (card == SOUND_OKI ? samples.next(t) : voice.next(t)) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f));
        }
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < 0x2000) return ram[a]; if (a >= 0x4000) return rom[a >= 0x6000 && a < 0x8000 ? (a & 0x1FFF) | (size_t)bank << 13 : a];
        switch (a >> 8) {
        case 0x26: return meters;
        case 0x2A: { const size_t r = row[0]; return (uint8_t)((r == 5 ? inputs[5] | game.percentage : r >= 6 ? game.switches[7 - r] >> 1 : inputs[r]) & 0x7F); }
        case 0x2E: return status;
        case 0x34:
            switch (a & 0xFF) {
            case 4: return inputs[8]; case 6: return serial.status(); case 7: return serial.read();
            case 8: { uint8_t v = 0x7F; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v &= ~(1 << i); return v; }
            } return 0;
        case 0x38:
            if ((a & 0xFF) == 1) { if (card == SOUND_NEC) return (voice.idle() ? 1 : 0) | (game.sound.empty() ? 0 : 2); if (card == SOUND_OKI) return samples.ready() ? 3 : 2; }
            else if ((a & 0xFF) == 0x19 && card == SOUND_NEC_LARGE) return voice.idle();
            return 0;
        }
        return 0;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x2000) { ram[a] = v; return; } if (a >= 0x4000) { if (a >= 0x8000) { pending = false; status &= ~1; } return; }
        const uint8_t r = a & 0xFF;
        switch (a >> 8) {
        case 0x20: if (locks & 2) { if (v == 0x42) locks &= ~2; } else drive(2, v); return;                       // some boards need a certain number first
        case 0x22: if (locks & 1) { if (v == 0x46) locks &= ~1; } else drive(0, v); return;
        case 0x24: {
            const uint8_t changed = v ^ display_port; display_port = v; if (changed & 0x20) { digits.reset_line(v & 0x20); digits.clock(meters & 0x80, !(v & 0x40)); } if (changed & 0xE0) { if (changed & ~v & 0x20) matrix.reset(); display.reset_line(!(v & 0x20) == (card == SOUND_NEC_LARGE)); display.clock(v & 0x80, !(v & 0x40)); }
            for (size_t i = 0; i < 5; i++) out.lamp[0x100 + i] = v >> i & 1 ? 255 : 0; return;
        }
        case 0x26: if (locks & 4) { if (v == 0x4D) locks &= ~4; return; } if ((v ^ meters) & 0x80) digits.clock(v & 0x80, !(display_port & 0x40)); if (v) fast = true; meters = out.meters = v; return;
        case 0x28: pay(v); return;
        case 0x2A: if (r == 0) { latch[0] = v; row[0] = v & 7; } else if (r <= 2 && latch[0] & 8) lamps(r == 1 ? row[0] * 16u : 0x80 + row[1] * 16u, v); return;
        case 0x30: case 0x31: if (a & 1) { tones.write(v); if (io.write(v) & 1) { if (io.lines[0] & 0x20) dark_left = 2000; else { dark_left = 0; darken(false); } } } return;
        case 0x32: case 0x33: if (a & 1) { tones.select(v & 15); io.chosen = v & 15; } return;
        case 0x34:
            if (r == 6) serial.set(v); else if (r == 7) serial.write(v); else if (r == 8) { latch[1] = v; row[1] = v & 7; }
            else if ((r == 9 || r == 10) && latch[1] & 8) lamps(r == 9 ? 8 + row[0] * 16u : 0x88 + row[1] * 16u, v);
            return;
        case 0x36: bank = v & 3; return;
        case 0x38:
            if (r == 0) { if (card == SOUND_NEC) drive(4, v); else if (card == SOUND_OKI) samples.latch(v & 0x7F); }
            else if (r == 1 && card == SOUND_NEC) speak(v);
            else if (r == 1 && card == SOUND_OKI) { samples.channel_line(v & 8); samples.start_line(v & 1); }
            else if (r == 5) voice_bank = v & 3; else if (r == 0x19 && card == SOUND_NEC_LARGE) speak(v);
            return;
        case 0x39: drive(4, v); return;
        }
    }
    void drive(size_t first, uint8_t v) { if (reel[first].drive_bfm(v >> 4)) out.reel[first] = reel[first].shown(); if (reel[first + 1].drive_bfm(v & 15)) out.reel[first + 1] = reel[first + 1].shown(); }
    void speak(uint8_t v) {
        if (!(v & 0x80)) voice.stop(); else if (!(v & 0x40) && v & 0x3F && (card == SOUND_NEC || voice.idle())) { voice.rom = std::span<const uint8_t>(game.sound).subspan(std::min<size_t>(voice_bank * SOUND_BANK, game.sound.size())); voice.stop(); voice.play(v & 0x3F); }
    }
    void lamps(size_t first, uint8_t v) { dim.write(first, v, lamp.data()); if (!dark) std::copy_n(lamp.begin() + (long)first, 8, out.lamp.begin() + (long)first); }
    void darken(bool on) { if (dark == on) return; dark = on; if (on) std::fill_n(out.lamp.begin(), 0x100, (uint8_t)0); else std::copy(lamp.begin(), lamp.end(), out.lamp.begin()); }      // the board does this when the program stops
    void pay(uint8_t v) {
        if (v == paying) return; paying = v;
        if (!v) { if (sense[pay_slide] < 0xFF) { pay_left = 5000; pay_seen = false; } return; }
        const uint8_t slides = (uint8_t)((~io.lines[0] & 15) | (~io.lines[0] & 0xC0) >> 2); if (slides) for (pay_slide = 0; !(slides >> pay_slide & 1);) pay_slide++;
    }

    static uint8_t bus_read(void *m, uint32_t a) { return ((Scorpion1 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Scorpion1 *)m)->write(a, v); }
    static constexpr M6809Host host = { bus_read, bus_write };
    const Game &game; const uint32_t card; std::vector<uint8_t> rom; std::array<uint8_t, 0x2000> ram{}; M6809Registers cpu{}; uint8_t state = 0; std::array<Reel, 6> reel; Bd1 display{ BLINK }, digits{ BLINK }; DotBoard matrix; Acia6850 serial{ 13 }; DataPort port; SoundPorts io;
    Ay8910 tones{ CLOCK }; Oki6376 samples; Upd7759 voice; DimLamps<256> dim; std::array<uint8_t, 256> lamp{}; std::array<uint32_t, 10> sense{}; std::array<uint8_t, 2> latch{}, row{}; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; size_t pay_slide = 0, voice_bank = 0;
    int elapsed = 0, held = 0, dark_left = 0, pay_left = 0; uint8_t status = 2, locks = 7, bank = 3, display_port = 0, meters = 0, paying = 0; bool pending = false, fast = false, dark = true, pay_seen = false, matrix_busy = false;
};
}
std::unique_ptr<Machine> make_scorpion1(const Game &g) { return std::make_unique<Scorpion1>(g); }
