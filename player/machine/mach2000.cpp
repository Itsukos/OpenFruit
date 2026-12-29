/* Ace's Mach2000, before spACE: an HD6303 at 8 MHz (2 million cycles a second), a 6821, two AY-3-8910, a picture of 60 by 21 dots and four reels that understand messages. The later kinds (E and S) have two processors: one for the lamps, reels and buttons, and one for everything else.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. Written without a game to try. */
#include "../../src/cpu/m6800/m6800.h"
extern "C" {
#include "../../src/chips/hd6303.h"
#include "../../src/chips/pia6821.h"
}
#include "../sound/chips.h"
#include "dataport.h"
#include "machine.h"
#include <ctime>
namespace {
constexpr int CLOCK = 2000000, REELS = 4, NONE = 0xFF, FRAME_BYTES = 256;
enum Vector : uint32_t { IRQ2 = 0xFFEA, TIMER2 = 0xFFEC, SERIAL = 0xFFF0, OUTPUT_COMPARE = 0xFFF2, TIMER1 = 0xFFF4, IRQ1 = 0xFFF8, NMI = 0xFFFC, NO_INTERRUPT = 0 };

// A 6303 with everything in the chip. The boards add the rest.
class Processor {
public:
    virtual ~Processor() = default;
    void restart() { hd6303_reset(&chip); waiting = false; m6800_reset(&cpu, &host, this); }
    int instruction() {
        const uint32_t v = wanted(!(cpu.cc & 0x10));
        if (v) { const bool saved = waiting; waiting = false; m6800_interrupt(&cpu, v, saved, &host, this); return saved ? M6800_AFTER_WAIT_TIME : M6800_INTERRUPT_TIME; }
        return waiting ? 4 : std::max(1, (int)m6800_step(&cpu, M6800_6303, &host, this));
    }
    bool compared() const { return (chip.timer1_control & 0x48) == 0x48 || (chip.timer1_control2 & 0x28) == 0x28; }
    bool counted() const { return (chip.timer2_control & 0xC0) == 0xC0; }
    static void load(const std::vector<std::vector<uint8_t>> &files, std::array<uint8_t, 0x10000> &rom) {      // the last file has the lowest place, and the first one ends at the top
        std::vector<uint8_t> all; for (size_t i = files.size(); i--;) all.insert(all.end(), files[i].begin(), files[i].end());
        const size_t n = std::min(all.size(), rom.size()); std::copy(all.end() - (ptrdiff_t)n, all.end(), rom.end() - (ptrdiff_t)n);
    }
    M6800Registers cpu{}; Hd6303 chip{}; std::array<uint8_t, 0x10000> rom{}; int strange = 0;
protected:
    virtual uint32_t wanted(bool open) = 0;                                             // the interrupt that comes now. open: the program allows them
    virtual uint8_t read(uint32_t a) = 0; virtual void write(uint32_t a, uint8_t v) = 0; virtual uint8_t port_read(uint32_t p) = 0; virtual void port_write(uint32_t p, uint8_t v, uint8_t changed) = 0;
    virtual bool send(uint8_t) { return false; } virtual bool take(uint8_t &) { return false; }       // for boards whose serial line goes to the reels
private:
    static uint8_t bus_read(void *m, uint32_t a) { Processor &p = *(Processor *)m; uint8_t inside, v = hd6303_read(&p.chip, a &= 0xFFFF, &inside, &around, m); if (a == 0x12) p.take(v); return v; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { Processor &p = *(Processor *)m; uint8_t inside; hd6303_write(&p.chip, a &= 0xFFFF, v, &inside, &around, m); if (a == 0x13) p.send(v); }
    static void bus_wait(void *m) { ((Processor *)m)->waiting = true; }
    static uint8_t out_read(void *m, uint32_t a) { return ((Processor *)m)->read(a); }
    static void out_write(void *m, uint32_t a, uint8_t v) { ((Processor *)m)->write(a, v); }
    static uint8_t port_in(void *m, uint32_t p) { return ((Processor *)m)->port_read(p); }
    static void port_out(void *m, uint32_t p, uint8_t v, uint8_t changed) { ((Processor *)m)->port_write(p, v, changed); }
    static constexpr M6800Host host = { bus_read, bus_write, bus_wait };
    static constexpr Hd6303Host around = { out_read, out_write, port_in, port_out };
    bool waiting = false;
};

// Turns four reels by itself, half a step at a time. Messages are nibbles: the length, a command, data and a checksum.
class ReelMessages {
public:
    explicit ReelMessages(std::array<Reel, REELS> &r) : reel(r) {}
    void reset() { busy = false; count = remaining = answers = 0; left = {}; }
    void start() { busy = true; count = remaining = 0; }
    void write(uint8_t v) {
        if (!busy) return; const size_t at = (size_t)std::min(count / 2, 31);
        if (!(count++ & 1)) { message[at] = v >> 4; if (!at) remaining = (v >> 4) + 2; return; }
        message[at] = (uint8_t)((message[at] & 15) | (v & 0xF0)); if (--remaining > 0) return;
        busy = false; if (at >= 31) return; uint8_t sum = 0; for (size_t i = 0; i < at; i++) sum += message[i]; if (!sum) sum = 0xFF; if (sum == message[at]) obey(sum);
    }
    bool read(uint8_t &v) { if (!answers) return false; const uint8_t b = answer[(size_t)out / 2]; v = out++ & 1 ? b & 0xF0 : (uint8_t)(b << 4); answers--; return true; }
    void step() { for (size_t i = 0; i < REELS; i++) if (left[i]) { left[i]--; reel[i].move(way[i]); } }
private:
    void turn(size_t i, int steps, bool back) { left[i] = steps; way[i] = back ? -1 : 1; }
    void obey(uint8_t sum) {
        answer = {}; answer[0] = sum; int length = 8; const uint8_t *data = &message[1];
        const auto back = [&](size_t i) { return (data[i] & 0x80) != 0; }; const auto number = [&](size_t i) { return (data[i] & 15) << 8 | data[i + 4]; };
        switch (message[0] >> 4) {
        case 1: for (size_t i = 0; i < REELS; i++) turn(i, number(i) * 2, back(i)); break;
        case 4: for (size_t i = 0; i < REELS; i++) answer[2 + i] = (uint8_t)(reel[i].at() / 2 + 3); length = 14; break;
        case 8: for (size_t i = 0; i < REELS; i++) { const int at = reel[i].at() / 2 + 3, n = number(i) % 200; turn(i, (back(i) ? at - n + 200 : 200 - at + n) % 200 * 2, back(i)); } break;
        case 9: for (size_t i = 0; i < REELS; i++) if (left[i]) answer[2] |= (uint8_t)(1 << i); break;
        case 15: if (message[0] == 0xF1 && !data[0]) answer[2] = 0x10; break;
        }
        answer[1] = (uint8_t)((message[0] & 0xF0) + (length - 6) / 2); const size_t last = (size_t)(length - 2) / 2; uint8_t total = 0; for (size_t i = 1; i < last; i++) total += answer[i];
        answer[last] = total; answers = length; out = 0;
    }
    std::array<Reel, REELS> &reel; std::array<int, REELS> left{}, way{}; std::array<uint8_t, 32> message{}; std::array<uint8_t, 8> answer{}; bool busy = false; int count = 0, remaining = 0, answers = 0, out = 0;
};

// The 6821 with the lamps and the rows of switches, the picture and the reels. Both kinds of board have this half.
struct Front {
    explicit Front(const Game &g, Outputs &o, int shift) : game(g), out(o), messages(reel) { for (size_t i = 0; i < REELS; i++) reel[i].setup(g.reel[i], 2, 4, shift); pia_connect(&pia, 0, nullptr); }
    void reset() { pia_reset(&pia); messages.reset(); light = {}; low = high = 0; row = 0; picture_wait = reel_time = tick_time = 0; ticks = false; }
    uint8_t pia_in(uint32_t a) { uint8_t tabs = 0; for (size_t i = 0; i < REELS; i++) tabs |= (uint8_t)(reel[i].tab() << i); pia.input[0] = tabs; pia.input[1] = 0; return pia_read(&pia, a & 3); }
    void pia_out(uint32_t a, uint8_t v, uint64_t now) {
        pia_write(&pia, a & 3, v);
        if (pia.changed[1]) { row = pia.output[1] >> 4 & 7; if (pia.changed[1] & pia.output[1] & 0x80) low = pia.output[0]; }
        if (pia.c2_changed[0] && !pia.line[0].c2) {                                     // eight rows of sixteen
            rows[0].write(row, low, now, light[0].data()); rows[1].write(row, high, now, light[1].data()); for (size_t i = 0; i < 128; i++) out.lamp[i] = light[i >> 3 & 1][i / 16 * 8 + i % 8];
        }
        if (pia.c2_changed[1] && !pia.line[1].c2) ticks = true;
    }
    uint8_t switches(const std::array<uint8_t, 32> &in) const { return (uint8_t)((in[2] >> row & 1) << 7 | (in[1] >> row & 1) << 6 | (in[0] >> row & 1) << 5); }
    // True when the regular interrupt is due.
    bool run(int cycles, int step, int tick, const uint8_t *picture) {
        if (picture_wait > 0 && (picture_wait -= cycles) <= 0) { std::copy_n(picture, FRAME_BYTES, out.frame.begin()); out.frame_turned = true; }
        if ((reel_time += cycles) >= step) { reel_time -= step; messages.step(); }
        if (!ticks || (tick_time += cycles) < tick) return false;
        tick_time -= tick; return true;
    }
    void show() { for (size_t i = 0; i < REELS; i++) out.reel[i] = reel[i].shown(); }
    const Game &game; Outputs &out; Pia6821 pia{}; std::array<Reel, REELS> reel; ReelMessages messages; std::array<LampRow, 2> rows; std::array<std::array<uint8_t, 64>, 2> light{}; uint8_t low = 0, high = 0; int row = 0, picture_wait = 0, reel_time = 0, tick_time = 0; bool ticks = false;
};
struct Tones {                                                                          // two chips for sound, whose lines the program moves by itself
    std::array<Ay8910, 2> chip{ Ay8910(CLOCK), Ay8910(CLOCK) }; uint8_t data = 0; double heard = 0; float rest = 0;
    void reset() { for (Ay8910 &c : chip) c.reset(); data = 0; }
    void control(uint8_t v) { for (size_t i = 0; i < 2; i++) if (v & (i ? 4 : 8) && v & 1) { if (v & 2) chip[i].select(data & 15); else chip[i].write(data); } }
    void run(int cycles, std::vector<int16_t> &to) { for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) { const float v = (chip[0].next(1.0 / SOUND_RATE) + chip[1].next(1.0 / SOUND_RATE)) * 0.5f; rest += (v - rest) * 0.001f; to.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f)); } }
};
class Common : public Machine {
public:
    explicit Common(const Game &g, int shift) : game(g), front(g, out, shift) {}
    CoinTimes coin_times() const override { return { 2, 100, 5, 0 }; }
    void turn(Switch which, bool on) override { static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on); }
protected:
    void coils(uint8_t v) { for (size_t i = 0; i < 4; i++) out.lamp[0x100 + i] = v >> i & 1 ? 255 : 0; }
    const Game &game; Front front; Tones tones; DataPort port; uint64_t now = 0; double budget = 0;
};

class Mach2000A final : public Common, private Processor {
public:
    explicit Mach2000A(const Game &g) : Common(g, 8) { load(g.roms, rom); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin()); reset(); }
    void reset() override { front.reset(); tones.reset(); port.reset(); wire = {}; now = 0; late = nmi = false; late_time = 0; out.lamp = {}; out.meters = 0; restart(); }
    void run(int microseconds) override { for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); } front.show(); }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 100000; }
private:
    static constexpr int REEL_STEP = 4300, TICK = 6000, LATE = 25000, PICTURE_TIME = 2700, BIT = 1666;       // the data port runs at 1200 bits a second
    uint32_t wanted(bool open) override {
        if (nmi) { nmi = false; return NMI; } if (!open) return NO_INTERRUPT;
        return compared() ? TIMER1 : counted() ? TIMER2 : late && chip.control5 & 2 ? IRQ2 : (chip.serial_control & 0x24) == 0x24 ? SERIAL : NO_INTERRUPT;
    }
    void devices(int cycles) {
        hd6303_run(&chip, (uint32_t)cycles); chip.sent_ready = 0; tones.run(cycles, sound);
        if (front.run(cycles, REEL_STEP, TICK, &ram[PICTURE])) nmi = true;
        if ((late_time += cycles) >= LATE) { late_time -= LATE; late = true; }
        if (wire.wait && (wire.wait -= cycles) <= 0) {                                  // the program sends its characters a bit at a time: a start bit, eight bits and one for parity
            const bool level = chip.port6 & 0x20; wire.wait += BIT;
            if (!wire.at) { wire.at = 1; if (level) wire = {}; } else if (wire.at <= 8) { wire.value = (uint8_t)(wire.value >> 1 | (level ? 0x80 : 0)); wire.at++; } else if (wire.at == 9) wire.at++; else { port.receive(wire.value, (int64_t)now, CLOCK); wire = {}; }
        }
    }
    uint8_t read(uint32_t a) override {
        if (a >= 0x2000) return rom[a]; if (a < 0x30 || a > 0x3B) return ram[a]; if (a >= 0x38) return front.pia_in(a);
        if (a == 0x30) return inputs[4] | 0x40; return 0;
    }
    void write(uint32_t a, uint8_t v) override {
        if (a >= 0x2000) { strange++; return; } if (a < 0x30 || a > 0x3B) { ram[a] = v; if (a >= PICTURE && a < PICTURE + 0xF5) front.picture_wait = PICTURE_TIME; return; }
        if (a >= 0x38) { front.pia_out(a, v, now); return; }
        switch (a & 7) { case 1: coils(v); return; case 2: tones.control(v); return; case 3: tones.data = v; return; case 5: out.meters = v; return; case 6: late = false; return; }
    }
    uint8_t port_read(uint32_t p) override {
        if (p == 2) return (uint8_t)(front.switches(inputs) | (game.switches[1] >> (7 - front.row) & 1) << 1 | (game.switches[0] >> (7 - front.row) & 1));
        return p == 5 ? (uint8_t)((chip.port5 & 0xDF) | (out.meters ? 0 : 0x20)) : chip.port6 | 7;
    }
    void port_write(uint32_t p, uint8_t v, uint8_t changed) override {
        const uint8_t fell = changed & ~v; if (p == 6 && fell & 0x20 && !wire.wait) wire = { BIT / 2, 0, 0 };
        if (p == 5 && fell & 0x40) front.high = front.pia.output[0]; if (p == 5 && fell & 0x10) front.messages.start();
    }
    bool send(uint8_t v) override { front.messages.write(v); return true; }
    bool take(uint8_t &v) override { return front.messages.read(v); }
    static constexpr uint32_t PICTURE = 0x1F00;
    struct Wire { int wait = 0, at = 0; uint8_t value = 0; } wire; std::array<uint8_t, 0x2000> ram{}; int late_time = 0; bool late = false, nmi = false;
};

class Mach2000E final : public Common {
public:
    explicit Mach2000E(const Game &g) : Common(g, 0), head(*this), hands(*this) {
        Processor::load(g.roms, head.rom); Processor::load(g.slave_roms, hands.rom);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), head.ram.size()), head.ram.begin()); if (g.memory.size() > head.ram.size()) std::copy_n(g.memory.begin() + (ptrdiff_t)head.ram.size(), std::min(g.memory.size() - head.ram.size(), sizeof head.chip.ram), head.chip.ram);
        reset();
    }
    void reset() override { front.reset(); tones.reset(); port.reset(); now = 0; to_head = to_hands = answer = 0; hands.nmi = false; head.late = false; head.late_time = head.turns = head.turn_line = head.lines = 0; out.lamp = {}; out.meters = 0; head.restart(); hands.restart(); }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) {
            const int cycles = head.instruction(); budget -= cycles; now += (uint64_t)cycles; head.devices(cycles);
            for (behind += cycles; behind > 0;) { const int c = hands.instruction(); behind -= c; hd6303_run(&hands.chip, (uint32_t)c); hands.chip.sent_ready = 0; if (front.run(c, REEL_STEP, TICK, &hands.ram[0x700])) hands.nmi = true; }
            tones.run(cycles, sound);
        }
        front.show();
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> v(head.ram.begin(), head.ram.end()); v.insert(v.end(), head.chip.ram, head.chip.ram + sizeof head.chip.ram); v.resize(0x940); return v; }
    uint32_t place() const override { return head.cpu.pc; }
    bool alive() const override { return head.strange + hands.strange < 100000; }
private:
    static constexpr int REEL_STEP = 2400, TICK = 0x1000, LATE = 3500, PICTURE_TIME = 2000;
    struct Head final : Processor {                                                     // the game, the sound and the clock
        explicit Head(Mach2000E &m) : board(m) {}
        void devices(int cycles) {
            hd6303_run(&chip, (uint32_t)cycles); if (chip.sent_ready) { chip.sent_ready = 0; board.port.receive(chip.sent, (int64_t)board.now, CLOCK); }
            if (board.port.answers((int64_t)board.now) && board.game.data_port) hd6303_receive(&chip, DataPort::ACKNOWLEDGE);
            if ((late_time += cycles) > LATE) { late_time -= LATE; late = true; turn_line = 0; if (++turns >= 4 && chip.port2 & 2) { turn_line = 4; turns = 0; } }
        }
        bool same() const { return !((board.inputs[4] ^ lines) & 15); }
        uint32_t wanted(bool open) override {
            if (!open) return NO_INTERRUPT; if (!same() && chip.control5 & 1) return IRQ1; if (compared()) return TIMER1; if (counted()) return TIMER2; if ((chip.timer1_control & 0x24) == 0x24) return OUTPUT_COMPARE;
            if (late && chip.control5 & 2) { late = false; return IRQ2; } return (chip.serial_control & 0x24) == 0x24 ? SERIAL : NO_INTERRUPT;
        }
        uint8_t read(uint32_t a) override {
            if (a >= 0x8000) return rom[a]; if (a >= 0x2000 && a < 0x2800) return ram[a - 0x2000]; if (a >= 0x200 && a < 0x212) return clock_read(a - 0x200);
            if (a == 0x30) return board.answer | 0x88 | (board.out.meters ? 0 : 2); if (a == 0x36) return board.inputs[4] | 0x80; if (a < 0x30 || a > 0x37) strange++; return 0;
        }
        void write(uint32_t a, uint8_t v) override {
            if (a >= 0x2000 && a < 0x2800) { ram[a - 0x2000] = v; return; } if (a == 0x210) clock_mode[1] = v; if (a == 0x211) clock_mode[0] = v; if (a < 0x30 || a > 0x37) return;
            switch (a & 7) { case 1: board.coils(v); return; case 2: board.tones.control(v); return; case 3: board.tones.data = v; return; case 5: board.out.meters = v; return; case 7: lines = v & 15; return; }
        }
        uint8_t port_read(uint32_t p) override { return p == 2 ? chip.port2 : p == 5 ? (uint8_t)((chip.port5 & 0xFE) | same() | turn_line) : board.to_head; }
        void port_write(uint32_t p, uint8_t v, uint8_t changed) override {
            if (p == 2) { if (changed & ~v & 2) turn_line = 0; if (changed & v & 1) board.tones.reset(); }
            if (p == 6) { board.to_hands = v; if ((chip.control6 & 0x30) == 0x30 && board.hands.chip.control6 & 8) board.hands.chip.control6 |= 0x80; }
        }
        uint8_t clock_read(uint32_t r) {
            const std::time_t t = std::time(nullptr); std::tm d{}; if (const std::tm *l = std::localtime(&t)) d = *l;
            switch (r) { case 1: return (uint8_t)(clock_mode[0] & 4 ? d.tm_hour : d.tm_hour % 12 | (d.tm_hour > 11 ? 0x80 : 0)); case 2: return (uint8_t)d.tm_min; case 3: return (uint8_t)d.tm_sec; case 4: return (uint8_t)(d.tm_mon + 1); case 5: return (uint8_t)d.tm_mday; case 6: return (uint8_t)(d.tm_year % 100); case 7: return (uint8_t)d.tm_wday;
            case 0x10: { const bool new_second = d.tm_sec != second; second = d.tm_sec; return new_second ? 8 : 0; } }
            return 0;
        }
        Mach2000E &board; std::array<uint8_t, 0x800> ram{}; std::array<uint8_t, 2> clock_mode{}; int late_time = 0, turns = 0, second = -1; uint8_t turn_line = 0, lines = 0; bool late = false;
    };
    struct Hands final : Processor {                                                    // lamps, buttons, reels and the picture
        explicit Hands(Mach2000E &m) : board(m) {}
        uint32_t wanted(bool open) override { if (nmi) { nmi = false; return NMI; } if (!open) return NO_INTERRUPT; return (chip.control6 & 0xC0) == 0xC0 ? IRQ1 : compared() ? TIMER1 : counted() ? TIMER2 : NO_INTERRUPT; }
        uint8_t read(uint32_t a) override { if (a >= 0x8000) return rom[a]; if (a >= 0x4000 && a < 0x4800) return ram[a - 0x4000]; if (a >= 0x30 && a < 0x34) return board.front.pia_in(a); strange++; return 0; }
        void write(uint32_t a, uint8_t v) override { if (a >= 0x4000 && a < 0x4800) { ram[a - 0x4000] = v; if (a >= 0x4700) board.front.picture_wait = PICTURE_TIME; } else if (a >= 0x30 && a < 0x34) board.front.pia_out(a, v, board.now); }
        uint8_t port_read(uint32_t p) override { const int row = board.front.row; return p == 2 ? (uint8_t)(board.front.switches(board.inputs) | (board.game.switches[0] >> row & 1) << 1 | (board.game.switches[1] >> row & 1)) : p == 5 ? chip.port5 | 0xC0 : board.to_hands; }
        void port_write(uint32_t p, uint8_t v, uint8_t changed) override {
            if (p == 6) board.to_head = v; if (p != 5) return;
            if (changed & v & 4) board.front.high = board.front.pia.output[0]; if (changed & 0x20) { board.answer = v & 0x20 ? 0x10 : 0; if (!(v & 0x20)) board.head.chip.control6 |= 0x80; }
            if (changed & ~v & 2) board.front.messages.start();
        }
        bool send(uint8_t v) override { board.front.messages.write(v); return true; }
        bool take(uint8_t &v) override { return board.front.messages.read(v); }
        Mach2000E &board; std::array<uint8_t, 0x800> ram{}; bool nmi = false;
    };
    Head head; Hands hands; uint8_t to_head = 0, to_hands = 0, answer = 0; int behind = 0;
};
}
std::unique_ptr<Machine> make_mach2000a(const Game &g) { return std::make_unique<Mach2000A>(g); }
std::unique_ptr<Machine> make_mach2000e(const Game &g) { return std::make_unique<Mach2000E>(g); }
