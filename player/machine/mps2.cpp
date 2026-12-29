/* JPM MPS2 (1983): a TMS9995 with two TMS9902 serial chips, four 8255 ports and an SN76489 for sound. The reels have a processor of their own, that gets its orders over one of the serial lines.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../../src/cpu/tms9900/tms9900.h"
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "machine.h"
#include "port8255.h"
#include "tms9902.h"
#include <algorithm>
namespace {
enum Setting { HOPPERS = 0x18, PERCENTAGE_KEY = 0x24, HAS_SPINNER = 0x5C };
constexpr int CLOCK = 1500000, MILLISECOND = CLOCK / 1000, REELS = 6;

// The processor on the reel board. Each one turns up to four reels. Orders and answers are numbers of four bits, with the address of the board in the upper bits.
class ReelBoard {
public:
    explicit ReelBoard(int board) : address((uint8_t)(0x40 << board)), first((size_t)board * 4) {}
    void reset() { *this = ReelBoard(address >> 7); }
    bool mine(uint8_t v) const { return address == 0x40 ? v & 0x40 : (v & 0xC0) == 0x80; }
    // True when an order is complete. The answer is then in reply.
    bool receive(uint8_t v, std::array<Reel, 8> &reel) {
        const uint8_t n = v & 15;
        if (left) { data.push_back(n); if (--left) return false; order(n, reel); return true; }
        count = n; data.clear(); if (v & 0x20) { order(n, reel); return true; }
        left = n * 2 + 1; return false;
    }
    bool run(int cycles, std::array<Reel, 8> &reel) {
        bool moved = false;
        for (size_t i = 0; i < 4; i++) {
            Turn &t = turn[i]; if (!t.steps) continue;
            if (!t.wait) { t.wait = time(t.speed); continue; }
            if ((t.wait -= cycles) > 0) continue;
            t.steps--; if (t.speed < 3 && t.faster) t.speed++; else if (t.steps && t.steps < 5) { t.faster = false; t.speed = std::max(0, t.speed - 1); }
            t.wait = t.steps ? std::max(1, t.wait + time(t.speed)) : 0; reel[first + i].move(t.way); moved = true;
        }
        return moved;
    }
    std::vector<uint8_t> reply;
private:
    struct Turn { int steps = 0, wait = 0, speed = 0, way = 1; bool faster = false, works = false; };
    int time(int speed) const {                                                         // cycles for a step while the reel gets faster
        static constexpr int times[6][4] = { { 40000, 20000, 10000, 5750 }, { 60416, 25000, 12500, 6150 }, { 60000, 30000, 15000, 6550 }, { 72000, 36000, 18000, 9000 }, { 84000, 42000, 21000, 10500 }, { 69000, 48000, 27500, 18750 } };
        return times[pace][std::clamp(speed, 0, 3)];
    }
    void order(uint8_t code, std::array<Reel, 8> &reel) {
        const uint8_t done = address | 0x36, more = address | 0x10; reply.clear();
        switch (code) {
        case 2: for (size_t i = 0; i < 4 && data.size() >= i * 4 + 4; i++) if (Turn &t = turn[i]; t.works) { const uint8_t *d = &data[i * 4]; t.way = d[1] & 8 ? -1 : 1; t.steps = d[2] | d[3] << 4 | d[0] << 8; if (t.steps) { t.faster = true; t.speed = 0; } } reply = { done }; return;
        case 6: for (size_t i = 0; i < 4; i++) turn[i].works = count == 4 ? data.size() > i * 2 + 1 && ((data[i * 2] | data[i * 2 + 1] << 4) == 1 || (data[i * 2] | data[i * 2 + 1] << 4) == 6) : i < 3; reply = { done }; return;
        case 7: { uint8_t moving = 0; for (size_t i = 0; i < 4; i++) moving |= (turn[i].steps != 0) << i; reply = { (uint8_t)(address | 1), (uint8_t)(more | moving), more }; return; }
        case 8: reply = { (uint8_t)(address | 4) }; for (size_t i = 0; i < 4; i++) { const int at = reel[first + i].at(); reply.push_back((uint8_t)(more | (at & 15))); reply.push_back((uint8_t)(more | (at >> 4 & 15))); } return;
        case 9: reply = { (uint8_t)(address | 1), (uint8_t)(address | 0x1F), more }; return;
        case 10: if (data.size() > 1) if (const int p = (data[0] | data[1] << 4) - 0x86; p >= 0 && p < 6) pace = (size_t)p; reply = { done }; return;
        }
    }
    uint8_t address; size_t first, pace = 0; int left = 0; uint8_t count = 0; std::vector<uint8_t> data; std::array<Turn, 4> turn{};
};

class Mps2 final : public Machine {
public:
    explicit Mps2(const Game &g) : game(g), hopper_present(!(g.setting(HOPPERS, 0x50) & 0x40)), key((uint8_t)(g.setting(PERCENTAGE_KEY) << 4)), has_spinner(g.setting(HAS_SPINNER) == 1) {
        for (const auto &f : g.roms) rom.insert(rom.end(), f.begin(), f.end()); rom.resize(0xC000, 0xFF); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup(g.reel[i], 0, 0, 3);
        hopper.coin = 100; hopper.pause = 150; line.own_clear_to_send = true;
        line.sent = [this](uint8_t v) { line.receive(v); if (!signals[4]) return; for (ReelBoard &b : boards) if (b.mine(v)) { if (b.receive(v, reel)) line.queue_up(b.reply); return; } };       // both ends share the line, so the program hears itself
        data_line.sent = [this](uint8_t v) { port.receive(v, (int64_t)now, CLOCK); };
        reset();
    }
    void reset() override {
        now = 0; line.reset(); data_line.reset(); port.reset(); hopper.drive(false); for (Port8255 &p : ports) p.reset(); for (ReelBoard &b : boards) b.reset(); chip.reset(); signals = {}; alarms = 0; asked = false; watchdog = 0; click = 0; strobe = 0; lamps_new = digit_new = got_low = got_high = false; low = {}; before = {};
        out.lamp = {}; out.meters = 0; tms9900_reset(&cpu, 1, &host, this);
    }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) budget -= step(); }
    bool coin_input(int input) const override { return input >= 0x13 && input <= 0x17; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { 2, 80, 20, 80 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0, -1, 0x12, 0x50 }; const uint32_t n = game.setting(settings[which], 0xFF); if (const int i = n == 0xFF ? usual[which] : (int)n; i >= 0) press(i, on);
    }
private:
    static Mps2 *me(void *m) { return (Mps2 *)m; }
    static const Tms9900Host host;
    enum { SPECIAL, SWITCHES, MORE, LAMPS }; enum Alarm { TEST = 8, WATCHDOG = 12 };
    int step() {
        const int cycles = std::max(1, tms9900_step(&cpu, &host, this)); now += (uint64_t)cycles; line.run(cycles); data_line.run(cycles); if (port.answers((int64_t)now)) data_line.receive(DataPort::ACKNOWLEDGE);
        for (ReelBoard &b : boards) if (b.run(cycles, reel)) for (size_t i = 0; i < REELS; i++) if (!(has_spinner && i == 4)) out.reel[i] = reel[i].shown();
        if ((ticks += cycles) >= MILLISECOND) { ticks -= MILLISECOND; hopper.tick(); }
        if (has_spinner && spinner_on && (spinner_ticks += cycles) >= 40000) { spinner_ticks = 0; spinner = (spinner + 1) % 96; out.reel[4] = spinner; }
        if (watchdog > 0 && (watchdog -= cycles) <= 0) alarms |= WATCHDOG;
        if (inputs[10] & 1) alarms |= TEST;
        if (!alarms || !signals[3]) asked = false; else if (!asked) { asked = true; tms9900_input(&cpu, 0x7F, 1, &host, this); }
        tms9900_input(&cpu, 0, line.interrupt() || data_line.interrupt(), &host, this); click = std::max(0, click - cycles);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(chip.next(1.0 / SOUND_RATE) * 24000 + (click ? 6000 : 0)));
        return cycles;
    }
    uint8_t read(uint16_t a) {
        if (a < 0xC000) return rom[a];
        if (a >= 0xE800 && a < 0xF000) return ram[a - 0xE800u];
        if (a >= 0xC010) { if (a < 0xF000 || a > 0xF0FC) strange++; return 0xFF; }
        Port8255 &p = ports[a >> 2 & 3];
        if (&p == &ports[SWITCHES]) {
            uint8_t coins = inputs[3]; if (hopper_present) coins = (uint8_t)((coins & 0x7F) | hopper.blocked << 7); if (has_spinner && spinner / 12 & 1 && !(spinner > 0x55 && spinner < 0x5B)) coins |= 0x40;
            p.in = { (uint8_t)~coins, (uint8_t)~(inputs[2] >> 3 | inputs[0] << 5), (uint8_t)~(inputs[0] >> 3 | inputs[1] << 5) };
        } else if (&p == &ports[MORE]) p.in = { (uint8_t)~(inputs[1] >> 3 | inputs[2] << 5), (uint8_t)~(!signals[3] ? 0 : !(p.lines[2] & 2) ? game.switches[0] : !(p.lines[2] & 1) ? game.switches[1] : 0), (uint8_t)(key ^ 0xF0) };
        return p.read(a);
    }
    void write(uint16_t a, uint8_t v) {
        if (a >= 0xE800 && a < 0xF000) { ram[a - 0xE800u] = v; return; }
        if (a < 0xC000 || a >= 0xC010) { if (a < 0xF000 || a > 0xF0FC) strange++; return; }
        Port8255 &p = ports[a >> 2 & 3]; p.write(a, v);
        switch (a >> 2 & 3) {
        case SPECIAL: special(p); return;
        case MORE: if (~p.lines[2] & p.changed[2] & 4) chip.write(p.lines[1]); if (p.changed[2] & 8) meters(); return;
        case LAMPS: lamps(p); return;
        }
    }
    void meters() { out.meters = (uint32_t)ports[SPECIAL].lines[2] << 1 | (ports[MORE].lines[2] >> 3 & 1); }
    void lights(size_t first, uint8_t v, size_t n) { for (size_t i = 0; i < n; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    // Heavy loads: coils that push out coins, big lamps, the hopper. They work while line 3 is low.
    void special(Port8255 &p) {
        const uint8_t x = p.lines[0], y = p.lines[1]; const bool on = !(x & 8);
        if (y != special_y || x != special_x) {
            lights(0x108, on && signals[3] ? (uint8_t)((y & 1) | (x & 7) << 1 | (y & 0x80) >> 3) : 0, 8); lights(0x110, (uint8_t)(~x >> 4 & 15), 4);
            const uint8_t v = (uint8_t)((x & 0xF0) | (on ? y >> 7 | (y & 1) << 4 | (x & 1) << 3 | (x & 2) << 1 | (x & 4) >> 1 : 0));
            if (on) spinner_on = v & 2; lights(0x100, v, 8); if (hopper_present) hopper.drive(v & 4); special_x = x; special_y = y;
        }
        if (p.written[1] && digit_new) { static constexpr uint8_t shapes[16] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F }; out.digit[strobe] = shapes[~y >> 2 & 15]; out.digit_light[strobe] = 255; digit_new = false; }
        if (p.changed[2]) meters();
    }
    // Sixteen columns of sixteen lamps. Programs dim a lamp by leaving it out every other time.
    void lamps(Port8255 &p) {
        if (p.changed[2] & 15) { strobe = p.lines[2] & 15; lamps_new = digit_new = true; got_low = got_high = false; }
        if (p.written[0] && !got_low) { low[strobe] = p.lines[0]; got_low = true; }
        if (!p.written[1]) return;
        if (!got_high) { got_high = true; high = p.lines[1]; }
        if (!lamps_new) return;
        lamps_new = false; const uint16_t v = (uint16_t)(high << 8 | p.lines[0]);
        for (size_t i = 0; i < 16; i++) { const int n = (v >> i & 1) + (before[strobe] >> i & 1); out.lamp[strobe * 16 + i] = (uint8_t)(n * 255 / 2); }
        before[strobe] = v;
    }
    bool bit(int b) {
        switch (b >> 5) {
        case 0: return data_line.read(b & 31);
        case 1: { const int n = b & 31; if (n < 4) return !(alarms >> n & 1); if (n == 6) return !line.interrupt(); if (n == 7) return !data_line.interrupt(); return false; }
        case 2: return line.read(b & 31);
        case 3: return true;
        }
        strange++; return false;
    }
    void set_bit(int b, bool v) {
        switch (b >> 5) {
        case 0: data_line.write(b & 31, v); return;
        case 1: if ((b & 7) < 4) alarms &= ~(1 << (b & 7)); return;
        case 2: line.write(b & 31, v); return;
        case 3: { const size_t n = b & 7; if (n == 0 && !v) watchdog = 1000000; if (n == 2 && v && !signals[2]) click = MILLISECOND; signals[n] = v; return; }
        }
        strange++;
    }

    const Game &game; const bool hopper_present; const uint8_t key; const bool has_spinner; std::vector<uint8_t> rom; std::array<uint8_t, 0x800> ram{}; Tms9900 cpu{}; Tms9902 line, data_line; std::array<Port8255, 4> ports; std::array<ReelBoard, 2> boards{ ReelBoard(0), ReelBoard(1) };
    std::array<Reel, 8> reel; Hopper hopper; DataPort port; Sn76489 chip{ CLOCK }; std::array<bool, 8> signals{}; std::array<uint8_t, 16> low{}; std::array<uint16_t, 16> before{}; size_t strobe = 0; uint8_t alarms = 0, high = 0, special_x = 0, special_y = 0;
    bool asked = false, lamps_new = false, digit_new = false, got_low = false, got_high = false, spinner_on = false; int watchdog = 0, click = 0, ticks = 0, spinner = 0, spinner_ticks = 0, strange = 0; uint64_t now = 0; double budget = 0, heard = 0;
};
const Tms9900Host Mps2::host = { nullptr, nullptr, [](void *m, uint32_t a) { return me(m)->read((uint16_t)a); }, [](void *m, uint32_t a, uint8_t v) { me(m)->write((uint16_t)a, v); }, [](void *m, uint32_t b) { return (uint8_t)me(m)->bit((int)b); }, [](void *m, uint32_t b, uint8_t v) { me(m)->set_bit((int)b, v); } };
}
std::unique_ptr<Machine> make_mps2(const Game &g) { return std::make_unique<Mps2>(g); }
