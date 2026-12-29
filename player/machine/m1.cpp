/* Maygay M1A and M1B (1990): a 6809 at 2 MHz, a 68681, a 6821, two 8279 for lamps and switches, and a YM2149, a YM2413 and an MSM6376 or uPD7759 for sound.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "i8279.h"
#include "machine.h"
#include "soundports.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/pia6821.h"
#include "../../src/chips/mcs51_chip.h"
}
#include "../../src/cpu/m6809/m6809.h"
namespace {
enum Setting { HOPPERS = 0x18, COIN_MECH = 0x19, HAS_DONGLE = 0xAB };
constexpr int CLOCK = 2000000, MILLISECOND = CLOCK / 1000, MAINS_LOW = 18000, MAINS_HIGH = 1800, PATIENCE = 50000; constexpr uint32_t SOUND_BANK = 0x20000;

// A display of 70 by 21 dots with a processor of its own, a 80C52, on the second serial line. The frame is 7 times 35 bytes, and each byte has six dots.
class DotCard {
public:
    std::vector<uint8_t> rom; bool changed = false; std::array<uint8_t, 245> dots{};
    void reset() { chip = {}; chip.features = MCS51_80C52; chip.ram_top = 0xFF; chip.interrupts = 6; left = 0; data = strobes = count = 0; at = 0; next = {}; mcs51_chip_reset(&chip, &host, this); }
    void receive(uint8_t v) { chip.rx_data = v; chip.bit9 = 0; chip.rx_ready = 1; }
    bool run(int cycles) {                                                              // true when it sends a byte to the machine
        bool sent = false; for (left += cycles; left > 0;) { left -= std::max(1, (int)mcs51_chip_run(&chip, &host, this)) * 2; if (chip.sent) { chip.sent = 0; sent = true; } } return sent;
    }
    uint8_t sent() const { return chip.tx_data; }
private:
    void port(uint32_t p, uint8_t v) {
        if (p == 1) data = v;
        if (p != 3) return;
        const uint8_t up = (uint8_t)(v & ~strobes); strobes = v;
        if (up & 4 && v & 16) { count = 0; if (data >> 5 == 6) { if (next != dots) { dots = next; changed = true; } at = 0; } }       // the last row, so the frame is complete
        if (up & 32) { if (count && at < next.size()) next[at++] = data; count++; }                 // the first byte of a row only empties the shift registers
    }
    static const Mcs51ChipHost host;
    Mcs51Chip chip{}; std::array<uint8_t, 0x2000> ram{}; std::array<uint8_t, 245> next{}; size_t at = 0; int left = 0; uint8_t data = 0, strobes = 0, count = 0;
};
const Mcs51ChipHost DotCard::host = { [](void *m, uint32_t a) { const auto &r = ((DotCard *)m)->rom; return a < r.size() ? r[a] : (uint8_t)0xFF; }, [](void *, uint32_t) { return (uint8_t)0xFF; }, [](void *m, uint32_t p, uint8_t v) { ((DotCard *)m)->port(p, v); },
    [](void *m, uint32_t a) { return a < 0x2000 ? ((DotCard *)m)->ram[a] : (uint8_t)0xFF; }, [](void *m, uint32_t a, uint8_t v) { if (a < 0x2000) ((DotCard *)m)->ram[a] = v; }, [](void *, uint32_t, uint8_t) {}, [](void *, uint32_t, uint8_t) {} };

class M1 final : public Machine {
public:
    explicit M1(const Game &g) : game(g), hoppers((uint8_t)(g.setting(HOPPERS, 0x50) & 0x50)), mech(g.setting(COIN_MECH)) {
        if (!g.video_roms.empty()) card.rom = g.video_roms[0];
        load(); std::copy_n(g.memory.begin(), std::min<size_t>(g.memory.size(), RAM), memory_.begin());
        static constexpr int tabs[5][2] = { { 0, 2 }, { 2, 4 }, { 4, 6 }, { 0, 4 }, { 6, 10 } };
        for (size_t i = 0; i < reel.size(); i++) { const int t = g.reel[i].tab; reel[i].setup(g.reel[i], tabs[t >= 0 && t < 5 ? t : 0][0], tabs[t >= 0 && t < 5 ? t : 0][1], 1); }
        hopper.pause = 150; has_nec = g.sound.size() > 5 && g.sound[1] == 0x5A && g.sound[2] == 0xA5 && g.sound[3] == 0x69 && g.sound[4] == 0x55; samples.rom = g.sound; if (g.setting(HAS_DONGLE)) find_key();
        turn(BACK_DOOR, false); turn(CASH_DOOR, false); reset();                        // the contacts of the doors are closed while they are shut
    }
    void reset() override {
        now = 0; interrupts = 0; patience = 0; pia_connect(&pia, 0, &interrupts); pia_reset(&pia); duart_reset(&duart, 1); duart.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&duart);
        duart.sent[0] = { [](void *m, uint8_t v) { ((M1 *)m)->sent(v); }, this }; duart.sent[1] = { [](void *m, uint8_t v) { ((M1 *)m)->card.receive(v); }, this }; card.reset(); lamp_chips[0].reset(); lamp_chips[1].reset(); port.reset(); hopper.drive(false); tones.reset(); music.reset(); samples.reset(); samples.set_rate(16000); voice.stop(); io = {};
        display.reset_line(false); display.reset_line(true); bank = mains_allowed = fast = mains = wanted_mains = false; mains_ticks = 0; asked = false; dim = {}; out.lamp = {}; out.meters = 0; digits = 0x1FF;
        cpu = {}; state = 0; cpu.cc = 0x50; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    bool coin_input(int input) const override { return input < 5 && input != 2; }
    std::vector<uint8_t> memory() const override { return { memory_.begin(), memory_.begin() + RAM }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return true; }
    CoinTimes coin_times() const override { return { 0, 100, 5, 0 }; }
    uint8_t coin_lines(uint8_t v) const override { return (uint8_t)((mech == 1 ? 0x40 : 0) | (v & 8) >> 3 | (v & 2) << 1 | (v & 4) >> 1 | (v & 1) << 3 | (v & 0x10)); }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; const uint32_t n = game.setting(settings[which], 0xFF); if (n != 0xFF) press((int)n, on != (which == BACK_DOOR || which == CASH_DOOR));
    }
private:
    enum { RAM = 0x2000 };
    // The last file comes first, and everything ends at the end of the first 64 KB.
    void load() {
        memory_.assign(0x20000, 0xFF); size_t total = 0; for (const auto &f : game.roms) total += f.size(); size_t at = total < 0x10000 ? 0x10000 - total : 0;
        for (size_t i = game.roms.size(); i--;) { const auto &f = game.roms[i]; for (int n = f.size() < 0x10000 ? 2 : 1; n--;) { const size_t part = std::min(f.size(), memory_.size() - at); std::copy_n(f.begin(), part, memory_.begin() + (long)at); at += part; } }
        std::fill_n(memory_.begin(), RAM, (uint8_t)0);
    }
    // Some games come with a small box on the serial line that gives an answer to each number. The program contains what it needs to check that.
    void find_key() {
        const auto &m = memory_; for (size_t i = RAM; i + 0x18 < m.size(); i++) if (m[i] == 0x88 && m[i + 2] == 0xA7 && m[i + 4] == 0x44 && m[i + 0x17] == 0x89 && m[i + 0x18] == 0x54) { key = m[i + 1]; has_key = true; return; }
    }
    void sent(uint8_t v) {
        if (has_key) {
            if (v == 0xFF && !asked) { asked = true; asked_at = now; }
            else if (!asked || now - asked_at >= 50000) asked = false;
            else { asked = false; uint8_t a = v ^ key; a = (uint8_t)(a >> 4 | a << 4); int last = 0; for (int i = 0; i < 3; i++) { last = a & 1; a = (uint8_t)(last << 7 | a >> 1); } duart_receive_a(&duart, (uint8_t)(a + 0x54 + last)); return; }
        }
        if (game.data_port) port.receive(v, (int64_t)now, CLOCK);
    }
    int instruction() {
        const bool serial = duart.isr & duart.imr;
        if (wanted_mains) { wanted_mains = false; if (uint32_t t = m6809_interrupt(&cpu, &state, M6809_NMI, &host, this)) return (int)t; }
        if (fast) if (uint32_t t = m6809_interrupt(&cpu, &state, M6809_FIRQ, &host, this)) return (int)t;
        if (serial) if (uint32_t t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this)) return (int)t;
        if (state & (M6809_WAITING | M6809_SYNCING)) { if (fast || serial) state &= ~M6809_SYNCING; else return 4; }
        return (int)m6809_step(&cpu, &state, &host, this);
    }
    void devices(int cycles) {
        if (patience && (patience -= cycles) <= 0) { reset(); return; }                 // the watchdog. Programs also wait for it to start again
        if (duart.busy) duart_run(&duart, cycles);
        if (!card.rom.empty()) { if (card.run(cycles)) duart_queue_character_b(&duart, card.sent()); if (card.changed) { card.changed = false; std::copy(card.dots.begin(), card.dots.end(), out.frame.begin()); } }
        if (port.answers((int64_t)now)) duart_receive_a(&duart, DataPort::ACKNOWLEDGE);
        if ((ticks += cycles) >= MILLISECOND) { ticks -= MILLISECOND; hopper.tick(); }
        if ((mains_ticks += cycles) >= (mains ? MAINS_HIGH : MAINS_LOW)) { mains_ticks -= mains ? MAINS_HIGH : MAINS_LOW; mains = !mains; if (mains && mains_allowed) wanted_mains = true; }
        const bool r = ready(); if (r && !was_ready) fast = true; was_ready = r;
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) {
            const double t = 1.0 / SOUND_RATE; const float v = tones.next(t) * 0.5f + music.next(t) * 2.5f + (has_nec ? voice.next(t) : samples.next(t)) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f));
        }
    }
    bool ready() const { return has_nec ? voice.idle() : samples.ready(); }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < RAM) return memory_[a]; if (a >= 0x2800) return memory_[bank && a < 0xE000 ? a + 0x10000 : a];
        switch (a >> 4) {
        case 0x203: hopper_sense(); return lamp_chips[0].read(a & 1, [this](int row) { return switches(row); });
        case 0x204: return lamp_chips[1].read(a & 1, [](int) { return (uint8_t)0; });
        case 0x207: { uint8_t v = 0; for (size_t i = 0; i < 8; i++) if (reel[i].present() && !reel[i].tab()) v |= 1 << i; duart_set_inputs(&duart, v); return duart_read(&duart, a & 15); }
        case 0x20A: return pia_read(&pia, a & 3);
        case 0x20B: return (uint8_t)~io.lines[0];                                       // whether a meter takes current
        case 0x240: switch (a & 15) {
            case 4: case 6: samples.start_line(a & 2); break;
            case 8: voice.stop(); break;
            case 12: if (has_nec) fast = false; break;
            case 14: if (has_nec && voice.idle()) fast = true; break;
            } return 0;
        case 0x241: if ((a & 15) == 0) fast = false; else if ((a & 15) == 2 && ready()) fast = true; return 0;
        }
        return 0;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < RAM) { memory_[a] = v; return; }
        switch (a >> 4) {
        case 0x200: case 0x201: case 0x202: { const size_t n = (a >> 4 & 3) * 2; if (reel[n].drive_bfm(v & 15)) out.reel[n] = reel[n].shown(); if (reel[n + 1].drive_bfm(v >> 4)) out.reel[n + 1] = reel[n + 1].shown(); return; }
        case 0x203: case 0x204: { const size_t n = (a >> 4 & 7) - 3; const int place = lamp_chips[n].write(a & 1, v); if (place == 16) { for (int i = 0; i < 16; i++) lamps(n, i); } else if (place >= 0) lamps(n, place); return; }
        case 0x207: duart_write(&duart, a & 15, v); for (size_t i = 0; i < 6; i++) out.lamp[0x200 + i] = duart.outputs >> i & 1 ? 255 : 0; return;
        case 0x209: if (a & 1) { tones.select(v & 15); io.chosen = v & 15; } else { tones.write(v); if (const uint8_t turned = io.write(v)) outputs(turned); } return;
        case 0x20A: pia_write(&pia, a & 3, v); display_port(); return;
        case 0x20C: latch(a & 7, v & 1); return;
        case 0x240: if ((a & 15) == 0) music.select(v); else if ((a & 15) == 1) music.write(v); else if (has_nec && ((a & 15) == 4 || (a & 15) == 6)) { voice.rom = std::span<const uint8_t>(game.sound).subspan(std::min<size_t>(a & 2 ? SOUND_BANK : 0, game.sound.size())); voice.stop(); voice.play(v); } return;
        case 0x242: if (!(a & 15)) { samples.latch(v & 0x7F); samples.channel_line(v & 0x80); } return;
        }
    }
    uint8_t switches(int row) const {
        switch (row) {
        case 0: return (uint8_t)~game.switches[0]; case 1: return (uint8_t)~inputs[3]; case 2: return (uint8_t)~inputs[5]; case 4: return (uint8_t)~game.switches[1]; case 6: return (uint8_t)~inputs[4]; case 7: return (uint8_t)~inputs[0];
        case 3: { static constexpr uint8_t stakes[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 }; return (uint8_t)~(inputs[1] | game.jackpot << 1 | (stakes[game.stake & 15] & 12) << 3); }
        case 5: return (uint8_t)~(inputs[2] | (game.percentage & 3) | (game.percentage & 12) << 4);
        }
        return 0xFF;
    }
    void hopper_sense() { if (hoppers == 0x50) return; const uint8_t lines = hoppers == 0x40 ? 0x80 : 0x14; if (hopper.blocked) inputs[3] &= ~lines; else inputs[3] |= lines; }
    void lamps(size_t chip, int place) {
        dim.write(chip * 128 + (size_t)place * 8, lamp_chips[chip].shown(place), out.lamp.data());
    }
    void outputs(uint8_t turned) {
        if (turned & 1) { if (hoppers == 0x50) out.meters = io.lines[0] & 0x7F; else { hopper.drive(io.lines[0] & 0x40); out.meters = io.lines[0] & 0x3B; } }
        if (turned & 2) for (size_t i = 0; i < 7; i++) out.lamp[0x100 + i] = io.lines[1] >> i & 1 ? 255 : 0;
    }
    // The letters and two digits.
    void display_port() {
        const uint8_t a = pia.output[0] & pia.direction[0], b = pia.output[1] & pia.direction[1]; const uint16_t v = (uint16_t)(a | (b & 0x40) << 2);
        if (v != digits) {
            static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F };
            for (size_t i = 0; i < 2; i++) if (!(v >> (7 + i) & 1)) { out.digit[i] = shapes[v & 15]; out.digit_light[i] = 255; }
            digits = v;
        }
        display.reset_line(a & 0x40); display.clock(a & 0x20, a & 0x10); out.letters[0] = display.shown;
    }
    void latch(uint32_t n, bool on) {
        if (n == 2) { if (on && !mains_allowed && mains) wanted_mains = true; mains_allowed = on; } else if (n == 4) out.lamp[0x206] = on ? 255 : 0; else if (n == 5) { if (!on) patience = PATIENCE; } else if (n == 6) bank = on;
    }

    static uint8_t bus_read(void *m, uint32_t a) { return ((M1 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((M1 *)m)->write(a, v); }
    static constexpr M6809Host host = { bus_read, bus_write };
    const Game &game; const uint8_t hoppers; const uint32_t mech; std::vector<uint8_t> memory_; M6809Registers cpu{}; uint8_t state = 0; Duart68681 duart{}; Pia6821 pia{}; uint32_t interrupts = 0; std::array<I8279, 2> lamp_chips; std::array<Reel, 10> reel; LetterDisplay display; Hopper hopper; DataPort port; SoundPorts io;
    Ay8910 tones{ CLOCK }; Ym2413 music; Oki6376 samples; Upd7759 voice; DimLamps<256> dim; DotCard card; uint64_t now = 0, asked_at = 0; uint16_t digits = 0x1FF; uint8_t key = 0; float rest = 0; double budget = 0, heard = 0; int ticks = 0, mains_ticks = 0, patience = 0;
    bool has_nec = false, has_key = false, asked = false, bank = false, mains_allowed = false, mains = false, wanted_mains = false, fast = false, was_ready = true;
};
}
std::unique_ptr<Machine> make_m1(const Game &g) { return std::make_unique<M1>(g); }
