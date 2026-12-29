/* Electrocoin's board of the Bar X games: a Z80 at 4 MHz that switches everything through 25 output ports, and a serial chip with a line for data and one for a security device.
   The hardware's behaviour, the messages of the security device and the numbers of a layout's settings are those of MFME. MFME also knows a sound board with a second Z80. No game that we saw has the files for it, so it is not here. */
#include "../../src/cpu/z80/z80.h"
#include "dataport.h"
#include "hopper.h"
#include "machine.h"
#include <algorithm>
#include <deque>
#include <functional>
namespace {
enum Setting { SECURITY_KEY = 5, DIGITS_TOGETHER = 0x66, HOPPER_MOTOR = 0x84, HOPPER_SENSOR, SECOND_MOTOR = 0x8D, SECOND_SENSOR };
constexpr int CLOCK = 4000000, REELS = 4, TICK = 2500, ALARM = 0x2000, WATCHDOG = 250000, NONE = 0xFF;

// Intel 8251, a serial port.
class Uart8251 {
public:
    std::function<void(uint8_t)> sent; bool device = false;                             // device: the line of the security device is chosen
    void reset() { state = MODE; status = 0; command = 0; sending = receiving = 0; out_full = false; queue.clear(); device = false; }
    uint8_t read(bool control) { if (control) return (uint8_t)(status | device << 7); status &= ~READY; return in; }
    void write(bool control, uint8_t v) {
        if (!control) { if (status & EMPTY) { out = v; out_full = true; status &= ~(EMPTY | IDLE); } return; }
        switch (state) {
        case MODE: {
            static constexpr int divide[4] = { 0, 1, 16, 64 }; state = v & 3 ? COMMAND : SYNC_1; both = !(v & 0x80); if (!(v & 3)) return;
            character = CLOCK / (2457600 / divide[v & 3] / 128) * ((v >> 6 & 1) + (v >> 7) + (v >> 4 & 1) + (v >> 2 & 3) + 6); return;
        }
        case SYNC_1: state = both ? SYNC_2 : COMMAND; return;
        case SYNC_2: state = COMMAND; return;
        case COMMAND:
            if (v & 0x40) { reset(); return; }
            if (command & 2 && !(v & 2)) device = true;
            if (v & 0x10) status &= ~0x38; command = v; if (!(v & 1)) status &= ~EMPTY; else if (!out_full) status |= EMPTY; return;
        }
    }
    void receive(uint8_t v) { if (!(command & 4) || queue.size() > 15) return; if (queue.empty()) receiving = character; queue.push_back(v); }
    void run(int cycles) {
        if (sending) { if ((sending -= cycles) <= 0) { sending = 0; if (!out_full) status |= IDLE; if (sent) sent(shift); } }
        else if (out_full && command & 1) { shift = out; out_full = false; sending = character; status |= EMPTY; }
        if (queue.empty() || (receiving -= cycles) > 0) return;
        if (status & READY) status |= OVERRUN; status |= READY; in = queue.front(); queue.pop_front(); receiving += character; if (queue.empty()) device = false;
    }
private:
    enum State { MODE, SYNC_1, SYNC_2, COMMAND } state = MODE; enum { EMPTY = 1, READY = 2, IDLE = 4, OVERRUN = 0x10 };
    uint8_t status = 0, command = 0, in = 0, out = 0, shift = 0; int character = 40000, sending = 0, receiving = 0; bool out_full = false, both = false; std::deque<uint8_t> queue;
};

class Electrocoin final : public Machine {
public:
    explicit Electrocoin(const Game &g) : game(g), together(g.setting(DIGITS_TOGETHER)), motor{ (int)g.setting(HOPPER_MOTOR, NONE), (int)g.setting(SECOND_MOTOR, NONE) }, sensor{ (int)g.setting(HOPPER_SENSOR, NONE), (int)g.setting(SECOND_SENSOR, NONE) } {
        for (const auto &f : g.roms) rom.insert(rom.end(), f.begin(), f.end());
        rom.resize(0x8000, 0xFF); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], 0);
        for (Hopper &h : hopper) { h.coin = 100; h.pause = 150; }
        if (const auto k = g.layout.machine.find(SECURITY_KEY); k != g.layout.machine.end() && !k->second.empty()) known_key = k->second[0];
        serial.sent = [this](uint8_t v) { if (serial.device) security(v); else { find_key(v); if (game.data_port) port.receive(v, (int64_t)now, CLOCK); } };
        reset();
    }
    void reset() override {
        now = 0; cpu = {}; cpu.sp = 0xF000; hidden = {}; serial.reset(); port.reset(); for (Hopper &h : hopper) h.drive(false, false); latch = {}; out.lamp = {}; out.digit = {}; out.meters = 0;
        left = right = 0; alarm = second_alarm = false; watchdog = alarm_time = payout_wait = key_wait = 0; asked = heard = 0; key = known_key ? (uint8_t)(known_key - 1) : 0;
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = std::max(1, instruction()); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 50, 0 }; }
    void turn(Switch which, bool on) override { static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const uint32_t n = game.setting(settings[which], NONE); n != NONE) press((int)n, on); }
private:
    int instruction() {
        if (alarm && cpu.iff1 && !hidden.after_ei) { alarm = false; if (const uint32_t t = z80_interrupt(&cpu, &hidden, second_alarm ? 0xE4 : 0xE0, &host, this)) return (int)t; }
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        if ((alarm_time += cycles) >= ALARM) { alarm_time -= ALARM; second_alarm = !second_alarm; alarm = true; }
        serial.run(cycles); if (port.answers((int64_t)now) && game.data_port) serial.receive(DataPort::ACKNOWLEDGE);
        if ((tick += cycles) >= TICK) { tick -= TICK; for (Hopper &h : hopper) h.tick(); if (key_wait && !--key_wait) { known_key = key; key--; } }
        if (payout_wait && (payout_wait -= cycles) <= 0) { payout_wait = 0; lamps(0x40, latch[8] & 0xF0); }
        if (watchdog && (watchdog -= cycles) <= 0) { const auto kept = ram; reset(); ram = kept; }
        for (rest += cycles; rest >= CLOCK / (double)SOUND_RATE; rest -= CLOCK / (double)SOUND_RATE) sound.push_back(0);
    }
    // The security device has a number that belongs to the game. When it is not known, each attempt gets the next one. It must be right if the program does not ask again.
    void find_key(uint8_t v) {
        if (heard == 0) heard = v == 0x7E; else if (heard == 1) { if (v == 1) heard = 2; } else if (v == 0x7F) { heard = 0; if (!++key) key = 1; if (key == 6 || key == 15) key++; key_wait = 2400; serial.receive(key); }
    }
    void security(uint8_t v) {
        if (v == 0x3A || v == 0x81) { chance = chance * 1103515245 + 12345; serial.receive((uint8_t)(chance >> 16)); }
        else if (v == 0xBE) { serial.receive(asked < 2 ? 0x3F : 0); if (++asked > 0x20) asked = 0; }
        else if (v == 0xE7) { serial.receive(1); asked = 0; } else if ((v & 0xF0) == 0x10) { serial.receive(3); serial.receive(3); }
    }
    void lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void digit(size_t n, uint8_t v) { out.digit[n] = v; out.digit_light[n] = 255; }
    static uint8_t segments(uint8_t v) { uint8_t r = v & 0x88; for (int i = 0; i < 7; i++) if (i != 3 && v >> i & 1) r |= (uint8_t)(1 << (6 - i)); return r; }
    uint8_t in(uint8_t p) {
        if (p > 7) { strange++; return 0xFF; }
        uint8_t v = inputs[p]; const uint8_t d = game.switches[0]; int s = 0; for (size_t i = 0; i < REELS; i++) if (reel[i].present()) s |= reel[i].tab() << i;
        switch (p) {
        case 1: v = (uint8_t)((v & 0xF0) | (s & 8) >> 2 | (s & 5) | (s & 2) << 2); break;
        case 4: v = (uint8_t)((v & 0xFC) | d >> 7 | (d >> 4 & 2)); break; case 5: v = (uint8_t)((v & 0xFC) | (d >> 2 & 2) | (d >> 6 & 1)); break;
        case 6: v = (uint8_t)((v & 0xFC) | (d >> 1 & 2) | (d >> 4 & 1)); break; case 7: v = (uint8_t)((v & 0xFC) | (d & 1) << 1 | (d >> 1 & 1)); break;
        }
        for (size_t i = 0; i < 2; i++) if (sensor[i] != NONE && sensor[i] >> 3 == p) v |= (uint8_t)(hopper[i].sees(false) << (sensor[i] & 7));
        return (uint8_t)~v;
    }
    void write_port(uint8_t p, uint8_t v) {
        static constexpr uint8_t chosen[16] = { 0, 1, 2, 0, 3, 0, 0, 0, 4 }; p &= 31; const uint8_t before = latch[p]; latch[p] = v; const size_t first = (size_t)p * 8;
        switch (p) {
        case 0: case 1: case 2: case 3: if (reel[p].drive(v & 15)) out.reel[p] = reel[p].shown(); for (size_t i = 4; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; break;
        case 8: if (const size_t n = chosen[v & 15]) { digit(n - 1, left); if (together) digit(n + 3, right); } if ((before ^ v) & 0xF0) payout_wait = v & 0xF0 ? 1 : 1000; break;
        case 10: case 11: break;                                                        // for the sound board
        case 12: if (!together) { if (const size_t n = chosen[v & 3]) digit(n + 3, right); lamps(first, v & 0xFC); } else lamps(first, v & 0xCC); break;
        case 13: right = segments(v); break; case 15: left = segments(v); break;
        case 16: out.meters = v; lamps(first, v); break;
        case 24: watchdog = WATCHDOG; break;
        default: if (p < 24) lamps(first, v); else strange++;
        }
        for (size_t i = 0; i < 2; i++) if (motor[i] != NONE && motor[i] >> 3 == p) hopper[i].drive(v >> (motor[i] & 7) & 1, false);
    }
    static uint8_t bus_read(void *m, uint32_t a) { Electrocoin &e = *(Electrocoin *)m; a &= 0xFFFF; if (a < 0x8000) return e.rom[a]; if (a < 0xA000) return e.ram[a - 0x8000]; if (a < 0xA002) return e.serial.read(a & 1); e.strange++; return 0; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { Electrocoin &e = *(Electrocoin *)m; a &= 0xFFFF; if (a >= 0x8000 && a < 0xA000) e.ram[a - 0x8000] = v; else if (a >= 0xA000 && a < 0xA002) e.serial.write(a & 1, v); else e.strange++; }
    static uint8_t bus_in(void *m, uint32_t p) { return ((Electrocoin *)m)->in((uint8_t)p); }
    static void bus_out(void *m, uint32_t p, uint8_t v) { ((Electrocoin *)m)->write_port((uint8_t)p, v); }
    static void nothing(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, nothing, nothing };

    const Game &game; const uint32_t together; const std::array<int, 2> motor, sensor; std::vector<uint8_t> rom; std::array<uint8_t, 0x2000> ram{}; Z80Registers cpu{}; Z80Hidden hidden{}; Uart8251 serial; DataPort port;
    std::array<Reel, REELS> reel; std::array<Hopper, 2> hopper; std::array<uint8_t, 32> latch{}; uint8_t left = 0, right = 0, key = 0, known_key = 0, asked = 0, heard = 0; bool alarm = false, second_alarm = false;
    int watchdog = 0, alarm_time = 0, tick = 0, payout_wait = 0, key_wait = 0, strange = 0; uint32_t chance = 1; uint64_t now = 0; double budget = 0, rest = 0;
};
}
std::unique_ptr<Machine> make_electrocoin(const Game &g) { return std::make_unique<Electrocoin>(g); }
