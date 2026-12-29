/* JPM SRU (1978) and System 80 (1980), two boards with a TMS9980. The SRU has nothing else than its memory. The System 80 has a TMS9902 serial chip and an AY-3-8910 for sound. Every light, coil and digit has an output line of its own, and each game connected them in another way: the layout has a table of what is where.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../../src/cpu/tms9900/tms9900.h"
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "machine.h"
#include "tms9902.h"
#include <algorithm>
namespace {
enum Setting { COIN_SENSOR = 0x10, TONE_PITCH = 0x67, PERCENTAGE_KEY = 0x24, OLD_LINES = 0x25, LINES = 0x9C };
constexpr int CLOCK = 2500000, MILLISECOND = CLOCK / 1000, REELS = 4;

// What an output line does. The numbers are those of a layout.
struct Line { enum { LAMP, NOTHING, METER, COIN_COIL, DATA_A, DATA_B, STROBE_A, STROBE_B, SPEAKER, HOPPER, SHARED, SHARED_DATA, SHARED_NUMBER, SHARED_OFF, REEL, SHIFT, SHIFT_DATA, SHIFT_SHOW, LAMP_TOO, COIN_COIL_LAMP, ROM_HALF }; uint8_t does = LAMP, number = 0; };
using Lines = std::array<Line, 512>;
Lines lines_of(const Game &g) {
    Lines r{}; const auto &all = g.layout.machine; auto t = all.find(LINES); const bool old = t == all.end(); if (old) t = all.find(OLD_LINES);
    if (t != all.end()) for (size_t i = 0; i < r.size() && i * 2 + 1 < t->second.size(); i++) { Line &l = r[i]; l.does = t->second[i * 2]; l.number = t->second[i * 2 + 1]; if (old && (l.does == Line::COIN_COIL || l.does == Line::COIN_COIL_LAMP)) l.number++; }
    return r;
}
void put(uint8_t &to, int bit, bool v) { to = (uint8_t)((to & ~(1 << bit)) | v << bit); }
uint8_t mirrored(uint8_t v) { v = (uint8_t)(v >> 4 | v << 4); v = (uint8_t)((v & 0xCC) >> 2 | (v & 0x33) << 2); return (uint8_t)((v & 0xAA) >> 1 | (v & 0x55) << 1); }
constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F, 0, 0, 0, 0, 0xB4, 0 };                 // of numbers on a display with seven segments
struct Stepper {                                                                        // four coils for each reel. They get their current when the last one of a reel is written
    std::array<Reel, REELS> reel; uint16_t coils = 0, before = 0;
    void write(size_t n, bool v, Outputs &out) {
        const size_t b = n & 15; coils = (uint16_t)((coils & ~(1 << b)) | v << b); if ((n & 3) != 3 || coils == before) return;
        before = coils; for (size_t i = 0; i < REELS; i++) if (reel[i].drive(mirrored((uint8_t)(coils >> i * 4 & 15)) >> 4)) out.reel[i] = reel[i].shown();
    }
    uint8_t sensors(uint8_t v) const { for (size_t i = 0; i < REELS; i++) if (reel[i].present()) v = (uint8_t)((v & ~(1 << i)) | !reel[i].tab() << i); return v; }        // low while a sensor sees its tab
};

class System80 final : public Machine {
public:
    explicit System80(const Game &g) : game(g), lines(lines_of(g)), keys((uint8_t)(g.setting(PERCENTAGE_KEY) << 4 | g.switches[2])), coin_sensor((int)g.setting(COIN_SENSOR, 0xFF)) {
        for (const auto &f : g.roms) rom.insert(rom.end(), f.begin(), f.end()); two_halves = rom.size() == 0x4000; rom.resize(0x10000); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < REELS; i++) steppers.reel[i].setup_usual(g.reel[i], 7);
        hopper.coin = 100; hopper.pause = 150; serial.sent = [this](uint8_t v) { port.receive(v, (int64_t)now, CLOCK); };
        reset();
    }
    void reset() override {
        now = 0; serial.reset(); port.reset(); hopper.drive(false); chip.reset(); lamps = {}; out.lamp = {}; out.meters = 0; data_a = data_b = sound_data = sound_lines = alarms = 0; fast = slow = upper = false; shift = {}; shift_in = {}; speaker = {}; fast_time = slow_time = 0;
        tms9900_input(&cpu, 7, 0, &host, this); tms9900_reset(&cpu, 0, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) budget -= step(); }
    bool coin_input(int input) const override { return input >= 0x11 && input <= 0x17; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 2, 100, 100, 0 }; }
    void turn(Switch which, bool on) override { static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const uint32_t n = game.setting(settings[which], 0xFF); n != 0xFF) press((int)n, on); }
private:
    static System80 *me(void *m) { return (System80 *)m; }
    static const Tms9900Host host;
    enum Alarm { FAST = 1, SLOW = 2, SERIAL = 4 };
    int step() {
        const int cycles = std::max(1, tms9900_step(&cpu, &host, this)); now += (uint64_t)cycles; serial.run(cycles); if (port.answers((int64_t)now) && game.data_port) serial.receive(DataPort::ACKNOWLEDGE);
        if ((ticks += cycles) >= MILLISECOND) { ticks -= MILLISECOND; hopper.tick(); for (size_t i = 0; i < lines.size(); i++) out.lamp[i] = lamps[i].shown(now); }
        if (serial.interrupt()) alarms |= SERIAL; else if (alarms & SERIAL) { alarms &= ~SERIAL; tms9900_input(&cpu, 5, 0, &host, this); }
        if ((fast_time += cycles) >= 0x400) { fast_time -= 0x400; if (fast) alarms |= FAST; }
        if ((slow_time += cycles) >= 25000) { slow_time -= 25000; if (slow) alarms |= SLOW; }
        if (alarms) tms9900_input(&cpu, alarms & FAST ? 3 : alarms & SLOW ? 4 : 5, 1, &host, this);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(chip.next(1.0 / SOUND_RATE) * 20000 + (speaker[0] ? 4000 : 0) + (speaker[1] ? 8000 : 0)));
        return cycles;
    }
    // The program's own memory is at the end of what the CPU can reach. The file for it starts at 3000.
    uint8_t read(uint32_t a) {
        if (a < 0x3800) return rom[a + (a >= 0x2000 && two_halves && upper ? 0x1000 : 0)];
        if (a < 0x4000) return ram[a - 0x3000];
        strange++; return 0xFF;
    }
    void write(uint32_t a, uint8_t v) { if (a >= 0x3800 && a < 0x4000) ram[a - 0x3000] = v; else if (a >= 0x4000) strange++; }
    bool bit(int n) {
        switch (n >> 5 & 15) {
        case 0: {
            uint8_t v = inputs[(size_t)(n >> 3 & 3)];
            if (n < 8) v = steppers.sensors(v);
            return n == coin_sensor ? hopper.sees(false) : v >> (n & 7) & 1;
        }
        case 1: return n < 0x28 ? keys >> (n & 7) & 1 : n < 0x30 ? game.switches[0] >> (n & 7) & 1 : true;
        case 15: return serial.read(n & 31);
        }
        return true;
    }
    void set_bit(int n, bool v) {
        if (n == 0x50) { fast = v; if (!v) silence(FAST, 3); return; }
        if (n == 0x51) { slow = v; if (!v) silence(SLOW, 4); return; }
        if (n == 0x52 || n == 0x53) return;
        if ((n & 0xF1E0) == 0x1E0) { serial.write(n & 31, v); return; }
        if ((n & 0xF1E0) == 0x140) { sound_bit(n & 31, v); return; }
        output((size_t)(n & 0x1FF), v);
    }
    void silence(uint8_t alarm, uint32_t level) { if (alarms & alarm) { alarms &= ~alarm; tms9900_input(&cpu, level, 0, &host, this); } }
    void sound_bit(int n, bool v) {
        if (n < 8) { put(sound_data, n, v); return; }
        if (n > 10) return;
        put(sound_lines, n - 8, v);
        switch (sound_lines) { case 1: case 4: case 7: chip.select(sound_data & 15); break; case 6: chip.write(sound_data); break; }
    }
    void output(size_t n, bool v) {
        const Line l = lines[n]; const int bit = l.number & 7; const bool turned = v != (l.number >> 3 & 1);
        switch (l.does) {
        case Line::LAMP: case Line::LAMP_TOO: case Line::COIN_COIL_LAMP: lamps[n].set(v, now); return;
        case Line::METER: if (l.number && l.number <= 16) out.meters = (out.meters & ~(1u << (l.number - 1))) | (uint32_t)v << (l.number - 1); return;
        case Line::DATA_A: put(data_a, bit, turned); return;
        case Line::DATA_B: put(data_b, bit, turned); return;
        case Line::STROBE_A: if (v) digit(l.number, (uint8_t)~data_a); return;
        case Line::STROBE_B: if (v) digit(l.number, shapes[data_b & 15]); return;
        case Line::SPEAKER: if (l.number < 2) speaker[l.number] = v; return;
        case Line::HOPPER: hopper.drive(v, false); return;
        case Line::REEL: steppers.write(n, v, out); return;
        case Line::SHIFT: if (v) for (size_t i = 0; i < 2; i++) { const size_t k = (size_t)bit * 2 + i; shift[k] = (uint8_t)(shift[k] >> 1 | shift_in[k] << 7); } return;
        case Line::SHIFT_DATA: shift_in[l.number & 15] = !v; return;
        case Line::SHIFT_SHOW: if (v) for (size_t i = 0; i < 8; i++) if (shift[(size_t)bit * 2 + 1] >> i & 1) digit(7 - i, mirrored(shift[(size_t)bit * 2])); return;
        case Line::ROM_HALF: upper = !v; return;
        }
    }
    void digit(size_t n, uint8_t v) { out.digit[n] = v; out.digit_light[n] = 255; }

    const Game &game; const Lines lines; const uint8_t keys; const int coin_sensor; std::vector<uint8_t> rom; bool two_halves = false; std::array<uint8_t, 0x1000> ram{}; Tms9900 cpu{}; Tms9902 serial; DataPort port; Ay8910 chip{ CLOCK / 2.0 };
    Stepper steppers; Hopper hopper; std::array<SwitchedLamp, 512> lamps; std::array<uint8_t, 16> shift{}; std::array<bool, 16> shift_in{}; std::array<bool, 2> speaker{}; uint8_t data_a = 0, data_b = 0, sound_data = 0, sound_lines = 0, alarms = 0; bool fast = false, slow = false, upper = false;
    int fast_time = 0, slow_time = 0, ticks = 0, strange = 0; uint64_t now = 0; double budget = 0, heard = 0;
};

class Sru final : public Machine {
public:
    explicit Sru(const Game &g) : game(g), lines(lines_of(g)), memory_map(0x10000) {
        size_t at = 0; for (const auto &f : g.roms) { std::copy_n(f.begin(), std::min(f.size(), memory_map.size() - at), memory_map.begin() + (ptrdiff_t)at); at += f.size(); if (at == RAM || at == KEPT) at += KILOBYTE; }
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), KILOBYTE), memory_map.begin() + KEPT); for (size_t i = 0; i < REELS; i++) steppers.reel[i].setup_usual(g.reel[i], -5);
        const double resistance = 5400 + 47.0 * (100 - (int)g.setting(TONE_PITCH, 50)); static constexpr double volts[7] = { 6.764, 7.309, 7.848, 8.39, 8.926, 9.412, 10 };
        for (size_t i = 0; i < 7; i++) half_wave[i] = volts[i] < 10 ? (int)(CLOCK / 2 * resistance * 2.2e-6 / (2 * (10 - volts[i]))) : 0;
        reset();
    }
    void reset() override {
        now = 0; lamps = {}; out.lamp = {}; out.meters = 0; data_a = data_b = alarms = sound_lines = shared = 0; fast = slow = shared_data = level = false; fast_time = slow_time = 0; wave = wave_left = half_wave[0];
        tms9900_input(&cpu, 7, 0, &host, this); tms9900_reset(&cpu, 0, &host, this); for (size_t i = 0; i < 0x40; i++) output(i, false);
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) budget -= step(); }
    bool coin_input(int input) const override { return input >= 0x14 && input <= 0x17; }
    std::vector<uint8_t> memory() const override { return { memory_map.begin() + KEPT, memory_map.begin() + KEPT + KILOBYTE }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 2, 100, 100, 0 }; }
    void turn(Switch which, bool on) override { static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const uint32_t n = game.setting(settings[which], 0xFF); n != 0xFF) press((int)n, on); }
private:
    static constexpr int CLOCK = 1500000, LAMPS = 0x140; static constexpr size_t KILOBYTE = 0x400, RAM = 0xC00, KEPT = 0x1400;
    static Sru *me(void *m) { return (Sru *)m; }
    static const Tms9900Host host; enum Alarm { FAST = 1, SLOW = 2 };
    int step() {
        const int cycles = std::max(1, tms9900_step(&cpu, &host, this)); now += (uint64_t)cycles;
        if (wave_left > 0 && (wave_left -= cycles) <= 0) { level = !level; wave_left = wave ? wave_left + wave : 0; if (!wave) level = true; }
        if ((ticks += cycles) >= CLOCK / 1000) { ticks -= CLOCK / 1000; for (size_t i = 0; i < LAMPS; i++) out.lamp[i] = lamps[i].shown(now); }
        if ((fast_time += cycles) > 0x2004) { fast_time -= 0x2004; if (fast) alarms |= FAST; }
        if ((slow_time += cycles) > 15000) { slow_time -= 15000; if (slow) alarms |= SLOW; }
        if (alarms) tms9900_input(&cpu, alarms & FAST ? 3 : 4, 1, &host, this);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back(wave && level ? 12000 : 0);
        return cycles;
    }
    uint8_t read(uint32_t a) { if (a >= 0x3000) strange++; return memory_map[a & 0xFFFF]; }
    void write(uint32_t a, uint8_t v) { if ((a >= RAM && a < RAM + KILOBYTE) || (a >= KEPT && a < KEPT + KILOBYTE)) memory_map[a] = v; else strange++; }
    bool bit(int n) const {
        if (!(n & 0x1E0)) { const uint8_t v = inputs[(size_t)(n >> 3 & 3)]; return (n >> 3 & 3 ? v : steppers.sensors(v)) >> (n & 7) & 1; }
        return n >= 0x30 && n < 0x38 ? inputs[4] >> (n & 7) & 1 : true;
    }
    void set_bit(int n, bool v) {
        if (n < 0x38 || n > 0x3F) { output((size_t)(n & 0x1FF), v); return; }
        if (n == 0x3E) { if (!v && slow) silence(SLOW); slow = v; return; }
        if (n == 0x3F) { if (!v && fast) silence(FAST); fast = v; return; }
        put(sound_lines, n - 0x38, v); if (n != 0x3D) return;
        size_t tone = 6; for (size_t i = 0; i < 6; i++) if (sound_lines == (1 << i) - 1) tone = i;                  // a row of resistors that makes the voltage for the tone
        wave = half_wave[tone]; if (wave_left < 1) wave_left = wave;
    }
    void silence(uint8_t alarm) { alarms &= ~alarm; tms9900_input(&cpu, 3, 0, &host, this); }
    void output(size_t n, bool v) {
        const Line l = lines[n]; const int bit = l.number & 7;
        switch (l.does) {
        case Line::LAMP: case Line::LAMP_TOO: if (n < LAMPS) lamps[n].set(v, now); return;
        case Line::METER: if (l.number) out.meters = (out.meters & ~(1u << (l.number - 1 & 7))) | (uint32_t)v << (l.number - 1 & 7); return;
        case Line::DATA_A: if (l.number < 8) put(data_a, l.number, v); return;
        case Line::DATA_B: put(data_b, bit, v != (l.number >> 3 & 1)); return;
        case Line::STROBE_A: if (v) digit(l.number, (uint8_t)~data_a); return;
        case Line::STROBE_B: if (v) digit(l.number, shapes[data_b & 15]); return;
        case Line::REEL: steppers.write(n, v, out); return;
        // A chip with up to 64 more lines. The program tells it a number and a level, and then to do it.
        case Line::SHARED: if (v) if (const size_t to = 0x40u + shared; lines[to & 0x1FF].does != Line::SHARED) output(to & 0x1FF, shared_data); return;
        case Line::SHARED_DATA: shared_data = !v; return;
        case Line::SHARED_NUMBER: put(shared, bit, !v); return;
        case Line::SHARED_OFF: for (size_t i = 0x40; i < 0x80; i++) if (lines[i].does != Line::SHARED_OFF) output(i, false); return;
        }
    }
    void digit(size_t n, uint8_t v) { out.digit[n] = v; out.digit_light[n] = 255; }

    const Game &game; const Lines lines; std::vector<uint8_t> memory_map; Tms9900 cpu{}; Stepper steppers; std::array<SwitchedLamp, LAMPS> lamps; std::array<int, 7> half_wave{}; uint8_t data_a = 0, data_b = 0, alarms = 0, sound_lines = 0, shared = 0; bool fast = false, slow = false, shared_data = false, level = false;
    int fast_time = 0, slow_time = 0, ticks = 0, wave = 0, wave_left = 0, strange = 0; uint64_t now = 0; double budget = 0, heard = 0;
};
const Tms9900Host System80::host = { [](void *m, uint32_t a) { return (uint16_t)(me(m)->read(a) << 8 | me(m)->read(a + 1)); }, [](void *m, uint32_t a, uint16_t v) { me(m)->write(a, (uint8_t)(v >> 8)); me(m)->write(a + 1, (uint8_t)v); }, [](void *m, uint32_t a) { return me(m)->read(a); }, [](void *m, uint32_t a, uint8_t v) { me(m)->write(a, v); }, [](void *m, uint32_t b) { return (uint8_t)me(m)->bit((int)b); }, [](void *m, uint32_t b, uint8_t v) { me(m)->set_bit((int)b, v); } };
const Tms9900Host Sru::host = { [](void *m, uint32_t a) { return (uint16_t)(me(m)->read(a) << 8 | me(m)->read(a + 1)); }, [](void *m, uint32_t a, uint16_t v) { me(m)->write(a, (uint8_t)(v >> 8)); me(m)->write(a + 1, (uint8_t)v); }, [](void *m, uint32_t a) { return me(m)->read(a); }, [](void *m, uint32_t a, uint8_t v) { me(m)->write(a, v); }, [](void *m, uint32_t b) { return (uint8_t)me(m)->bit((int)b); }, [](void *m, uint32_t b, uint8_t v) { me(m)->set_bit((int)b, v); } };
}
std::unique_ptr<Machine> make_system80(const Game &g) { return std::make_unique<System80>(g); }
std::unique_ptr<Machine> make_sru(const Game &g) { return std::make_unique<Sru>(g); }
