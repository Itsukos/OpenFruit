/* Ace's spACE board: an HD6303Y at 8 MHz (2 million cycles a second), a 6821, two AY-3-8910, and a controller for four reels that understands messages. Later games add a board with an OKI MSM6376, a letter display and more reels.
   The hardware's behaviour, where everything is connected, the times of the reel controller and the numbers of a layout's settings are those of MFME. */
#include "../../src/cpu/m6800/m6800.h"
extern "C" {
#include "../../src/chips/hd6303.h"
#include "../../src/chips/pia6821.h"
}
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "machine.h"
namespace {
enum Setting { SECURITY_DATA = 5, MORE_REELS = 0x42, HAS_KEY_CHIP = 0x86 };
enum MoreReels { STEPS_AT_ONCE = 1, STEPS_BY_REGISTER };                                // how reels 4 and 5 are connected
constexpr int CLOCK = 2000000, REELS = 6, NONE = 0xFF, WATCHDOG = 100000, FRAME_TIME = 0x24B8, KEY_TICK = 20000;

// Turns four reels by itself, slower at the start and the end. Messages are nibbles: the length, a command, data and a checksum.
class ReelController {
public:
    explicit ReelController(std::array<Reel, REELS> &r) : reel(r) {}
    void reset() { busy = false; count = answers = 0; for (Motor &m : motor) { const int size = m.size, stops = m.stops; m = {}; m.size = size; m.stops = stops; } }
    void start() { busy = true; count = 0; remaining = 0; }
    void write(uint8_t v) {
        if (!busy) return; uint8_t &b = message[(size_t)std::min(count / 2 + 1, 31)];
        if (!(count & 1)) { b = v >> 4; if (!count) { remaining = (b + 2) & 15; sum = 0; } }
        else { b = (uint8_t)((b & 15) | (v & 0xF0)); if (--remaining) sum += b; else if (!sum) sum = 0xFF; }
        count++; if (remaining) return;
        busy = false; const size_t n = (size_t)count / 2; if (n < 32 && message[n] == sum) obey();
    }
    uint8_t read() { if (!answers) return 0; const uint8_t b = answer[(size_t)out / 2], v = out & 1 ? b & 0xF0 : (uint8_t)(b << 4); out++; answers--; return v; }
    bool run(int cycles) {                                                              // true when a reel moved
        bool moved = false; for (size_t i = 0; i < 4; i++) if (Motor &m = motor[i]; m.wait && (m.wait -= cycles) <= 0) { m.wait = 0; step(i); moved = true; } return moved;
    }
private:
    struct Motor { int left = 0, way = 1, wait = 0, mode = 0, at = 0, size = 2, shift = 0, stops = 16; };
    enum Mode { SHAKE, TURN, SHORT_TURN };
    void coils(size_t i, int phase) { static constexpr uint8_t c[8] = { 1, 3, 2, 6, 4, 12, 8, 9 }; reel[i].drive(c[phase & 7]); }
    void step(size_t i) {
        static constexpr int faster[5] = { 57000, 48000, 36000, 45000, 24000 }, slower[5] = { 48000, 48000, 48000, 48000, 57000 }, brief[4] = { 36000, 51000, 39000, 51000 }, forth[4] = { 2, -1, 1, 1 }, back[4] = { -2, 1, -1, -1 };
        static constexpr uint8_t shake[7] = { 1, 2, 4, 8, 3, 6, 12 }; Motor &m = motor[i]; const int phase = reel[i].at() & 7; const size_t at = (size_t)std::clamp(m.at, 0, 6);
        if (m.mode == SHAKE) { reel[i].drive(shake[at]); if (++m.at < 7) m.wait = 320999; else m.left = 0; }
        else if (m.mode == TURN) {
            const int by = m.left < 2 ? 1 : m.size; if (m.left > 0) { coils(i, phase + m.way * by); m.left -= by; }
            if (m.left > 6) { m.wait = faster[std::min<size_t>(at, 4)]; if (m.at < 4) m.at++; } else if (m.left > 0) { m.wait = slower[std::min<size_t>(at, 4)]; m.at--; }
        } else {
            const size_t k = std::min<size_t>(at, 3); coils(i, phase + (m.way < 1 ? back[k] : forth[k])); m.wait = brief[k]; if (k) m.left--; if (m.at < 3) m.at++; else m.at--; if (m.left == 1) m.wait = 120000; else if (!m.left) m.wait = 0;
        }
    }
    void turn(size_t i, int steps, int wait, int way) { Motor &m = motor[i]; m.left = steps; m.way = way; m.mode = steps == 8 || steps == 6 || m.size == 1 ? SHORT_TURN : TURN; m.wait = wait; m.at = 0; }
    void obey() {
        answer = {}; answer[0] = sum; int length = 8; const uint8_t command = message[1] >> 4, *data = &message[2];
        auto number = [&](size_t i) { return (data[i * 2] & 0x7F) << 8 | data[i * 2 + 1]; };
        switch (command) {
        case 1: for (size_t i = 0; i < 4; i++) if (const int n = number(i)) turn(i, n * 2, 9064, data[i * 2] & 0x80 ? -1 : 1); break;
        case 2: for (Motor &m : motor) m.stops = 16; motor[3].stops = data[0] == 0x62 ? 12 : 16; break;
        case 4: for (size_t i = 0; i < 4; i++) answer[2 + i] = (uint8_t)(reel[i].at() ? reel[i].at() >> 1 : 0x30); length = 14; break;
        case 8: for (size_t i = 0; i < 4; i++) { const int n = (number(i) & 0xFFF) * 2 % 96, at = reel[i].at(); motor[i].shift = n % (96 / motor[i].stops); if (data[i * 2] & 0x80) turn(i, (at - n + 192) % 96, 36000, -1); else turn(i, (96 - at + n + 96) % 96, 36000, 1); } break;
        case 9: for (size_t i = 0; i < 4; i++) if (motor[i].left) answer[2] |= (uint8_t)(1 << i); break;
        case 12: if (const int size = (uint8_t)(data[1] * 2)) for (size_t i = 0; i < 4; i++) if (data[0] >> i & 1) { Motor &m = motor[i]; m.left = (size - (reel[i].at() - m.shift + 96) % 96 % size) % size; if (!m.left) m.wait = 0; } break;
        case 15: if (!data[0]) answer[2] = 0x10; else if (data[0] == 2) for (Motor &m : motor) { m.wait = 27000; m.left = 7; m.at = 0; m.mode = SHAKE; } else if (data[0] == 7) for (Motor &m : motor) m.size = data[1] ? 1 : 2; break;
        }
        answer[1] = (uint8_t)((message[1] & 0xF0) + (length - 6) / 2); uint8_t total = 0; const size_t last = (size_t)(length - 2) / 2; for (size_t i = 1; i < last; i++) total += answer[i];
        answer[last] = total; answers = length; out = 0;
    }
    std::array<Reel, REELS> &reel; std::array<Motor, 4> motor; std::array<uint8_t, 32> message{}; std::array<uint8_t, 8> answer{}; bool busy = false; int count = 0, remaining = 0, answers = 0, out = 0; uint8_t sum = 0;
};

// A chip with the game's security data. It sends 22 bytes again and again, on five lines.
struct KeyChip {
    std::array<uint8_t, 22> data{}; uint8_t lines = 0x80; int state = 0, at = 0, ones = 0; uint8_t bits = 0, sum = 0;
    void reset() { lines = 0x80; state = at = ones = 0; bits = sum = 0; }
    void bit(bool v) { lines ^= 0x40; lines = (uint8_t)((lines & ~0x30) | (v ? 0x10 : 0x20)); }
    void tick() {
        const bool last = at >= (int)data.size();
        switch (state) {
        case 2: lines &= 0x7F; break; case 3: lines |= 0x80; break; case 4: lines |= 0x40; at = 0; sum = 0; break;
        case 5: ones = 0; bits = last ? 0x3F : (uint8_t)at; break;
        case 12: if (last) bits = (uint8_t)-sum; else { bits = data[(size_t)at]; sum += bits; } break;
        case 21: bit(!(ones & 1)); break; case 22: bit(true); break;
        case 23: state = ++at < 23 ? 4 : 0; break;
        default: if (state > 5 && state < 21) { bit(bits & 1); ones += bits & 1; bits >>= 1; }
        }
        state++;
    }
};

class Space final : public Machine {
public:
    explicit Space(const Game &g) : game(g), more_reels(g.setting(MORE_REELS)), has_key(g.setting(HAS_KEY_CHIP)), controller(reel) {
        std::vector<uint8_t> all; for (size_t i = g.roms.size(); i--;) all.insert(all.end(), g.roms[i].begin(), g.roms[i].end());       // the last file has the lowest place, and the first one ends at the top
        const size_t n = std::min<size_t>(all.size(), 0x10000); std::copy_n(all.begin(), n, rom.end() - (std::ptrdiff_t)n); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], 0);
        for (Hopper &h : hopper) { h.coin = 50; h.pause = 250; } for (size_t i = 0; i < key.data.size(); i++) key.data[i] = (uint8_t)(g.setting(SECURITY_DATA, 0, (int)i / 4) >> i % 4 * 8);
        samples.rom = g.sound; pia_connect(&pia, 0, nullptr); reset();
    }
    void reset() override {
        now = 0; hd6303_reset(&chip); pia_reset(&pia); display = {}; for (Ay8910 &t : tones) t.reset(); controller.reset(); for (Hopper &h : hopper) h.drive(false, false); samples.reset(); samples.set_rate(16000); port.reset(); key.reset();
        shift_a = shift_b = in_a = in_b = latched_b = in_c = 0; registers = {}; chosen_register = 0; expects_data = open = false; first_lamps = true; more_lamps = false; row = 0; lamps_low = lamps_high = bus = 0; light = {}; out.lamp = {}; out.digit = {}; out.meters = 0;
        waiting = stop = overtime = clock_enabled = lock_test = false; watchdog = frame_wait = clock_time = key_time = millisecond = busy_wait = 0; says_wait = {}; pia_set_cb1(&pia, 1); m6800_reset(&cpu, &host, this);
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = std::max(1, instruction()); budget -= cycles; now += (uint64_t)cycles; devices(cycles); }
        for (size_t i = 0; i < REELS; i++) out.reel[i] = reel[i].shown(); out.letters[0] = display.shown;
        for (size_t i = 0; i < 16; i++) { const uint8_t v = (uint8_t)(display.shown.text[i] & 63); static constexpr uint8_t numbers[10] = { 0x3F, 6, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 7, 0x7F, 0x6F }; const uint8_t d = (uint8_t)((v >= '0' && v <= '9' ? numbers[v - '0'] : 0) | (display.shown.text[i] >> 8 == '.' ? 0x80 : 0)); out.digit[0x20 + i] = d; out.digit_light[0x20 + i] = 255; }
    }
    bool coin_input(int input) const override { return input == 0x23 || input == 0x25 || input == 0x27; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x20, 0x21, NONE, NONE }; uint32_t n = game.setting(settings[which], NONE); if (n == NONE) n = (uint32_t)usual[which]; if (n != NONE) press((int)n, on);
    }
private:
    int interrupt(uint32_t vector) { const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, vector, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME; }
    int instruction() {
        if (stop) { stop = false; return interrupt(0xFFFC); }
        if (!(cpu.cc & 0x10)) {
            const uint8_t c1 = chip.timer1_control, c2 = chip.timer1_control2, s = chip.serial_control;
            if (chip.control5 & 1 && pia.interrupts) return interrupt(0xFFF8);
            if ((c1 & 0x48) == 0x48 || (c1 & 0x24) == 0x24 || (c2 & 0x28) == 0x28) return interrupt(0xFFF4);
            if ((chip.timer2_control & 0xC0) == 0xC0) return interrupt(0xFFEC);
            if (overtime && chip.control5 & 2) return interrupt(0xFFEA);
            if ((s & 0x24) == 0x24 || (s & 0xD0) > 0x10) return interrupt(0xFFF0);
        }
        return waiting ? 4 : (int)m6800_step(&cpu, M6800_6303, &host, this);
    }
    void devices(int cycles) {
        hd6303_run(&chip, (uint32_t)cycles); controller.run(cycles);
        if (chip.sent_ready) { chip.sent_ready = 0; port.receive(chip.sent, (int64_t)now, CLOCK); if (game.data_port) hd6303_receive(&chip, chip.sent); }        // what comes back is the same character
        if (frame_wait > 0 && (frame_wait -= cycles) <= 0) { std::copy_n(ram.begin() + 0x1F00, 256, out.frame.begin()); out.frame_turned = true; }
        if ((millisecond += cycles) >= CLOCK / 1000) { millisecond -= CLOCK / 1000; for (Hopper &h : hopper) h.tick(); }
        const bool test = inputs[5] & 1; if (test && !lock_test) stop = true; lock_test = test;
        for (size_t i = 0; i < 2; i++) if (says_wait[i] && (says_wait[i] -= cycles) <= 0) { says_wait[i] = 0; samples.say((int)i, registers[0x9A - 0x80]); }
        if (busy_wait) busy_wait = std::max(0, busy_wait - cycles); if (watchdog) watchdog = std::max(0, watchdog - cycles);
        if (clock_enabled && (clock_time += cycles) > 3000) { clock_time -= 3000; if (chip.port2 & 4) { stop = true; pia_set_cb1(&pia, 0); } }
        if ((key_time += cycles) > KEY_TICK) { key_time -= KEY_TICK; key.tick(); if (pia.output[1] & 0x40) overtime = true; }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const double t = 1.0 / SOUND_RATE; const float v = (tones[0].next(t) + tones[1].next(t)) * 0.4f + samples.next(t) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); }
    }
    void show_lamps() {                                                                 // eight rows of sixteen, and on some boards a second set of them
        const bool on = !pia.line[0].c2; const size_t other = (size_t)(row - 5) & 7; const uint8_t none = 0;
        lamp_rows[0].write(row, on && first_lamps ? lamps_low : none, now, light[0].data()); lamp_rows[1].write(row, on && first_lamps ? lamps_high : none, now, light[1].data());
        lamp_rows[2].write((int)other, on && more_lamps ? lamps_low : none, now, light[2].data()); lamp_rows[3].write((int)other, on && more_lamps ? lamps_high : none, now, light[3].data());
        for (size_t k = 0; k < 4; k++) for (size_t i = 0; i < 64; i++) out.lamp[k / 2 * 128 + i / 8 * 16 + k % 2 * 8 + i % 8] = light[k][i];
    }
    uint8_t sensors(bool absent) const { uint8_t v = 0; for (size_t i = 0; i < REELS; i++) v |= (uint8_t)((reel[i].present() ? reel[i].tab() != absent : absent) << i); return v; }
    void two_reels(uint8_t v) { reel[4].drive(v >> 4); reel[5].drive(v & 15); }
    uint8_t register_read() {                                                           // of the board with the samples
        expects_data = false; const uint8_t r = chosen_register;
        if (!r) return sensors(false) & 0x10 ? 0 : 0x80;
        if (r == 0x8B) { uint8_t v = (uint8_t)((busy_wait ? 0 : 0x80) | (says_wait[0] || says_wait[1] || !samples.idle() ? 0 : 0x40)); if (more_reels == STEPS_BY_REGISTER && !(sensors(false) & 0x10)) v |= 0x10; return v; }
        return r >= 0x88 && r < 0x90 ? registers[r + 0x10u - 0x80u] : 0;
    }
    void register_write(uint8_t v) {
        if (!expects_data) {
            if (more_reels == STEPS_AT_ONCE) { two_reels(v); return; }
            chosen_register = v; if ((v & 0x9F) != 0x80) { expects_data = true; return; }
            const int n = v >> 5 & 3; if (n == 1) busy_wait = 200; if ((n == 1 || n == 2) && (!registers[0x1A] || !samples.playing(n - 1))) says_wait[(size_t)n - 1] = 700;
            return;
        }
        expects_data = false; const uint8_t r = chosen_register; if ((r & 0xE0) == 0x80) registers[r - 0x80u] = v;
        if (r == 0x98) { display.reset_line(v & 4); display.clock(v & 1, v & 2); } else if (r == 0x9C && more_reels == STEPS_BY_REGISTER) reel[4].drive(v & 15);
    }
    void load() {                                                                       // the shift registers with inputs and coils
        out.meters = shift_b & 0xFF; in_a = (uint16_t)(((~(hopper[0].blocked << 2 | inputs[2] | hopper[1].blocked << 3)) & 0xFF) | inputs[4] << 8); if (has_key) in_a |= key.lines;
        in_b = (uint16_t)((~inputs[1] & 0xFF) | (~inputs[0] & 0xFF) << 8); in_b = (uint16_t)(shift_b & 0xFF ? in_b | 0x100 : in_b & ~0x100); in_c = inputs[3];
        for (size_t i = 0; i < 8; i++) out.lamp[0x100 + i] = shift_a >> i & 1 ? 255 : 0;
        if ((latched_b ^ shift_b) & 0x2000) hopper[0].drive(shift_b & 0x2000, false); if ((latched_b ^ shift_b) & 0x1000) hopper[1].drive(shift_b & 0x1000, false); latched_b = shift_b;
    }
    void shift() {
        in_a = (uint16_t)(in_a >> 1 | (~shift_a & 0x8000)); in_b = (uint16_t)(in_b >> 1 | (~shift_b & 0x8000)); in_c >>= 1; shift_a = (uint16_t)(shift_a << 1 | (chip.port2 & 1)); shift_b = (uint16_t)(shift_b << 1); if (chip.port2 & 2) shift_b |= 1; else in_c |= 0x80;
    }
    uint8_t outside_read(uint32_t a) {
        if (a >= 0x2000) return rom[a]; if (a < 0x30 || a > 0x3B) return open ? ram[a] : 0;
        switch (a & 15) {
        case 0: return controller.read(); case 6: return register_read(); case 7: watchdog = WATCHDOG; return 0;
        case 8: case 9: case 10: case 11: pia.input[0] = (uint8_t)((watchdog ? 0x80 : 0) | (lock_test ? 0 : 0x40)); pia.input[1] = (uint8_t)((sensors(true) & 15) | (in_a & 1) << 4 | (in_b & 1) << 5 | (in_c & 1) << 7); return pia_read(&pia, (uint8_t)(a & 3));
        }
        return 0;
    }
    void outside_write(uint32_t a, uint8_t v) {
        if (a >= 0x2000) return;
        if (a < 0x30 || a > 0x3B) { ram[a] = v; if (a >= 0x1F00 && a < 0x1FC0) frame_wait = FRAME_TIME; else if (a >= 0x1FC0 && a < 0x1FE0) { out.digit[a - 0x1FC0] = v; out.digit_light[a - 0x1FC0] = 255; } return; }
        switch (a & 15) {
        case 0: controller.write(v); return; case 1: lamps_high = v; if (!pia.line[0].c2) show_lamps(); return; case 2: lamps_low = v; if (!pia.line[0].c2) show_lamps(); return; case 3: row = v & 7; return;
        case 4: load(); return; case 5: shift(); return; case 6: register_write(v); return; case 7: watchdog = WATCHDOG; return;
        }
        pia_write(&pia, (uint8_t)(a & 3), v); if (!(pia.output[1] & 0x40)) overtime = false;
        if (pia.c2_changed[0]) { const uint8_t kind = registers[0x1B]; first_lamps = true; more_lamps = false; if (!pia.line[0].c2 && kind & 15 && (row == 5 || row == 6)) { const int k = row == 5 ? 0 : 2; more_lamps = kind >> (k + 1) & 1; first_lamps = kind >> k & 1; } show_lamps(); }
        if (pia.c2_changed[1]) clock_enabled = !pia.line[1].c2;
    }
    uint8_t port_read(uint32_t p) { if (p == 2) return chip.port2; if (p == 5) return chip.port5; const uint8_t which = chip.port5 & 0xF0; return which == 0x60 ? (uint8_t)~game.switches[1] : which == 0xA0 ? (uint8_t)~game.switches[0] : 0; }
    void port_write(uint32_t p, uint8_t v, uint8_t changed) {
        if (p == 6) { bus = v; return; }
        if (p == 2) { if (changed & 0x20) { open = !(v & 0x20); if (open) expects_data = false; } if (!(v & 4)) pia_set_cb1(&pia, 1); return; }
        if (changed & 0xF0) switch (v >> 4) { case 7: tones[0].select(bus & 15); break; case 5: tones[0].write(bus); break; case 11: tones[1].select(bus & 15); break; case 9: tones[1].write(bus); break; }
        if (changed & 4 && (changed & 0xF0 || !(v & 4))) controller.start();
    }
    static uint8_t bus_read(void *m, uint32_t a) { Space &s = *(Space *)m; uint8_t inside; return hd6303_read(&s.chip, a & 0xFFFF, &inside, &around, m); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { Space &s = *(Space *)m; uint8_t inside; hd6303_write(&s.chip, a & 0xFFFF, v, &inside, &around, m); }
    static void bus_wait(void *m) { ((Space *)m)->waiting = true; }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    static uint8_t out_read(void *m, uint32_t a) { return ((Space *)m)->outside_read(a); }
    static void out_write(void *m, uint32_t a, uint8_t v) { ((Space *)m)->outside_write(a, v); }
    static uint8_t port_in(void *m, uint32_t p) { return ((Space *)m)->port_read(p); }
    static void port_out(void *m, uint32_t p, uint8_t v, uint8_t changed) { ((Space *)m)->port_write(p, v, changed); }
    static constexpr Hd6303Host around = { out_read, out_write, port_in, port_out };

    const Game &game; const uint32_t more_reels, has_key; std::array<uint8_t, 0x10000> rom{}; std::array<uint8_t, 0x2000> ram{}; M6800Registers cpu{}; Hd6303 chip{}; Pia6821 pia{}; std::array<Reel, REELS> reel; ReelController controller; std::array<Hopper, 2> hopper; KeyChip key;
    LetterDisplay display; DataPort port; std::array<Ay8910, 2> tones{ Ay8910(CLOCK), Ay8910(CLOCK) }; Oki6376 samples; std::array<LampRow, 4> lamp_rows; std::array<std::array<uint8_t, 64>, 4> light{}; std::array<uint8_t, 32> registers{}; std::array<int, 2> says_wait{};
    uint16_t shift_a = 0, shift_b = 0, in_a = 0, in_b = 0, latched_b = 0; uint8_t in_c = 0, lamps_low = 0, lamps_high = 0, bus = 0, chosen_register = 0; int row = 0, watchdog = 0, frame_wait = 0, clock_time = 0, key_time = 0, millisecond = 0, busy_wait = 0, strange = 0;
    bool waiting = false, stop = false, overtime = false, clock_enabled = false, lock_test = false, expects_data = false, open = false, first_lamps = true, more_lamps = false; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0;
};
}
std::unique_ptr<Machine> make_space(const Game &g) { return std::make_unique<Space>(g); }
