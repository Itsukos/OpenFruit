/* The S2000 of IGT (1997): an Intel 80960 at 8 million cycles a second, two chips with four serial lines each, a YMZ280B and a YM2413, five reels, a hopper, a clock, and a wide display with an 8031 of its own.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. Written without a game to try. */
#include "../../src/cpu/i960/i960.h"
#include "../sound/chips.h"
#include "hopper.h"
#include "machine.h"
#include <algorithm>
#include <ctime>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/mcs51_chip.h"
}
namespace {
constexpr int CLOCK = 8000000, REELS = 5, NONE = 0xFF, CHUNK = 16;                     // chunk: cycles between looking at the other chips

// Philips SC28L194: two 68681s with one interrupt, which goes to the most urgent reason.
struct Quart {
    std::array<Duart68681, 2> half{}; std::array<uint8_t, 2> ports{}, inputs{}; uint8_t threshold = 0, reason = 0;
    void reset() { for (Duart68681 &d : half) { const ByteCallback sent[2] = { d.sent[0], d.sent[1] }; duart_reset(&d, 1); d.sent[0] = sent[0]; d.sent[1] = sent[1]; d.cycles_per_clock = (int32_t)((int64_t)CLOCK * 64 / 3686400); duart_update_timing(&d); } ports = {}; threshold = reason = 0; }
    uint8_t pins(size_t n) const { return (uint8_t)~ports[n]; }
    uint8_t read(uint32_t r) {
        if (r < 32) { const size_t n = r >> 4; switch (r & 15) { case 12: return ports[n]; case 13: return inputs[n]; } return duart_read(&half[n], (uint8_t)(r & 15)); }
        switch (r) { case 0x28: return reason; case 0x29: return reason & 7; case 0x2A: return reason >> 5; case 0x2C: return threshold; } return 0;
    }
    int write(uint32_t r, uint8_t v) {                                                  // returns which of the outputs changed: the second port has the higher eight bits
        if (r == 0x2C) threshold = v; if (r >= 32) return 0;
        const size_t n = r >> 4; r &= 15; if (r == 12) { const int changed = (ports[n] ^ v) << 8 * n; ports[n] = v; return changed; }
        if (r < 12) duart_write(&half[n], (uint8_t)r, v); return 0;
    }
    void run(int cycles) { for (Duart68681 &d : half) if (d.busy) duart_run(&d, cycles); }
    bool interrupt() {
        reason = 0;
        for (size_t n = 0; n < 2; n++) if (const int on = half[n].isr & half[n].imr; on) for (int k = 0; k < 8; k++) if (on >> k & 1) reason = std::max(reason, urgency(n, k));
        return (reason & 0xFC) >> (threshold & 0x1C) != 0;
    }
private:
    uint8_t urgency(size_t n, int k) const {
        const int line = (int)n * 2 + (k >> 2); if (k == 7) return (uint8_t)((threshold & 0x1C) << 3 | 4 | (int)n * 2);
        switch (k & 3) { case 0: return (uint8_t)(0x18 | line); case 1: return (uint8_t)(half[n].fifo_count[k >> 2] << 5 | 0xC | line); case 2: return (uint8_t)((threshold & 0xE0) | 0x10 | line); }
        return (uint8_t)(threshold << 6 | 0x15 | (int)n * 2);
    }
};

// A key with a number, on one wire (Dallas DS1990). It sees how long the wire is low.
class NumberKey {
public:
    NumberKey() { uint8_t c = 0; for (size_t i = 0; i < 7; i++) { c ^= bytes[i]; for (int k = 0; k < 8; k++) c = (uint8_t)(c >> 1 ^ (c & 1 ? 0x8C : 0)); } bytes[7] = c; }
    bool level() const { return state == IDLE || (state == ANSWER && !silent && bytes[(size_t)(count - (count > 0)) >> 3] >> ((count - (count > 0)) & 7) & 1); }
    void wire(bool high, uint64_t now) {
        if (!high) { fell = now; return; }
        const uint64_t time = now - fell; if (time > 1000) { state = COMMAND; count = 0; return; }
        if (state == COMMAND) { command = (uint8_t)(command >> 1 | (time < 300 ? 0x80 : 0)); if (++count == 8) { state = ANSWER; count = 0; silent = command != 0x0F && command != 0x33; } }
        else if (state == ANSWER && ++count > 64) state = IDLE;
    }
private:
    enum State { IDLE, COMMAND, ANSWER } state = IDLE; std::array<uint8_t, 8> bytes{ 1, 0x56, 0x34, 0x12 }; int count = 0; uint8_t command = 0; bool silent = false; uint64_t fell = 0;
};

// The display: 192 by 16 dots. Its processor sends the picture again and again.
class WideDisplay {
public:
    static constexpr size_t BYTES = 0x180; std::array<uint8_t, BYTES> dots{}; bool changed = false;
    void load(const std::vector<uint8_t> &file) { std::copy_n(file.begin(), std::min(file.size(), rom.size()), rom.begin()); present = !file.empty(); }
    void connect(Duart68681 *d) { line = d; }
    void reset() { chip = {}; chip.ram_top = 0x7F; chip.interrupts = 5; at = 0; port = 4; dots = {}; budget = 0; mcs51_chip_reset(&chip, &host, this); }
    void receive(uint8_t v, bool ninth) { chip.rx_data = v; chip.bit9 = ninth; chip.rx_ready = 1; chip.rx_clock = 16; }
    void run(int cycles) {
        if (!present) return;
        for (budget += cycles * (2750000. / CLOCK); budget > 0;) { budget -= std::max(1, (int)mcs51_chip_run(&chip, &host, this)); if (chip.sent) { chip.sent = 0; duart_receive_a(line, chip.tx_data); } }
    }
private:
    void write(uint32_t a, uint8_t v) { if (a < 0x8000) ram[a] = v; else if (a == 0x8000) { next[at] = v; at = (at + 1) % BYTES; } }
    void port_1(uint8_t v) { if (v & ~port & 4) { at = 0; if (next != dots) { dots = next; changed = true; } } port = v; }
    static WideDisplay &me(void *m) { return *(WideDisplay *)m; }
    static uint8_t bus_program(void *m, uint32_t a) { return me(m).rom[a & 0xFFFF]; } static uint8_t bus_port(void *, uint32_t p) { return p == 1 ? 0 : 0xFF; }
    static void bus_port_out(void *m, uint32_t p, uint8_t v) { if (p == 1) me(m).port_1(v); }
    static uint8_t bus_read(void *m, uint32_t a) { a &= 0xFFFF; return a < 0x8000 ? me(m).ram[a] : 0xFF; } static void bus_write(void *m, uint32_t a, uint8_t v) { me(m).write(a & 0xFFFF, v); }
    static void nothing(void *, uint32_t, uint8_t) {}
    static constexpr Mcs51ChipHost host = { bus_program, bus_port, bus_port_out, bus_read, bus_write, nothing, nothing };
    std::array<uint8_t, 0x10000> rom{}; std::array<uint8_t, 0x8000> ram{}; std::array<uint8_t, BYTES> next{}; Mcs51Chip chip{}; Duart68681 *line = nullptr; size_t at = 0; uint8_t port = 4; double budget = 0; bool present = false;
};

class IgtS2000 final : public Machine, I960Bus {
public:
    explicit IgtS2000(const Game &g) : game(g), voices(g.sound) {
        const auto part = [&](size_t n, uint8_t *to, size_t room, size_t apart = 1) { if (n < g.roms.size()) put(g.roms[n], to, room, apart); };
        const auto other = [&](size_t n, uint8_t *to, size_t room, size_t apart) { if (n < g.slave_roms.size()) put(g.slave_roms[n], to, room, apart); };
        part(0, program.data(), 0x80000); part(3, program.data() + 0x80000, 0x80000); part(1, letters.data() + 1, letters.size() / 2, 2); other(2, letters.data(), letters.size() / 2, 2);
        other(0, data.data(), data.size() / 2, 2); other(1, data.data() + 1, data.size() / 2, 2); if (g.roms.size() > 2) wide.load(g.roms[2]);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin()); const std::vector<uint8_t> &kept = g.settings.empty() ? g.small : g.settings;
        if (g.memory.size() > ram.size()) std::copy_n(g.memory.begin() + (ptrdiff_t)ram.size(), std::min(g.memory.size() - ram.size(), small.size()), small.begin()); else std::copy_n(kept.begin(), std::min(kept.size(), small.size()), small.begin());
        for (size_t i = 0; i < REELS; i++) reel[i].setup(g.reel[i], 0, 0, 0);
        serial[1].half[0].sent[0] = { [](void *m, uint8_t v) { IgtS2000 &s = *(IgtS2000 *)m; const uint8_t mode = s.serial[1].half[0].mr1[0]; s.wide.receive(v, (mode & 0x18) == 0x18 && mode & 4); }, this }; wide.connect(&serial[1].half[0]);
        reset();
    }
    void reset() override {
        music.reset(); voices.reset(); for (Quart &q : serial) q.reset(); wide.reset(); hopper.drive(false); written = {}; coin = 0; coin_wait = busy = part = 0; place_now = 0; state = START; control = 0; stop = false; volume_lines = 7; volume = 50; asked = {}; out.lamp = {}; out.digit = {}; out.meters = 0; cpu.reset();
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = std::max(1, cpu.run(CHUNK)); budget -= cycles; now += (uint64_t)cycles; devices(cycles); }
        for (size_t i = 0; i < REELS; i++) out.reel[i] = reel[i].shown();
        if (wide.changed) { wide.changed = false; std::copy(wide.dots.begin(), wide.dots.end(), out.frame.begin()); }
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> v(ram.begin(), ram.end()); v.insert(v.end(), small.begin(), small.end()); return v; }
    uint32_t place() const override { return cpu.place(); }
    bool alive() const override { return !cpu.broken(); }
    CoinTimes coin_times() const override { return { 14, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int numbers[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(numbers[which], NONE); n != NONE) press(n, on);
    }
private:
    static void put(const std::vector<uint8_t> &f, uint8_t *to, size_t room, size_t apart) { const size_t n = std::min(f.size(), room); for (size_t i = 0; i < n; i++) to[i * apart] = f[i]; }
    static constexpr size_t MASK = 0x1FFFFF; enum Page { PROGRAM, DATA, RAM, REEL, DEVICES = 5 };        // the upper five bits of an address. The next two choose a part
    enum Device { SAMPLES, FIRST_LINES, BOARD, SECOND_LINES = 4, MUSIC, VOLUME = 7 };
    void devices(int cycles) {
        for (Quart &q : serial) q.run(cycles);
        for (size_t i = 0; i < 2; i++) { const bool on = serial[i].interrupt(); const int line = i ? 0 : 3; if (!on) { if (asked[i]) cpu.line(line, false); asked[i] = false; } else if (!asked[i]) { asked[i] = true; cpu.line(line, true); } else if (cpu.would_take(line)) { cpu.line(line, false); cpu.line(line, true); } }
        wide.run(cycles); if (busy && (busy -= cycles) <= 0) { busy = 0; small_step(); }
        if (!(inputs[14] & 1)) { if (coin == 6) coin = 0; } else if (!coin && !coin_wait && written[0x6A] & 4) coin_wait = 1;
        if (coin_wait && (coin_wait -= cycles) <= 0) { coin_wait = 0; if (++coin < 6) coin_wait = CLOCK / 1000; }
        if ((part += cycles) >= CLOCK / 1000) { part -= CLOCK / 1000; hopper.tick(); }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)std::clamp(voices.next(1. / SOUND_RATE) * 32767 * gain_of((float)volume / 100) + music.next(1. / SOUND_RATE) * 16000, -32767.f, 32767.f));
    }
    // The sensors see a wheel with a slot for each stop and a gap at the first one.
    uint8_t sensors() const { uint8_t v = 0x20; for (size_t i = 0; i < REELS; i++) if (reel[i].present()) { const int k = reel[i].at() / 2, n = k % 18; if (n == 16 || (k >= 7 && n >= 1 && n <= 7)) v |= (uint8_t)(1 << i); } return v; }
    uint8_t clock_digit(uint32_t r) const {
        const time_t t = time(nullptr); const tm *d = localtime(&t); const int fields[6] = { d->tm_sec, d->tm_min, d->tm_hour, d->tm_mday, d->tm_mon + 1, d->tm_year - 100 };
        if (r < 12) return (uint8_t)(r & 1 ? fields[r / 2] / 10 : fields[r / 2] % 10); return r == 12 ? (uint8_t)d->tm_wday : r < 16 ? clock[r - 13] : 0xFF;
    }
    // A chip that talks to a memory of 2 KB on two wires, a byte at a time.
    void small_control(uint8_t v) {
        control = v; if (!(v & 15)) state = START; if (v & 4) stop = true; if (!(v & 1)) return;
        busy = 400; last = v & 2; if (state == START && (small_out & 0xF0) == 0xA0) { place_now = (place_now & 0xFF) | (small_out & 0xEu) << 7; reading = small_out & 1; }
    }
    void small_step() {
        control &= 0xFE;
        switch (state) {
        case START: state = reading ? READING : PLACE; return;
        case PLACE: place_now = (place_now & 0x700) | small_out; if (stop) { state = START; stop = false; control &= 0xFB; } else state = WRITING; return;
        case READING: small_in = small[place_now]; break; case WRITING: small[place_now] = small_out; break;
        }
        if (last) state = START; place_now = (place_now + 1) & 0x7FF;
    }
    uint8_t board(uint32_t x) const {
        if (x >= 0x20 && x <= 0x34 && !(x & 1)) return (uint8_t)~(inputs[x / 2 - 12] | (x == 0x2A ? COIN[coin] : x == 0x30 && !hopper.blocked ? 0x20 : 0));
        return x == 0x1FA ? small_in : x == 0x1FC ? control : (x >= 0x60 && x <= 0x72) || (x >= 0x280 && x <= 0x28E) ? written[x] : 0xFF;
    }
    void board(uint32_t x, uint8_t v) {
        if (x >= written.size()) return; written[x] = v; if (x & 1) return;
        const auto lamps = [&](size_t first) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }; const auto digits = [&](uint32_t end, size_t first) { if (x <= end && x + 14 >= end) { const size_t n = first + (end - x) / 2; out.digit[n] = v; out.digit_light[n] = 255; } };
        if (x == 0x70) hopper.drive(v & 1); if (x == 0x72) out.meters = v & 0x2F;
        if (x >= 0x60 && x <= 0x72) lamps((x - 0x60) * 4); else if (x == 0x360 || x == 0x362) lamps((x - 0x360) * 4 + 0x70);
        else if (x == 0x1FA) small_out = v; else if (x == 0x1FC) small_control(v);
        else if (x >= 0x280 && x <= 0x28E) {                                            // two lamps with eight steps of brightness
            static constexpr size_t low[3] = { 8, 16, 1 }, high[3] = { 0, 9, 17 }; const size_t n = (x - 0x280) / 2, at = 256 + n / 3 * 2; out.lamp[at + low[n % 3]] = (uint8_t)((v & 7) * 36); out.lamp[at + high[n % 3]] = (uint8_t)((v >> 4 & 7) * 36);
        } else { digits(0x21E, 0); digits(0x22E, 0x10); digits(0x23E, 0x18); digits(0x3CE, 0x20); digits(0x3DE, 0x28); digits(0x3EE, 0x30); }
    }
    void set_volume(uint8_t v) { v = (uint8_t)~v; if (!(v & 4) && volume_lines & ~v & 1) volume = std::clamp(volume + (v & 2 ? 1 : -1), 0, 100); volume_lines = v; }

    uint8_t read_byte(uint32_t a) override {
        const uint32_t which = a >> 21 & 3;
        switch (a >> 27) {
        case PROGRAM: return !which ? program[a & MASK] : which == 1 ? clock_digit((a & 0xFF) >> 1) : 0xFF;
        case DATA: return !which ? data[a & MASK] : which == 1 ? letters[a & MASK] : 0xFF;
        case RAM: return ram[a & 0xFFFFF]; case REEL: return sensors();
        case DEVICES: switch (a >> 16 & 15) {
            case SAMPLES: return a & 2 ? voices.status() : voices.read(); case BOARD: return board(a & 0xFFFF);
            case FIRST_LINES: serial[0].inputs = { (uint8_t)(inputs[0] | 0xC), (uint8_t)(inputs[1] | key.level() << 7) }; return serial[0].read((a & 0xFF) >> 1);
            case SECOND_LINES: serial[1].inputs = { inputs[2], (uint8_t)((inputs[3] ^ 0x30) | (serial[1].pins(0) & 2 ? 15 : 0) | 0xC0) }; return serial[1].read((a & 0xFF) >> 1);
            }
        }
        return 0xFF;
    }
    void write_byte(uint32_t a, uint8_t v) override {
        switch (a >> 27) {
        case PROGRAM: if ((a >> 21 & 3) == 1 && (a >> 1 & 7) >= 5 && a & 8) clock[(a >> 1 & 7) - 5] = v; return;
        case RAM: ram[a & 0xFFFFF] = v; return; case REEL: if ((a & 7) < REELS) reel[a & 7].drive_bfm(v & 15); return;
        case DEVICES: switch (a >> 16 & 15) {
            case SAMPLES: if (a & 2) voices.write(v); else voices.select(v); return; case MUSIC: if (a & 2) music.write(v); else music.select(v); return;
            case FIRST_LINES: if (serial[0].write((a & 0xFF) >> 1, v) & 0x4000) key.wire(serial[0].pins(1) & 0x40, now); return;
            case SECOND_LINES: if (serial[1].write((a & 0xFF) >> 1, v) & 0xC0) for (size_t i = 0; i < 2; i++) out.lamp[0x80 + i] = serial[1].pins(0) >> (6 + i) & 1 ? 255 : 0; return;
            case BOARD: board(a & 0xFFFF, v); return; case VOLUME: set_volume(v); return;
            }
        }
    }
    static bool wide_place(uint32_t a) { return a >> 27 == RAM || (a >> 27 <= DATA && !(a & 0x600000)); }                 // the rest has eight lines
    uint16_t read_word(uint32_t a) override { return (uint16_t)(read_byte(a) | (wide_place(a) ? read_byte(a + 1) : 0xFF) << 8); }
    uint32_t read_dword(uint32_t a) override {
        const auto four = [](const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; };
        if (!(a >> 21)) return four(&program[a & (MASK - 3)]); if (a >> 27 == RAM) return four(&ram[a & 0xFFFFC]); return wide_place(a) ? four(&data[a & (MASK - 3)]) : read_word(a) | 0xFFFF0000;
    }
    void write_word(uint32_t a, uint16_t v) override { write_byte(a, (uint8_t)v); if (wide_place(a)) write_byte(a + 1, (uint8_t)(v >> 8)); }
    void write_dword(uint32_t a, uint32_t v) override { write_word(a, (uint16_t)v); if (wide_place(a)) write_word(a + 2, (uint16_t)(v >> 16)); }

    static constexpr uint8_t COIN[7] = { 0, 4, 0xC, 0x1C, 0x18, 0x10, 0 };               // a coin passes three sensors
    const Game &game; std::vector<uint8_t> program = std::vector<uint8_t>(MASK + 1, 0xFF), data = program, letters = program, ram = std::vector<uint8_t>(0x100000); std::array<uint8_t, 0x800> small{}; std::array<uint8_t, 0x600> written{}; std::array<uint8_t, 3> clock{};
    I960 cpu{ *this }; std::array<Quart, 2> serial; std::array<bool, 2> asked{}; WideDisplay wide; NumberKey key; Ymz280b voices; Ym2413 music; std::array<Reel, REELS> reel; Hopper hopper;
    enum State { START, PLACE, READING, WRITING } state = START; uint32_t place_now = 0; uint8_t small_out = 0, small_in = 0, control = 0, volume_lines = 7; bool stop = false, last = false, reading = false;
    size_t coin = 0; int coin_wait = 0, busy = 0, part = 0, volume = 50; uint64_t now = 0; double budget = 0, heard = 0;
};
}
std::unique_ptr<Machine> make_igt_s2000(const Game &g) { return std::make_unique<IgtS2000>(g); }
