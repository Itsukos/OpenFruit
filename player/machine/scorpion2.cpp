/* Bell-Fruit Scorpion 2 (1991): a 6809 at 2 MHz with displays that take whole characters, a uPD7759 for speech, and a YM2413 or YMZ280B for music.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "acia6850.h"
#include "bd1.h"
#include "dataport.h"
#include "dotboard.h"
#include "machine.h"
#include "scorpionrom.h"
#include <algorithm>
#include "../../src/cpu/m6809/m6809.h"
namespace {
enum Setting { MATRIX_BUSY = 0x34, HAS_DONGLE = 0xAB };
constexpr int CLOCK = 2000000, TICK = 2048, BLINK = 10000, WATCHDOG = 250000, LOUDEST = 31; constexpr uint32_t SOUND_BANK = 0x20000;

// A box that answers to 32 bits with 32 others. The table it works with is also in the program.
class Dongle {
public:
    void find(const std::vector<uint8_t> &rom) {
        for (size_t i = 0; i + 8 <= rom.size(); i++) if (rom[i] == 0x84 && rom[i + 1] == 0x0F && rom[i + 2] == 0x10 && rom[i + 3] == 0x8E && rom[i + 6] == 0xA6 && rom[i + 7] == 0xA6) {
            const size_t at = (size_t)rom[i + 4] << 8 | rom[i + 5]; if (at + 16 <= rom.size()) { std::copy_n(rom.begin() + (long)at, 16, table.begin()); fitted = true; } return;
        }
    }
    void reset() { part = {}; at = steps = count = sent = in = out = 0; answer = 0; line = true; }
    void write(uint8_t v) {
        const bool turned = (v & 1) != line; line = v & 1; if (!turned) return;
        if (steps < ASKED) {
            in = (uint8_t)(in >> 1 | (v & 2) << 6); if (++count < 8) return; count = 0;
            const bool complete = steps == 15; for (int n = complete ? 100 : 1; n; n--) mix(); if (complete) { answer = part[0] | (uint32_t)part[1] << 8 | (uint32_t)part[2] << 16 | (uint32_t)part[3] << 24; sent = 0; }
        } else if (!count) count = 1;
        else if (count < 9) { out = (uint8_t)((answer & 1) << 1); answer >>= 1; sent++; count++; }
        else { count = 0; if (sent == 32) { part = {}; at = steps = sent = 0; } }
    }
    bool fitted = false; uint8_t out = 0;
private:
    static constexpr int ASKED = 115;
    void mix() { part[(size_t)at] ^= in; const uint8_t b = (uint8_t)(part[(size_t)at] >> 1 | part[(size_t)at] << 7), e = (uint8_t)(table[b & 15] + table[b >> 4] + (in >> 4 | in << 4)); at = (at + 1) & 3; part[(size_t)at] ^= e; steps++; }
    std::array<uint8_t, 16> table{}; std::array<uint8_t, 4> part{}; int at = 0, steps = 0, count = 0, sent = 0; uint8_t in = 0; uint32_t answer = 0; bool line = true;
};

class Scorpion2 final : public Machine {
public:
    explicit Scorpion2(const Game &g) : game(g), rom(scorpion_rom(g, true)) {
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 5);
        if (g.setting(HAS_DONGLE)) dongle.find(rom);
        voice.rom = music.rom = g.sound; matrix.rom = g.matrix_rom; if (matrix.present()) display.instead = [this](uint8_t v) { matrix.send(v); };
        turn(BACK_DOOR, false); turn(CASH_DOOR, false); reset();
    }
    void reset() override {
        now = 0; elapsed = 0; bank = 0; tick = tick_wanted = fast = false; fast_left = watchdog = busy = 0; lines = 1; meters = payout = 0; paying = false; line = 0; volume = LOUDEST; loud = true; unlock = 0; speak_left = 0; number = 0; voice_bank = 0;
        display.reset(); digits.reset(); display.reset_line(false); digits.reset_line(false); matrix.reset(); matrix_busy = false; serial.reset(); second.reset(); port.reset(); tones.reset(); music.reset(); voice.stop(); dongle.reset();
        lamp = {}; dimmed = {}; level.fill(255); dark = true; dark_left = 0; refresh();
        cpu = {}; state = 0; cpu.cc = 0x50; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1000000); budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return true; }
    CoinTimes coin_times() const override { return { 10, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x19, 0x18, 0x1A, 0xFF };
        int n = (int)game.setting(settings[which], 0xFF); if (n == 0xFF) n = usual[which]; if (n != 0xFF) press(n, on != (which == BACK_DOOR || which == CASH_DOOR));      // the contacts of the doors are closed while they are shut
    }
private:
    enum { MAIN = 0x2000, SMALL = 0x20 };                                               // there is a second small memory that keeps its contents
    int instruction() {
        if (fast) if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_FIRQ, &host, this)) return (int)t;
        if (tick && tick_wanted) if (const uint32_t t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this)) return (int)t;
        if (state & M6809_SYNCING && (fast || (tick && tick_wanted))) state &= ~M6809_SYNCING;
        if (state & (M6809_WAITING | M6809_SYNCING)) return 4;
        return (int)m6809_step(&cpu, &state, &host, this);
    }
    void devices(int cycles) {
        if ((elapsed += cycles) >= TICK) { elapsed -= TICK; line = (line + 1) & 15; tick = true; }
        if (fast_left && (fast_left -= cycles) <= 0) { fast_left = 0; fast = false; } if (busy && (busy -= cycles) < 0) busy = 0; if (watchdog && (watchdog -= cycles) <= 0) { reset(); return; }
        display.run(cycles); if (display.changed) { display.changed = false; out.letters[0] = display.shown; } digits.run(cycles); if (digits.changed) { digits.changed = false; show_as_digits(digits.shown, out); }
        if (matrix.present()) {
            matrix.run(cycles * DotBoard::CLOCK / CLOCK); if (matrix.changed) { matrix.changed = false; out.matrix = matrix.dots; }
            if (matrix.busy != matrix_busy) { matrix_busy = matrix.busy; const int n = (int)game.setting(MATRIX_BUSY, 0xFF); press(n == 0xFF ? 0x40 : n, matrix_busy); }
        }
        serial.run(cycles, [this](uint8_t v) { if (game.data_port) port.receive(v, (int64_t)now, CLOCK); }); second.run(cycles, [](uint8_t) {}); if (port.answers((int64_t)now)) serial.receive(DataPort::ACKNOWLEDGE);
        if (dark_left && (dark_left -= cycles) <= 0) { dark_left = 0; dark = true; refresh(); }
        if (speak_left && (speak_left -= cycles) <= 0) { speak_left = 0; if (number) { voice.rom = std::span<const uint8_t>(game.sound).subspan(std::min<size_t>(voice_bank * SOUND_BANK, game.sound.size())); voice.stop(); voice.play(number); } }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) {
            const double t = 1.0 / SOUND_RATE; const float v = tones.next(t) * 2.5f + music.next(t) * 1.2f + voice.next(t) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)(std::clamp((v - rest) * 24000, -32767.f, 32767.f) * (loud ? 1.f : (float)volume / LOUDEST)));
        }
    }
    uint8_t switches(size_t r) const {
        const uint8_t a = game.switches[0], b = game.switches[1], v = inputs[r] & 0x1F;
        switch (r) {
        case 0: return (uint8_t)(v | inputs[8] << 5); case 1: return (uint8_t)(v | (inputs[9] & 1) << 5 | (a & 6) << 5); case 2: return v | (a & 0xE0); case 3: return (uint8_t)(v | (b & 0x38) << 2);
        case 4: return (uint8_t)(v | (inputs[8] & 0x18) << 2); case 5: return (uint8_t)(v | (a & 0x18) << 2); case 6: return (uint8_t)(v | (b & 6) << 4 | game.percentage); case 7: return (uint8_t)(v | (b & 0xC0) >> 1 | game.percentage);
        } return v;
    }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < MAIN) return ram[a]; if (a >= 0x4000) return rom[a >= 0x6000 && a < 0x8000 ? (a & 0x1FFF) | (size_t)bank << 13 : a];
        switch (a >> 8) {
        case 0x20: { uint8_t v = 0; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v |= 1 << i; return (uint8_t)(v | (speak_left || !voice.idle() ? 0x80 : 0) | (busy || matrix.full() ? 0x40 : 0)); }
        case 0x23: if (!(a & 0xF0)) return switches(a & 15); switch (a & 0xFF) { case 0x24: return lines; case 0x29: return tick_wanted; case 0x2E: return (uint8_t)(tick | line << 3 | (lines & 1) << 7); } return 0;
        case 0x24: return serial.status(); case 0x25: return serial.read();
        case 0x30: return a & 0xF0 ? a & 15 ? music.status() : music.read() : 0;
        case 0x3C: return a == 0x3C40 && dongle.fitted ? dongle.out : ram[MAIN + (a & 0x1F)];
        case 0x3F: return a == 0x3FFE ? inputs[11] : a == 0x3FFF ? inputs[10] : 0;
        } return 0;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < MAIN) { ram[a] = v; return; } if (a >= 0x4000) { if (a >= 0x8000) tick = false; return; }
        switch (a >> 8) {
        case 0x20: case 0x21: case 0x22: { const size_t n = (a >> 8 & 3) * 2; if (reel[n].drive_bfm(v & 15)) out.reel[n] = reel[n].shown(); if (reel[n + 1].drive_bfm(v >> 4)) out.reel[n + 1] = reel[n + 1].shown(); return; }
        case 0x23: control(a & 0xFF, v); return;
        case 0x24: serial.set(v); return; case 0x25: serial.write(v); return; case 0x26: second.set(v); return; case 0x27: second.write(v); return;
        case 0x28: if (display.instead) display.instead(v); else display.byte(v); busy = 2000; return;
        case 0x29: display.reset_line(v & 1); digits.reset_line(v & 1); if (!v) matrix.reset(); return;
        case 0x2A: if (!speak_left && voice.idle()) { number = v & 0x3F; voice_bank = (lines & 2) | (size_t)v >> 7; speak_left = 4000; } return;
        case 0x2B: if (!v) { speak_left = 0; voice.stop(); } return;
        case 0x2D: if (a & 1) tones.write(v); else tones.select(v); return;
        case 0x2E: bank = v & 3; return;
        case 0x2F: digits.byte(v); return;
        case 0x30: if (a & 0xF0) { if (a & 15) music.write(v); else music.select(v); } return;
        case 0x3C: if (a == 0x3CC0) { if (dongle.fitted) dongle.write(v); } else if (a < 0x3C20) ram[MAIN + (a & 0x1F)] = v; return;
        }
    }
    void control(uint8_t r, uint8_t v) {
        if (r < 0x20) { lamp[r] = v; show_lamps(r); return; }
        switch (r) {
        case 0x20: case 0x21: case 0x22: case 0x23: { const size_t k = r & 3; if (line & 1) { if (k > 1) dimmed[line * 2u + k - 2] = v; } else dimmed[line * 2u + k] = v; return; }        // which lamps of a line can be dimmed
        case 0x24:
            if (lines & ~v & 4) volume = std::clamp(volume + (v & 8 ? 1 : -1), 0, LOUDEST);
            if ((lines ^ v) & 1) { if (v & 1) dark_left = 100; else { dark_left = 0; dark = false; refresh(); } }
            lines = v; return;
        case 0x29: tick_wanted = v; return;
        case 0x2F: for (size_t i = 0; i < 8; i++) out.lamp[0x100 + i] = v >> i & 1 ? 255 : 0; return;
        case 0x30: if (unlock == 'W') { payout = v; unlock = 0; } return;
        case 0x31: paying = v == 'M'; return;
        case 0x32: watchdog = WATCHDOG; return;
        case 0x33: v &= 0x3F; if (v == meters) return; meters = out.meters = v; if (v) { fast = true; fast_left = 0; } else fast_left = 100; return;
        case 0x36: level[line] = v; show_lamps(line * 2u); show_lamps(line * 2u + 1); return;
        case 0x37: loud = v; return;
        case 0x38: unlock = v; return;
        }
    }
    void show_lamps(size_t group) { for (size_t i = 0; i < 8; i++) out.lamp[group * 8 + i] = dark || !(lamp[group] >> i & 1) ? 0 : dimmed[group] >> i & 1 ? level[group / 2] : 255; }
    void refresh() { for (size_t i = 0; i < 32; i++) show_lamps(i); }

    static uint8_t bus_read(void *m, uint32_t a) { return ((Scorpion2 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Scorpion2 *)m)->write(a, v); }
    static constexpr M6809Host host = { bus_read, bus_write };
    const Game &game; std::vector<uint8_t> rom; std::array<uint8_t, MAIN + SMALL> ram{}; M6809Registers cpu{}; uint8_t state = 0; std::array<Reel, 6> reel; Bd1 display{ BLINK }, digits{ BLINK }; DotBoard matrix; Acia6850 serial{ 26 }, second{ 26 }; DataPort port; Dongle dongle;
    Ym2413 tones; Ymz280b music; Upd7759 voice; std::array<uint8_t, 32> lamp{}, dimmed{}; std::array<uint8_t, 16> level{}; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; size_t voice_bank = 0;
    int elapsed = 0, fast_left = 0, watchdog = 0, busy = 0, volume = LOUDEST, speak_left = 0, dark_left = 0; uint8_t bank = 0, lines = 1, meters = 0, payout = 0, unlock = 0, line = 0, number = 0; bool tick = false, tick_wanted = false, fast = false, paying = false, loud = true, dark = true, matrix_busy = false;
};
}
std::unique_ptr<Machine> make_scorpion2(const Game &g) { return std::make_unique<Scorpion2>(g); }
