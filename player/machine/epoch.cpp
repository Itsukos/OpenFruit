/* Maygay Epoch (1996): a Hitachi H8/3002 with its own timers and serial ports, a gate array for everything else, and a YMZ280B for sound.
   The gate array flashes and dims lamps and digits by itself. The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "machine.h"
#include "dataport.h"
#include "dot_font.h"
#include "secmeter.h"
#include <algorithm>
#include <ctime>
#include "../../src/cpu/h8/h8.h"
extern "C" {
#include "../../src/chips/h8_3002.h"
}
namespace {
enum Setting { REEL_BOARD = 0x30, HOPPER = 0x32, LAMP_TEST = 0x48 };
constexpr int CLOCK = 16000000, MILLISECOND = CLOCK / 1000, TENTH = 160000, LEVELS = 2500, HOPPER_COIN = 40, HOPPER_PAUSE = 150;
constexpr uint8_t reversed(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) r = (uint8_t)(r << 1 | (v >> i & 1)); return r; }

// Lamps or digits. Each has a byte: 1 on, 2 to 8 which of six groups it flashes with (0: none), 40 dim, 80 lit in the other half of the flashing.
struct Flashing {
    struct Group { std::array<int, 2> time{}; int left = 0; bool second = false; }; std::array<Group, 7> group{}; std::array<uint8_t, 512> set{}; uint8_t dim = 255;
    void times(size_t n, uint16_t v) { if (n >= 6) return; static constexpr auto unit = [](int t) { return (t == 1 ? 2 : t) * 12; }; group[n + 1].time = { unit(v & 0xFF), unit(v >> 8) }; }
    uint8_t light(size_t n) const { const uint8_t v = set[n]; const size_t g = std::min(v >> 1 & 7, 6); if (!(v & 1) || (g && group[g].second == (bool)(v & 0x80))) return 0; return v & 0x40 ? dim : 255; }
    bool tick() { bool any = false; for (size_t i = 1; i < 7; i++) if (Group &g = group[i]; --g.left < 0) { g.second = !g.second; g.left = g.time[g.second]; any |= g.time[0] || g.time[1]; } return any; }
};
// A display of sixteen letters of 5 by 7 dots. Eight letters can be made by the program.
class DotLetters {
public:
    void reset() { *this = {}; text.fill(0x20); changed = true; }
    void command(uint8_t v) {                                                           // the first byte after the display is chosen
        kind = v >> 4; left = 0;
        switch (kind) {
        case 1: case 3: at = v & 15; break;
        case 2: own_at = v & 7; column = 0; left = 5; break;
        case 5: level = (uint8_t)((v - 1) & 7); changed = true; break;
        case 6: letters = v & 15 ? (v & 15u) + 8 : 16; break;
        case 7: if (!(v & 15) || (v & 15) == 1) { blank = v & 1; changed = true; } break;
        }
    }
    bool more() const { return kind == 1 || kind == 2 || kind == 3; }                    // whether the next bytes belong to the command
    void data(uint8_t v) {
        if (left) { own[own_at][column++] = v; changed = true; if (!--left) { own_at = (own_at + 1) & 7; column = 0; } return; }
        if (kind == 1) { text[at] = v; changed = true; } else if (kind == 3) { v &= 15; mark[at] = v == 1 ? '.' : v == 3 ? ',' : 0; changed = true; } else return;
        if (++at >= letters) at = 0;
    }
    Letters shown() const {
        static constexpr uint8_t light[8] = { 5, 6, 7, 9, 12, 17, 23, 31 }; Letters l; l.has_dots = true; l.brightness = light[level];
        for (size_t i = 0; i < 16 && !blank; i++) {
            const uint8_t c = text[i]; const uint8_t *from = c < 16 ? own[c & 7].data() : c >= 0x20 && c < 0x80 ? DOT_FONT[c - 0x20] : nullptr;
            l.text[i] = (uint32_t)(c < 16 ? '*' : c) | (uint32_t)mark[i] << 8; if (from) for (size_t k = 0; k < 5; k++) l.dots[i * 6 + k] = (uint8_t)(reversed(from[k]) & 0xFE); l.dots[i * 6 + 5] = mark[i] == '.' ? 1 : mark[i] ? 2 : 0;
        }
        return l;
    }
    bool changed = false;
private:
    std::array<uint8_t, 16> text{}, mark{}; std::array<std::array<uint8_t, 5>, 8> own{}; int kind = 0, left = 0; size_t letters = 16, at = 0, own_at = 0, column = 0; uint8_t level = 7; bool blank = false;
};
// A clock on two lines. A command of eight bits, then six bytes with the time, plain numbers. The highest bit is first.
class Clock {
public:
    bool out = false;
    void lines(bool clock, bool data) {
        if (clock != level && clock) { out = answer & 0x80; answer = (uint8_t)(answer << 1); }
        else if (clock != level) {
            if (++sent == 8) { sent = 0; if (left) { left--; answer = reply[at++]; } }
            shift = (uint8_t)(shift << 1 | data); if (++got == 8) { got = 0; command(shift); }
        }
        level = clock;
    }
private:
    void command(uint8_t v) {
        if (skip) { skip--; return; }
        if (v == 0xFE) skip = 6;                                                        // sets the clock. Ours is that of the computer
        if (v < 0xF9 || v > 0xFD || (v > 0xFA && v < 0xFD)) return;
        reply = { 59, 39, 20, 12, 27, 7 }; if (v == 0xFD) { std::time_t t = std::time(nullptr); if (const std::tm *n = std::localtime(&t)) reply = { (uint8_t)std::min(n->tm_sec, 59), (uint8_t)n->tm_min, (uint8_t)n->tm_hour, (uint8_t)n->tm_mday, (uint8_t)((n->tm_mon + 1) | 0x10), (uint8_t)(n->tm_year % 100) }; }
        at = 1; left = 5; answer = reply[0]; sent = 0;
    }
    bool level = false; uint8_t answer = 0, shift = 0; int sent = 0, got = 0, left = 0, skip = 0; size_t at = 0; std::array<uint8_t, 6> reply{};
};
struct Hopper {                                                                         // a motor, and the sensor of the coins that fall out
    bool on = false, coin = false, held = false; int wait = 0;
    void drive(bool run, bool hold) { held = hold; if (run && !on) wait = HOPPER_PAUSE; if (!run && !coin) wait = 0; on = run; }
    void drive_or_stop(bool run, bool stop) { if (stop) { on = coin = false; wait = 0; held = run; } else if (run) { if (!on) wait = 80; on = true; held = false; } }
    void tick() { if (!wait || --wait) return; coin = !coin; wait = coin ? HOPPER_COIN : on ? HOPPER_PAUSE : 0; }
    bool gap() const { return !(held || on) || coin; } bool seen() const { return !held && on && coin; }
};

class Epoch final : public Machine {
public:
    explicit Epoch(const Game &g) : game(g) {
        for (size_t k = 0; k < g.roms.size(); k++) { const auto &f = g.roms[k]; if (g.roms.size() == 1) { rom = f; break; } const size_t base = k / 2 * 2 * g.roms[0].size(); if (rom.size() < base + 2 * f.size()) rom.resize(base + 2 * f.size(), 0xFF); for (size_t i = 0; i < f.size(); i++) rom[base + 2 * i + (k & 1)] = f[i]; }
        if (rom.size() < 0x1000) rom.resize(0x1000, 0xFF);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        six_reels = g.setting(REEL_BOARD, 3) == 6; hopper_kind = (int)g.setting(HOPPER); lamp_test = g.setting(LAMP_TEST); sounds.rom = g.sound; out.lights = LIGHTS;
        for (size_t i = 0; i < 10; i++) { ReelSetup s = g.reel[i]; s.inverted = !s.inverted; reel[i].setup_usual(s, 5); }      // the sensors see the tab the other way round
        turn(BACK_DOOR, false); turn(CASH_DOOR, false); reset();
    }
    void reset() override {
        chip = {}; h8_chip_reset(&chip); registers = {}; flags = 0x80; pc = (uint32_t)(read16(0) << 16 | read16(2)) & 0xFFFFFF;
        control = 0x48; status = running = irq_mask = 0; sizes = 0; mode = 0; in_size = out_size = 0x40; ports = {}; ports.c9 = 0x80; lines = 0xFF; strobe = 0xFF; command_next = false; frame_ready = {}; chosen_frame = 0;
        display = {}; dots.reset(); clock = {}; sec = {}; port.reset(); sounds.reset(); hopper = {}; lamps = {}; digits = {}; reel_wait = level_left = 0; long_a = long_b = second = tick_part = 0; second_on = false; mux = 0; out.meters = 0; show_all();
        for (size_t i = 0; i < 10; i++) if (reel[i].present()) out.reel[i] = reel[i].shown();
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) budget -= step(); }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 2, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int tags[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x18, 0x27, 0x25, 0xFF };
        int n = (int)game.setting(tags[which], 0xFF); if (n == 0xFF) n = usual[which]; if (n != 0xFF) press(n, on != (which == BACK_DOOR || which == CASH_DOOR));     // the contacts of the doors are closed while they are shut
    }
private:
    static constexpr int LIGHTS = 1024; static constexpr uint32_t RAM = 0xFE0000, RAM_END = 0xFF0000;
    static Epoch *me(void *m) { return (Epoch *)m; }

    int step() {
        if (chip.watchdog_reset) reset();
        H8State s = { registers.data(), pc, flags, chip.one_mask, 0, 0, 0 }; int time = 0; bool sleeps = asleep && !chip.no_interrupt;
        if (chip.interrupt < 0x80 && !chip.no_interrupt) {
            const bool all = !(flags & 0x80), high = !chip.one_mask && !(flags & 0x40) && chip.interrupt < 0x40;
            if (all || high || chip.interrupt == 7) { time = h8_interrupt(&s, chip.interrupt & 0x3F, &cpu_host, this); sleeps = false; }
        }
        if (sleeps) time = 6; else { chip.pc = s.pc; time += h8_step(&s, &cpu_host, this); pc = chip.pc = s.pc; flags = s.flags; chip.no_interrupt = s.no_interrupt; asleep = s.asleep; strange += s.unknown; }
        h8_chip_run(&chip, time); devices(time); return time;
    }
    void devices(int time) {
        now += (uint64_t)time;
        if (sounds.interrupt()) raise(2);
        if (mode & 4 && (level_left -= time) <= 0) { level_left += LEVELS; raise(0x20); if (mux != mux_shown) { mux_shown = mux; for (size_t i = 0; i < 8; i++) out.lamp[0x208 + i] = mux >> i & 1 ? 0 : 255; } }
        if ((long_a += time) >= TENTH) { long_a -= TENTH; raise(0x80); if (const size_t f = chosen_frame; frame_ready[f]) { frame_ready[f] = false; show_frame(f); } }
        if ((long_b += time) >= TENTH) { long_b -= TENTH; raise(8); }
        if (const uint8_t w = running & irq_mask) h8_chip_line(&chip, w & 1 ? 4 : 5);
        running = 0;
        for (tick_part += time; tick_part >= MILLISECOND; tick_part -= MILLISECOND) { for (Hopper &h : hopper) h.tick(); if (lamps.tick()) show_lamps(); if (digits.tick()) show_digits(); }
        if ((second += time) >= 3000) { second -= 3000; second_on = !second_on; }
        if (reel_wait > 0 && (reel_wait -= time) <= 0) turn_reels();
        out.letters[0] = display.shown;
        if (dots.changed) { dots.changed = false; out.letters[1] = dots.shown(); }
        for (size_t i = 0; i < 2; i++) if (chip.serial.sent_ready[i]) { chip.serial.sent_ready[i] = 0; if (!i && game.data_port && chip.serial.rate[0] <= 2400) port.receive(chip.serial.sent[0], (int64_t)now, CLOCK); }
        if (port.answers((int64_t)now)) h8_serial_receive(&chip.serial, DataPort::ACKNOWLEDGE, 0);
        for (heard += time; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(std::clamp(sounds.next(1. / SOUND_RATE), -1.f, 1.f) * 30000));
    }
    void raise(uint8_t bit) { status |= bit; running |= bit; }

    /* The memory outside the processor. */
    uint8_t read8(uint32_t a) {
        if (a < rom.size()) return rom[a];
        if (a >= RAM && a < RAM_END) {
            const uint32_t o = a - RAM; if (o == 0x121A) return game.switches[1]; if (o == 0x121B) return game.switches[0];
            if (o >= 0xC00 && o < 0xE00) return ram[o] = o <= 0xC00 + in_size && (o & 15) < 8 ? input(o & 7) : 0;
            return ram[o];
        }
        switch (a) {
        case 0xFFFC00: return sounds.read(); case 0xFFFC02: return sounds.status();
        case 0xFFFF10: return control; case 0xFFFF11: return serial_control; case 0xFFFF12: return sizes; case 0xFFFF13: return mode; case 0xFFFF14: return irq_mask; case 0xFFFF15: return status; case 0xFFFF1B: return 3;
        }
        return 0;
    }
    uint16_t read16(uint32_t a) {
        a &= 0xFFFFFE; if (a + 1 < rom.size()) return (uint16_t)(rom[a] << 8 | rom[a + 1]);
        if (a >= RAM && a < RAM_END) return (uint16_t)(ram[a - RAM] << 8 | ram[a - RAM + 1]);      // like the original: the gate array only answers bytes
        return 0;
    }
    uint8_t input(uint32_t n) {
        switch (n) {
        case 0: return inputs[0];
        case 1: return (uint8_t)(inputs[1] | (lamp_test ? 0 : 0x80));
        case 2: return (uint8_t)(inputs[2] | 1 | (game.jackpot & 3) << 6);
        case 3: if (mux & 1) return (uint8_t)((game.stake & 4) | inputs[7]); return (uint8_t)(reversed((uint8_t)game.percentage) & 0xF0) | inputs[5] | (uint8_t)((game.stake & 1) << 3 | (game.stake & 2) << 1 | (game.jackpot & 12) >> 2);
        case 4: { unsigned t = 0; for (size_t i = 0; i < 8; i++) if (reel[i].present() ? reel[i].tab() : six_reels) t |= 1u << i; return (uint8_t)(six_reels ? t << 2 : t << 4); }
        case 5: {
            uint8_t v = 0; switch (hopper_kind) { case 0: case 2: v = (uint8_t)(!hopper[0].gap() | !hopper[1].gap() << 1); break; case 1: case 3: v = hopper[0].seen(); break; case 4: v = !hopper[0].seen(); break; }
            return (uint8_t)(v | 0x40 | inputs[6]);
        }
        case 6: return inputs[4];
        default: return inputs[3];
        }
    }
    void write8(uint32_t a, uint8_t v) {
        if (a >= RAM && a < RAM_END) { const uint32_t o = a - RAM; const uint8_t changed = ram[o] ^ v; ram[o] = v; if (o < 0x121C) board(o, v, changed); return; }
        switch (a) {
        case 0xFFFC00: sounds.select(v); return; case 0xFFFC02: sounds.write(v); return;
        case 0xFFFF10: control = v; return; case 0xFFFF11: serial_control = v; return; case 0xFFFF12: sizes = v; in_size = 0x40u << (v >> 4 & 7); out_size = 0x40u << (v & 7); return;
        case 0xFFFF13: set_mode(v); return; case 0xFFFF14: irq_mask = v; return; case 0xFFFF15: status &= (uint8_t)~(v & 0xEF); return;
        }
    }
    void write16(uint32_t a, uint16_t v) {
        a &= 0xFFFFFE; if (a < RAM || a >= RAM_END) return;
        const uint32_t o = a - RAM; ram[o] = (uint8_t)(v >> 8); ram[o + 1] = (uint8_t)v;
        if (o >= 0x1200 && o < 0x120C) lamps.times((o - 0x1200) / 2, v); else if (o >= 0x120C && o < 0x1218) digits.times((o - 0x120C) / 2, v);
    }
    void set_mode(uint8_t v) {
        const uint8_t changed = mode ^ v;
        if (changed == 0x40) { chosen_frame = v & 0x40 ? 1 : 0; if (frame_ready[chosen_frame]) { frame_ready[chosen_frame] = false; show_frame(chosen_frame); } }
        if (changed == 0x80) frame_ready[chosen_frame] = true;
        if (changed & 4 && !(v & 4)) { dots.reset(); display = {}; lamps.set = {}; digits.set = {}; show_all(); }
        mode = v;
    }
    void show_frame(size_t f) { std::copy_n(ram.begin() + (std::ptrdiff_t)(f * 0x400), 0x400, out.frame.begin()); out.frame_turned = mode & 0x20; }

    void board(uint32_t o, uint8_t v, uint8_t changed) {
        if (o < 0x400) { frame_ready[0] |= changed != 0; return; } if (o < 0x800) { frame_ready[1] |= changed != 0; return; }
        if (o < 0xA00) { if (changed) { lamps.set[o - 0x800] = v; out.lamp[o - 0x800] = lamps.light(o - 0x800); } return; }
        if (o < 0xC00) { if (changed) { digits.set[o - 0xA00] = v; show_digit(o - 0xA00); } return; }
        if (o == 0x1218) { static constexpr uint8_t level[8] = { 40, 70, 100, 130, 160, 190, 220, 255 }; lamps.dim = level[v & 7]; show_lamps(); return; }
        if (o == 0x1219) { static constexpr uint8_t level[8] = { 0, 36, 72, 108, 144, 180, 216, 255 }; digits.dim = level[v & 7]; show_digits(); return; }
        if (o < 0x1000 || o >= 0x1000 + out_size || o >= 0x1200) return;
        switch ((o - 0x1000) & (out_size - 1)) {
        case 0: letter = v; return;
        case 1: for (size_t i = 0; i < 3; i++) out.lamp[0x200 + i] = v >> (3 + i) & 1 ? 255 : 0; letter_lines(v); return;
        case 2: mux = v; return;
        case 4: if (six_reels) latch = v; else if (v != reels[0]) { reels[0] = v; if (v) reel_wait = 1000; } return;
        case 5:
            if (!six_reels) { if (v != reels[1]) { reels[1] = v; if (v) reel_wait = 1000; } return; }
            if ((latch_line ^ v) & 0x10 && (v & 15 || latch)) { uint8_t *to = v & 0x10 ? &reels[0] : &reels[2]; if (to[0] != latch || to[1] != (v & 15)) reel_wait = 3500; to[0] = latch; to[1] = v & 15; }
            latch_line = v; return;
        case 6: out.meters = v & 15; return;
        case 7:
            if (!changed) return;
            switch (hopper_kind) {
            case 0: hopper[0].drive(v & 0x40, v & 0x20); hopper[1].drive(v & 0x80, v & 0x20); return;
            case 1: hopper[0].drive_or_stop(v & 8, v & 2); return;
            case 2: hopper[0].drive(v & 0x40, false); hopper[1].drive(v & 0x80, false); return;
            case 3: hopper[0].drive(v & 0x40, false); return;
            case 4: hopper[0].drive_or_stop(v & 0x40, v & 2); return;
            } return;
        }
    }
    // Two kinds of display share these lines. Bit 1 is high for the first kind. For the other one it chooses the display, and the first byte after that is a command.
    void letter_lines(uint8_t v) {
        const uint8_t change = strobe ^ v; strobe = v; if (change & 2) command_next = !(v & 2); if (!(change & 1)) return;
        const uint8_t turned = reversed(letter);
        if (command_next) { dots.command(turned); if (dots.more()) command_next = false; } else if (v & 2) display.byte(letter); else dots.data(turned);
    }
    void turn_reels() {
        reel_wait = 0; const uint8_t coils[6] = { reels[0], (uint8_t)(reels[0] >> 4), reels[1], (uint8_t)(six_reels ? reels[2] : reels[1] >> 4), (uint8_t)(reels[2] >> 4), reels[3] };
        for (size_t i = 0; i < (six_reels ? 6u : 4u); i++) if (reel[i].drive_bfm(coils[i] & 15)) out.reel[i] = reel[i].shown();
    }
    void show_lamps() { for (size_t i = 0; i < 512; i++) out.lamp[i] = lamps.light(i); } void show_digits() { for (size_t i = 0; i < 512; i++) show_digit(i); } void show_all() { show_lamps(); show_digits(); }
    void show_digit(size_t n) {                                                         // sixteen digits next to each other, a line of the memory for each segment
        const uint8_t light = digits.light(n); out.lamp[LIGHTS + n] = light; const size_t d = (n & 15) + (n >> 7) * 16; const uint32_t bit = 1u << (n >> 4 & 7);
        if (light) { out.digit[d] |= bit; out.digit_light[d] = light; } else out.digit[d] &= ~bit;
    }

    /* Ports of the processor: the clock and the electronic counter. */
    uint8_t read_port(uint32_t a) {
        switch (a) {
        case 0xFFFFC9: case 0xFFFFD1: case 0xFFFFD4: return 0xFF;
        case 0xFFFFCB: return ports.cb | 0x80;
        case 0xFFFFCF: return (uint8_t)((ports.cf & 0xFB) | (clock.out ? 4 : 0));
        case 0xFFFFD3: return (uint8_t)((ports.d3 & 0xF7) | (second_on ? 8 : 0));
        case 0xFFFFD6: return (uint8_t)((sec.answer ? 0x10 & ~ports.d4 : 0) | (ports.d4 & ports.d6));
        }
        return 0;
    }
    void write_port(uint32_t a, uint8_t v) {
        switch (a) {
        case 0xFFFFC9: ports.c9 = v; break; case 0xFFFFCB: ports.cb = v; break; case 0xFFFFD4: ports.d4 = v; break; case 0xFFFFD6: ports.d6 = v; break;
        case 0xFFFFCF: ports.cf = v; return; case 0xFFFFD3: ports.d3 = v; clock.lines(v & 2, v & 4); return; default: return;
        }
        // A line is what the program sends if its direction is out. If not, resistors keep it high.
        const uint8_t next = (uint8_t)((((ports.c9 & ports.cb) | (~ports.c9 & 6)) & 6) << 5 | (ports.d4 & ports.d6 & 0x3F) | (~ports.d4 & 0x21)), changed = next ^ lines; lines = next;
        if (changed & 0x80) sec.on(next & 0x80); if (changed & 0x20) sec.clock(next & 0x40, next & 0x20, now); if (changed & 1 && !(next & 1)) dots.reset();
    }

    static uint8_t in8(void *m, uint32_t a) { return h8_chip_read8(&me(m)->chip, a, &chip_host, m); } static uint16_t in16(void *m, uint32_t a) { return h8_chip_read16(&me(m)->chip, a, &chip_host, m); }
    static void out8(void *m, uint32_t a, uint8_t v) { h8_chip_write8(&me(m)->chip, a, v, &chip_host, m); } static void out16(void *m, uint32_t a, uint16_t v) { h8_chip_write16(&me(m)->chip, a, v, &chip_host, m); }
    static const H8Host cpu_host; static const H8ChipHost chip_host;
    const Game game; std::vector<uint8_t> rom; std::array<uint8_t, 0x10000> ram{}; H8Chip chip{}; std::array<uint32_t, 8> registers{}; uint32_t pc = 0; uint8_t flags = 0; bool asleep = false; uint64_t now = 0; double budget = 0, heard = 0; int strange = 0;
    std::array<Reel, 10> reel; LetterDisplay display; DotLetters dots; Clock clock; SecMeter sec; DataPort port; Ymz280b sounds; std::array<Hopper, 2> hopper; Flashing lamps, digits;
    struct { uint8_t c9 = 0, cb = 0, cf = 0, d3 = 0, d4 = 0, d6 = 0; } ports; bool six_reels = false, lamp_test = false, second_on = false, command_next = false; int hopper_kind = 0;
    uint8_t control = 0, serial_control = 0, sizes = 0, mode = 0, irq_mask = 0, status = 0, running = 0, lines = 0, strobe = 0, letter = 0, mux = 0, mux_shown = 0, latch = 0, latch_line = 0; uint32_t in_size = 0x40, out_size = 0x40; std::array<uint8_t, 4> reels{};
    std::array<bool, 2> frame_ready{}; size_t chosen_frame = 0; int reel_wait = 0, level_left = 0, long_a = 0, long_b = 0, second = 0, tick_part = 0;
};
const H8ChipHost Epoch::chip_host = { [](void *m, uint32_t a) { return me(m)->read8(a); }, [](void *m, uint32_t a) { return me(m)->read16(a); }, [](void *m, uint32_t a, uint8_t v) { me(m)->write8(a, v); }, [](void *m, uint32_t a, uint16_t v) { me(m)->write16(a, v); },
    [](void *m, uint32_t a) { return me(m)->read_port(a); }, [](void *m, uint32_t a, uint8_t v) { me(m)->write_port(a, v); } };
const H8Host Epoch::cpu_host = { [](void *m, uint32_t a) { return me(m)->read16(a); }, in8, in16, out8, out16 };
}
std::unique_ptr<Machine> make_epoch(const Game &game) { return std::make_unique<Epoch>(game); }
