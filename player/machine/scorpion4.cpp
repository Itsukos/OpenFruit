/* Bell-Fruit Scorpion 4 (1996): a 68307 with two serial chips for coins and reels, a YMZ280B for sound, a clock, memory for settings and a security chip on an I2C bus.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "bd1.h"
#include "bfm.h"
#include "cctalk.h"
#include "chance.h"
#include "dataport.h"
#include "dotboard.h"
#include "m68307.h"
#include "secmeter.h"
#include <cstring>
extern "C" {
#include "../../src/chips/duart68681.h"
}
namespace {
enum Setting { SECURITY = 5, HOPPER = 0x18, COIN_MECH = 0x19, HAS_SEC = 0x1E, NOTE_READER = 0x31, DIGIT_ORDER = 0x38, MATRIX_BUSY = 0x34, SWAPPED_SENSORS = 0x3D, CHANCE_BOARD = 0x4A, CABINET = 0x8F, HOPPER_MODELS, ACCEPTORS };
constexpr uint32_t CLOCK = 16670000; constexpr int TICK = 15000, HOPPER_TICK = 0x411E, BLINK = 100000, WATCHDOG = 33340000;
constexpr uint8_t reversed(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) r = (uint8_t)(r << 1 | (v >> i & 1)); return r; }

// Philips PCF8583: the time, and 240 bytes that a battery keeps. The time is that of the computer.
struct Clock {
    std::array<uint8_t, 256> ram{}; uint8_t place = 0;
    void write(bool first, uint8_t v) {
        if (first) { place = v; return; }
        if (place == 9) { std::tm t = time_now(); ram[9] = (uint8_t)((v & 0x7F ? (t.tm_year - 96) & 0x7F : 0) | (v & 0x80)); } else ram[place] = v;      // where the programs keep the year: since 1996
        place++;
    }
    uint8_t read() {
        const uint8_t p = place++; if (!p || p > 8) return ram[p];
        const std::tm t = time_now(); switch (p) { case 2: return bcd(t.tm_sec); case 3: return bcd(t.tm_min); case 4: return bcd(t.tm_hour); case 5: return (uint8_t)(bcd(t.tm_mday) | (ram[0] & 8 ? 0 : (ram[9] & 3) << 6)); case 6: return (uint8_t)(bcd(t.tm_mon + 1) | t.tm_wday << 5); }
        return 0;
    }
};
struct Memory {                                                                         // 24C64: 8 KB for settings
    std::array<uint8_t, 8192> data{}; unsigned at = 0;
    void write(int n, uint8_t v) { if (!n) at = (unsigned)v << 8; else if (n == 1) at = (at & 0x1F00) | v; else { data[at & 0x1FFF] = v; at = (at & 0x1FE0) | ((at + 1) & 0x1F); } }
    uint8_t read() { return data[at++ & 0x1FFF]; }
};
// A motor for each of two hoppers, and the sensors of the coins that fall out. A tick is about a millisecond.
struct Hoppers {
    struct Motor { bool on = false, coin = false; int wait = 0; void drive(bool v) { if (v && !on) { wait = 30; coin = false; } on = v; if (!v) coin = false; } void tick() { if (on && --wait <= 0) { coin = !coin; wait = coin ? 20 : 150; } } } motor[2];
    int kind = 0; uint8_t enable = 0; bool power = false, second = false;
    void drive() { motor[0].drive(power && enable & 5 && second); motor[1].drive(power && enable & 2 && second); }
    uint8_t lines() const {
        const int one = motor[0].coin ^ (power && (enable & 9) == 9), two = motor[1].coin ^ (power && (enable & 10) == 10);
        switch (kind & 0x50) { case 0x10: return (uint8_t)(one * (enable & 5) | two * 2); case 0: return (uint8_t)((one | two * 2) ^ (second ? 3 : 0)); }
        return (uint8_t)(one * 2 | (two ^ (int)motor[1].on));
    }
};

class Scorpion4 final : public Machine68307 {
public:
    explicit Scorpion4(const Game &g) : Machine68307(CLOCK), game(g), setting{ &g }, lights(out, setting(DIGIT_ORDER)) {
        const size_t block = 0x80000;
        if (g.roms.size() == 1) rom = g.roms[0]; else for (size_t k = 0; k < g.roms.size(); k++) { size_t base = k / 2 * 2 * block; const auto &f = g.roms[k]; if (rom.size() < base + 2 * f.size()) rom.resize(base + 2 * f.size(), 0xFF); for (size_t i = 0; i < f.size(); i++) rom[base + 2 * i + !(k & 1)] = f[i]; }      // the first of a pair has the lower half of each word
        if (rom.size() < 0x1000) rom.resize(0x1000, 0xFF);
        // What the batteries keep. The files of MFME have it in three parts, ours in one.
        auto take = [](const std::vector<uint8_t> &from, size_t at, auto &to) { if (from.size() > at) std::copy_n(from.begin() + (std::ptrdiff_t)at, std::min(from.size() - at, to.size()), to.begin()); };
        take(g.memory, 0, ram); if (g.memory.size() > ram.size()) { take(g.memory, ram.size(), time.ram); take(g.memory, ram.size() + time.ram.size(), settings.data); } else { take(g.clock, 0, time.ram); take(g.settings, 0, settings.data); }
        for (size_t i = 0; i < 16; i++) security.key[i] = (uint8_t)(g.setting(SECURITY, 0, (int)i / 4) >> 8 * (i % 4));
        if (!security.key[0] && !security.key[1]) find_key();
        hoppers.kind = setting(HOPPER); sec_present = setting(HAS_SEC); notes = setting(NOTE_READER); swapped = setting(SWAPPED_SENSORS); sounds.rom = g.sound; matrix.rom = g.matrix_rom; if (matrix.present()) display.instead = [this](uint8_t v) { matrix.send(v); }; chance.model = (ChanceBoard::Model)std::clamp(setting(CHANCE_BOARD), 0, 2);
        coins.fit(g, false);
        coins.reply = [this](const std::vector<uint8_t> &m) { duart_queue_b(&duart[0], m.data(), (uint8_t)m.size(), 0); };
        for (size_t i = 0; i < 10; i++) { reel[i].setup_usual(g.reel[i], 5); }
        reset();
    }
    void reset() override {
        for (int i = 0; i < 2; i++) { Duart68681 &d = duart[i]; duart_reset(&d, i); d.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&d); }
        duart[0].sent[0] = { [](void *m, uint8_t v) { ((Scorpion4 *)m)->chance.ask(v); }, this };
        duart[0].sent[1] = { [](void *m, uint8_t v) { auto *s = (Scorpion4 *)m; s->coins.receive(v); duart_receive_b(&s->duart[0], v); }, this };
        now = 0; watchdog = WATCHDOG; coins.reset(); port.reset(); display.reset(); matrix.reset(); sounds.reset(); sec = {}; for (auto &m : hoppers.motor) m = {}; hoppers.enable = 0; hoppers.power = hoppers.second = false; volume = 100; volume_lines = 0; tick = pending = false; row = 0; status = 0; meter_lines = 0; out.meters = 0; reset_chip(); turn_reels();
    }
    bool serial_coin(bool note, int number) override { return coins.insert(note ? CcTalk::NOTES : CcTalk::COINS, number); }
    CoinTimes coin_times() const override { return { 12, 100, 100, 0 }; }
    bool reader_note(int number) override { return number <= 3 && coin(0x100u | (uint32_t)(14 * 8 + 8 - number)); }
    void turn(Switch which, bool on) override {
        // The doors have contacts of their own, closed with the door. The settings give their bits, not the number of an input.
        if (which == REFILL_KEY) contacts = (uint8_t)((contacts & ~1) | (on ? 1 : 0));
        else if (which == TEST_BUTTON) { if (int n = setting(TEST_INPUT, 0xFF); n != 0xFF) press(n, on); }
        else { int own = setting(which == BACK_DOOR ? BACK_DOOR_INPUT : CASH_DOOR_INPUT, 0xFF); if (own == 0xFF) own = which == BACK_DOOR ? 6 : 8; contacts = (uint8_t)(on ? contacts & ~own : contacts | own); }
    }
    uint8_t contacts = 0x0E;
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> m(ram.begin(), ram.end()); m.insert(m.end(), time.ram.begin(), time.ram.end()); m.insert(m.end(), settings.data.begin(), settings.data.end()); return m; }
private:
    // Chip selects: ROM, the board with its memory, the serial chips, and the note reader with two more reels.
    uint32_t outside_read(int s, uint32_t a, int size) override {
        uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | byte(s, a + (uint32_t)i, size); return v;
    }
    uint8_t byte(int s, uint32_t a, int size) {
        if (s == 1) { a &= 0x1FFFFF; return a < rom.size() ? rom[a] : 0xFF; }
        if (s == 2) return a < ram.size() ? ram[a] : size == 1 ? board_read(a) : 0;
        if (s == 3) { if (a < 0x20) { duart_set_inputs(&duart[0], sensors()); return duart_read(&duart[0], a >> 1 & 15); } if (a >= 0x4000 && a < 0x4020) return duart_read(&duart[1], a >> 1 & 15); return 0xFF; }
        if ((a & 0xC000) == 0x8000) return notes ? (uint8_t)((~note_lines & 0x80) | note_shown() | 1) : 0xFF;
        if ((a & 0xC000) == 0xC000) { uint8_t t = (uint8_t)(tabs() >> 6 & 3); static constexpr uint8_t other[4] = { 0, 1, 3, 2 }; return swapped ? other[t] : t; }
        return 0xFF;
    }
    void outside_write(int s, uint32_t a, int size, uint32_t v) override {
        if (s == 2 && a >= ram.size()) { if (size == 1) board_write(a, (uint8_t)v); return; }
        for (int i = 0; i < size; i++) {
            const uint8_t b = (uint8_t)(v >> 8 * (size - 1 - i)); const uint32_t p = a + (uint32_t)i;
            if (s == 2) { if (p < ram.size()) ram[p] = b; }
            else if (s == 3) { if (p < 0x20) { uint8_t was = duart[0].outputs; duart_write(&duart[0], p >> 1 & 15, b); if (was != duart[0].outputs) { pair(4, (uint8_t)~duart[0].outputs); turn_reels(); } } else if (p >= 0x4000 && p < 0x4020) duart_write(&duart[1], p >> 1 & 15, b); }
            else if (s == 4) { if ((p & 0xC000) == 0xC000) { pair(6, b); turn_reels(); } else if ((p & 0xC000) == 0x8000 && notes) note_write(b); }
        }
    }

    /* The board: switches, lamps, digits, sound, hoppers and meters. */
    uint8_t board_read(uint32_t o) {
        const size_t n = o >> 4 & 15;
        switch (o & 0x1FF00) {
        case 0x10000: {
            if (n > 7) return 0xFF;
            uint8_t v = (uint8_t)((inputs[n] & 0x1F) | inputs[n + 8] << 5);
            switch (n) { case 3: { static constexpr uint8_t stake[] = { 0, 8, 16, 24, 4, 0, 0, 0 }; return v | stake[game.stake & 7]; }
                case 4: return (uint8_t)((inputs[4] & 0x1F) | (inputs[8] & 0x18) << 2); case 5: return (uint8_t)((inputs[5] & 0x1F) | game.jackpot | (inputs[9] & 0x18) << 2); case 6: return (uint8_t)((inputs[6] & 0x1F) | game.percentage | (inputs[10] & 0x18) << 2); }
            return v;
        }
        case 0x10200: switch (o & 0xF0) {
            case 0x40: if (o & 1) return (uint8_t)((hoppers.second ? 0x40 : 0) | 0x20 | (inputs[13] & 0x9F) | (setting(CABINET) == 1 ? 4 : 0) | (hoppers.kind == 0x50 ? (hoppers.enable & 8 ? 1 : 0) | 2 : hoppers.lines()));
                { uint8_t v = (uint8_t)~(inputs[12] ^ 0xC0 ^ lockout); return sec_present ? (uint8_t)((v & 0xBF) | sec.answer << 6) : v; }
            case 0x90: tick = false; return 0xFF;
            case 0xE0: return (uint8_t)((status ? 0 : 0x80) | tick | row << 3);
            } return 0xFF;
        case 0x11000: { const uint8_t one = game.switches[0], two = game.switches[1]; switch (n) { case 0: return one & 0x1F; case 1: return (uint8_t)(one >> 5 | (two & 3) << 3); case 2: return two >> 2 & 0x1F; case 3: return two >> 7; case 4: return (uint8_t)(contacts | inputs[16]); case 5: case 6: case 7: return 0; case 14: return 0x80; } return 0xFF; }
        case 0x11200: if (n == 4) return o & 2 ? sounds.status() : sounds.read(); return 0xFF;
        }
        return 0xFF;
    }
    void board_write(uint32_t o, uint8_t v) {
        watchdog = WATCHDOG;
        const size_t n = o >> 4 & 15, r = (size_t)row;
        switch (o & 0x1FF00) {
        case 0x10000: lights.lamps(n, v); return; case 0x10100: lights.lamps(n + 16, v); return;
        case 0x10200: switch (n) { case 0: case 1: case 2: case 3: lights.lamp_which(n, r, v); return;
            case 15: for (size_t i = 0; i < 6; i++) out.lamp[0x100 + i] = v >> i & 1 ? 255 : 0; return; } return;
        case 0x10300: switch (n) {
            case 0: hoppers.enable = v; hoppers.drive(); return; case 1: hoppers.power = v == 'M'; hoppers.drive(); return;
            case 3: if (sec_present) sec_clock(v); else meters((uint8_t)((meter_lines & 0xC0) | (v & 0x3F))); return;
            case 6: lights.lamp_level(r, v); return; case 7: status = v; return;
            } return;
        case 0x11000: lights.digit(n, v, true); return;
        case 0x11100: lights.upper_digit(n, v); return;
        case 0x11200: switch (n) {
            case 0: case 1: case 2: case 3: lights.light_which(n, r, v); return;
            case 4: if (o & 2) sounds.write(v); else sounds.select(v); return; } return;
        case 0x11300: switch (n) {
            case 0: if ((volume_lines ^ v) & 4) lockout = v & 4 && setting(COIN_MECH) ? 0x20 : 0; if (~volume_lines & v & 1) volume = std::clamp(volume + (v & 2 ? -1 : 1), 0, 100); volume_lines = v; return;
            case 1: hoppers.second = v == 'M'; hoppers.drive(); return;
            case 3: if (sec_present) { sec.on(!(v & 0x20)); sec_data = !(v & 0x10); } else meters((uint8_t)((meter_lines & 0x3F) | (v & 0x30) << 2)); if (reel[3].drive_bfm(v & 15)) turn_reels(); return;
            case 6: lights.light_level(r, v); return;
            } return;
        }
    }
    void meters(uint8_t v) { meter_lines = v; out.meters = v; }
    void sec_clock(uint8_t v) { sec.clock(sec_data, !(v & 0x20), now); }

    /* Reels: four lines for each motor, two motors for each byte. */
    void pair(size_t first, uint8_t v) { reel[first].drive_bfm(v & 15); reel[first + 1].drive_bfm(v >> 4); }
    void turn_reels() { for (size_t i = 0; i < 10; i++) if (reel[i].present()) out.reel[i] = reel[i].shown(); }
    unsigned tabs() const { unsigned v = 0; for (size_t i = 0; i < 8; i++) if (reel[i].present() && reel[i].tab()) v |= 1u << i; return v; }
    uint8_t sensors() const { uint8_t v = tabs() & 0x3F; if (swapped) v |= (uint8_t)(((inputs[15] ^ 1) & 1) << 5); return v; }

    /* Lines of the processor. */
    void port_a_out(uint8_t, uint8_t v) override { pair(0, v); turn_reels(); }
    void port_b_out(uint16_t changed, uint16_t v) override {
        out.lamp[RowLights::LIGHTS + 0x100] = v & 0x80 ? 255 : 0; if (reel[2].drive_bfm(v >> 8 & 15)) turn_reels();
        if (changed & 0x4000) { display.reset_line(v & 0x4000); if (!(v & 0x4000)) matrix.reset(); } if (changed & 0x1000) display.clock(v & 0x1000, !(v & 0x2000));
    }
    uint16_t port_b_in() override { return (uint16_t)((tick || waiting(0) || waiting(1) ? 0 : 0x8000) | (!sec_present && !meter_lines ? 0x40 : 0)); }
    bool waiting(size_t i) const { return duart[i].isr & duart[i].imr; }
    void serial(uint8_t v) override { if (game.data_port) port.receive(v, (int64_t)now, (int32_t)CLOCK); }
    void bus_write(uint8_t device, int at, uint8_t v) override { switch (device) { case 0x12: security.write(at - 0x12, v); return; case 0xA2: time.write(at == device, v); return; case 0xA8: settings.write(at - device, v); return; } }
    uint8_t bus_read(uint8_t device, int at) override { switch (device) { case 0x12: at -= 0x12; return at >= 0 && at < 8 ? security.answer[(size_t)at] : at == 0xC ? 2 : at == 0xD ? 0xD7 : 0; case 0xA2: return time.read(); case 0xA8: return settings.read(); } return 0xFF; }

    /* A note reader with three lines that say which note it has. */
    void note_write(uint8_t v) {
        const uint8_t down = note_lines & ~v; note_lines = v; if (down & 8) { note_until = now + 0x7F2E98; note_visible = false; } if (down & 0x10) note_until = now, note_visible = false;
    }
    uint8_t note_shown() { if (now >= note_until) { note_visible = !note_visible; note_until = now + 0x196FB8; } return note_visible ? (uint8_t)(reversed(inputs[14]) * 2 & 0xE) : 0; }

    void before() override { if (key_place && (regs.pc & 0x1FFFFF) == key_place) take_key(); }
    void devices(int cycles) override {
        if ((watchdog -= cycles) <= 0) { reset(); return; }                             // some programs stop and wait for this after they cleared their memory
        if ((ticks += cycles) >= TICK) { ticks -= TICK; tick = pending = true; row = (row + 1) & 15; }
        if (interrupt(pending || waiting(0) || waiting(1))) pending = false;
        if (chance.ready() && !duart[0].rx_wait[0]) duart_queue_character_a(&duart[0], chance.next());
        for (Duart68681 &d : duart) if (d.busy) duart_run(&d, cycles);
        if ((hopper_ticks += cycles) >= HOPPER_TICK) { hopper_ticks -= HOPPER_TICK; for (auto &m : hoppers.motor) m.tick(); }
        if ((coin_ticks += cycles) >= (int)(CLOCK / 5000)) { coin_ticks -= (int)(CLOCK / 5000); coins.run(200); if (coins.restart_wanted) { reset(); return; } }
        if (matrix.present()) {
            if ((matrix_ticks += cycles * (int64_t)DotBoard::CLOCK) >= (int64_t)CLOCK * 8) { const int n = (int)(matrix_ticks / CLOCK); matrix_ticks -= n * (int64_t)CLOCK; matrix.run(n); }
            if (matrix.busy != matrix_busy) { matrix_busy = matrix.busy; const int n = setting(MATRIX_BUSY, 0xFF); press(n == 0xFF ? 20 : n, matrix_busy); }
            if (matrix.changed) { matrix.changed = false; out.matrix = matrix.dots; }
        }
        display.run(cycles); if (display.changed) { display.changed = false; out.letters[0] = display.shown; }
        if (port.answers((int64_t)now)) uart68307_receive(&uart, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(std::clamp(sounds.next(1. / SOUND_RATE) * gain_of((float)volume / 100), -1.f, 1.f) * 30000));
    }

    /* The key of the security chip. If a layout has none, the program shows it: at a place that all have in common a register points to it. */
    void find_key() {
        static constexpr uint8_t one[] = { 2, 0x81, 0, 0, 0, 0xF, 0xD0 }, two[] = { 2, 0x80, 0, 0, 0, 0xF, 0xDE, 0x31, 8, 0 };
        for (size_t i = 0; i + sizeof two <= rom.size(); i += 2) if ((!std::memcmp(&rom[i], one, sizeof one) && (rom[i + 7] == 0x31 || rom[i + 7] == 0x34)) || !std::memcmp(&rom[i], two, sizeof two)) { key_place = (uint32_t)i; return; }
    }
    void take_key() { const uint32_t at = regs.dar[8 + (rom[key_place + 7] & 7)]; for (uint32_t i = 0; i < 16; i++) security.key[i] = (uint8_t)read(at + i, 1); key_place = 0; }

    const Game game; struct Reader { const Game *g; int operator()(int tag, uint32_t missing = 0) const { return (int)g->setting(tag, missing); } } setting; std::vector<uint8_t> rom; std::array<uint8_t, 0x10000> ram{};
    std::array<Duart68681, 2> duart{}; std::array<Reel, 10> reel; CcTalk coins; ChanceBoard chance; DataPort port; Bd1 display{ BLINK }; DotBoard matrix; int64_t matrix_ticks = 0; bool matrix_busy = false; Ymz280b sounds; SecMeter sec; Hoppers hoppers; SecurityChip security; Clock time; Memory settings; RowLights lights;
    int row = 0, volume = 100, ticks = 0, hopper_ticks = 0, coin_ticks = 0, watchdog = WATCHDOG; bool tick = false, pending = false, sec_present = false, sec_data = false, notes = false, note_visible = false, swapped = false; uint8_t status = 0, lockout = 0, volume_lines = 0, meter_lines = 0, note_lines = 0; uint32_t key_place = 0; uint64_t note_until = 0; double heard = 0;
};
}
std::unique_ptr<Machine> make_scorpion4(const Game &game) { return std::make_unique<Scorpion4>(game); }
