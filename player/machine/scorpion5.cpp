/* Bell-Fruit Scorpion 5 (about 2003): a ColdFire 5206 with two serial chips for coins and reels, a YMZ280B for sound, and on an I2C bus a clock, memory for settings, two security chips and the volume. Adder 5 is the same with a video board.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "adder5.h"
#include "bd1.h"
#include "bfm.h"
#include "cctalk.h"
#include "chance.h"
#include "dataport.h"
#include "m5206.h"
#include "secmeter.h"
#include <cstring>
extern "C" {
#include "../../src/chips/duart68681.h"
}
namespace {
enum Setting { SECURITY = 5, DIGIT_ORDER = 0x38, CARD_NUMBER = 0x57, ENCRYPTION = 0x5F, HOPPER_MODELS = 0x90, ACCEPTORS, SCREENS = 0x9D, OTHER_DISPLAY = 0xA5 };
constexpr int TICK = 0xA000, BLINK = 400000, HOPPER_WAIT = 60000;

// The second security chip answers four bytes. It mixes them with a key of eight.
void mix_four(std::array<uint8_t, 4> &v, const std::array<uint8_t, 8> &k) {
    auto turn = [&](int n) { while (n--) { uint32_t w = (uint32_t)(v[0] | v[1] << 8 | v[2] << 16) | (uint32_t)v[3] << 24; w = w >> 1 | w << 31; for (size_t i = 0; i < 4; i++) v[i] = (uint8_t)(w >> 8 * i); v[1]++; v[3] += 2; } };
    auto one = [&] { v[2] ^= k[3]; v[0] ^= k[6]; v[1] ^= k[0]; v[3] ^= k[1]; v[1] = (uint8_t)(v[2] + v[3]); };
    auto two = [&] { v[1] = (uint8_t)((k[7] ^ v[1]) + 0x17); v[3] = (uint8_t)((k[5] ^ v[3]) + 7); v[2] = (uint8_t)((k[2] ^ v[2]) + 0x19); v[0] = (uint8_t)((k[4] ^ v[0]) + 0x62); };
    auto three = [&] { v[1] += k[0]; v[3] += k[1]; v[2] -= k[2]; v[0] += k[3]; v[1] += k[4]; v[3] -= k[6]; v[0] += k[5]; v[2] += k[7]; };
    turn(5); one(); turn(7); three(); turn(5); two(); turn(1); one(); turn(6); three(); turn(6); two();
}
// A display of sixteen letters that some machines have instead of a BD1.
struct PlainLetters {
    uint32_t &here() { return shown.text[(size_t)(15 - at)]; }                          // the first letter is the last on the left
    Letters shown; int at = 0; bool changed = false;
    void reset() { *this = {}; clear(); shown.brightness = 31; }
    void clear() { shown.text.fill(' '); changed = true; }
    void byte(uint8_t v) {
        switch (v & 0xF0) { case 0xA0: at = v & 15; return; case 0xB0: if (v == 0xB0) clear(); return; case 0xE0: case 0xF0: shown.brightness = v & 0x10 ? 31 : 0; changed = true; return; }
        if (v & 0x80) return;
        changed = true; if (v == '.' || v == ',') here() = (here() & 0xFF) | (uint32_t)v << 8; else { at = (at + 1) & 15; here() = v; }
    }
};

class Scorpion5 final : public Machine5206 {
public:
    explicit Scorpion5(const Game &g) : game(g), setting{ &g }, lights(out, setting(DIGIT_ORDER)), screen{ unit(g, 0), unit(g, 1) } {
        const size_t block = 0x80000;
        if (g.roms.size() == 1) rom = g.roms[0]; else for (size_t k = 0; k < g.roms.size(); k++) { size_t base = k / 2 * 2 * block; const auto &f = g.roms[k]; if (rom.size() < base + 2 * f.size()) rom.resize(base + 2 * f.size(), 0xFF); for (size_t i = 0; i < f.size(); i++) rom[base + 2 * i + !(k & 1)] = f[i]; }
        // What the batteries keep. The files of MFME have it in four parts, ours in one.
        size_t at = 0; auto part = [&](auto &to, const std::vector<uint8_t> &other) { const bool whole = g.memory.size() > ram.size(); const auto &from = whole ? g.memory : other; const size_t start = whole ? at : 0; if (from.size() > start) std::copy_n(from.begin() + (std::ptrdiff_t)start, std::min(from.size() - start, to.size()), to.begin()); at += to.size(); };
        part(ram, g.memory); part(settings, g.settings); part(small, g.small); card[0x20] = 0x7B; part(card, g.card);
        for (size_t i = 0; i < 16; i++) security.key[i] = (uint8_t)(g.setting(SECURITY, 0, (int)i / 4) >> 8 * (i % 4));
        for (size_t i = 0; i < 8; i++) second_key[i] = (uint8_t)(g.setting(SECURITY, 0, 16 + (int)i / 4) >> 8 * (i % 4));
        if (!security.key[0] && !security.key[1]) find_key();
        other_display = setting(OTHER_DISPLAY) == 1; if (other_display) display.instead = [this](uint8_t v) { plain.byte(v); }; sounds.rom = g.sound; chance.model = ChanceBoard::ASKED; stream.model = ChanceBoard::STREAM;
        coins.fit(g); if (g.memory.size() > ram.size()) coins.set_keys(g.memory, at);
        coins.reply = [this](const std::vector<uint8_t> &m) { duart_queue_a(&duart[0], m.data(), (uint8_t)m.size()); };
        for (size_t i = 0; i < 10; i++) { reel[i].setup_usual(g.reel[i], 5); reels += g.reel[i].present; }
        for (const Item &i : g.layout.items) video |= i.kind == Kind::bfm_video;
        reset();
    }
    void reset() override {
        for (int i = 0; i < 2; i++) { Duart68681 &d = duart[i]; duart_reset(&d, i + 1); d.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&d); }
        duart[0].sent[0] = { [](void *m, uint8_t v) { auto *s = (Scorpion5 *)m; s->coins.receive(v); duart_receive_a(&s->duart[0], v); duart_wait_a(&s->duart[0], 3); }, this };
        duart[1].sent[1] = { [](void *m, uint8_t v) { ((Scorpion5 *)m)->chance.ask(v); }, this };
        now = 0; watchdog = 0; coins.reset(); port.reset(); display.reset(); second.reset(); plain.reset(); sounds.reset(); sec = {}; for (auto &s : screen) s.reset(); shown_unit = 0; volume = 255; tick = false; row = ticks = 0; hopper = 0; hopper_wait = 0; reel_lines = display_lines = 0; meter_lines = 0;
        time_control = timer_control = time_weekday = time_other = 0; address = 0; small_at = small_command = 0; card_command = card_at = card_place = 0; reset_chip(); turn_reels();
    }
    bool serial_coin(bool note, int number) override { return coins.insert(note ? CcTalk::NOTES : CcTalk::COINS, number); }
    CoinTimes coin_times() const override { return { 12, 100, 100, 0 }; }
    void turn(Switch which, bool on) override {                                         // the doors have contacts of their own, that are closed while the door is
        if (which == TEST_BUTTON) { if (int n = setting(TEST_INPUT, 0xFF); n != 0xFF) press(n, on); }
        else { const uint8_t bits = which == BACK_DOOR ? 6 : which == CASH_DOOR ? 8 : 1; doors = (uint8_t)(on == (which == REFILL_KEY) ? doors | bits : doors & ~bits); }
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> m(ram.begin(), ram.end()); m.insert(m.end(), settings.begin(), settings.end()); m.insert(m.end(), small.begin(), small.end()); m.insert(m.end(), card.begin(), card.end()); const auto k = coins.keys(); m.insert(m.end(), k.begin(), k.end()); return m; }
private:
    static VideoUnit unit(const Game &g, int n) {                                       // with a screen as the layout of an Adder 5 draws it, on its side or not
        static constexpr int sizes[4][2] = { { 600, 800 }, { 480, 640 }, { 800, 600 }, { 640, 480 } };
        if (g.system == "ADDER5") for (const Item &i : g.layout.items) if (i.kind == Kind::bfm_video && i.number == n) if (uint32_t s = i.own.number(1); s < 4) return VideoUnit(sizes[s][0], sizes[s][1]);
        return VideoUnit((int)g.setting(SCREENS, 600, n * 2), (int)g.setting(SCREENS, 800, n * 2 + 1));
    }
    // Chip selects: ROM, a serial chip, the board with its memory, and the memory of the video board.
    uint32_t outside_read(int s, uint32_t a, int size) override {
        uint32_t v = 0;
        switch (s) {
        case 0: a &= 0xFFFFFF; for (int i = 0; i < size; i++, a++) v = v << 8 | (a < rom.size() ? rom[a] : 0xFFu); return v;
        case 1: if (a >= 0x20 || size > 1) break; duart_set_inputs(&duart[0], (uint8_t)((tabs() & 0x3F) | 0xC0)); return duart_read(&duart[0], a >> 1 & 15);
        case 2: if (a < ram.size()) { for (int i = 0; i < size; i++, a++) v = v << 8 | ram[a & 0xFFFF]; return v; }
            if (size == 1) return board_read(a);
            return a >= 0x30000 && a < 0x30080 ? screen[0].status(a - 0x30000) : a >= 0xB0000 && a < 0xB0080 ? screen[1].status(a - 0xB0000) : 0;
        case 3: return screen[shown_unit].read(a, size);
        }
        return 0xFFFFFFFFu >> (32 - 8 * size);
    }
    void outside_write(int s, uint32_t a, int size, uint32_t v) override {
        if (s == 1) { if (size > 1 || a >= 0x20) return; duart_write(&duart[0], a >> 1 & 15, (uint8_t)v); if (duart[0].outputs_changed) { const uint8_t o = duart[0].outputs; if (duart[0].outputs_changed & 0x10 && reels < 5) hoppers(0x10, o & 0x10); reel[4].drive_bfm((uint8_t)~o & 15); reel[5].drive_bfm((uint8_t)~o >> 4); turn_reels(); } return; }
        if (s == 3) { screen[shown_unit].write(a, size, v); return; }
        if (s != 2) return;
        if (a < ram.size()) { for (int i = 0; i < size; i++) ram[(a + (uint32_t)i) & 0xFFFF] = (uint8_t)(v >> 8 * (size - 1 - i)); return; }
        VideoUnit *unit = a >= 0x30000 && a < 0x30100 ? &screen[0] : a >= 0xB0000 && a < 0xB0100 ? &screen[1] : nullptr; const uint32_t o = a & 0xFF;
        if (unit) { if (size == 1) unit->command(o, (uint8_t)v); else if (size == 2) unit->setup(o, (uint16_t)v); else unit->order(o, v); } else if (size == 1) board_write(a, (uint8_t)v);
    }

    /* The board: switches, lamps, digits, sound, hoppers and meters. */
    uint8_t board_read(uint32_t a) {
        const size_t n = a >> 4 & 15; const uint8_t one = game.switches[0], two = game.switches[1];
        switch (a & 0xFF0F00) {
        case 0x10000: {
            const int bits[8] = { one << 5, one, (two & 0xFC) << 3, two >> 2, (one & 0xD8) << 2, (two & 0xFB) << 5 | (one & 0x80), (two & 0x60) | (two & 0x10) << 3, 0 };
            return n > 7 ? 0xFF : (uint8_t)~((bits[n] & 0xE0) | ((inputs[12] | doors) & 0x1F));
        }
        case 0x10200: return (a & 0xFF) == 0x44 ? sounds.read() : (a & 0xFF) == 0x46 ? sounds.status() : 0xFF;
        case 0x20000: {
            if (n > 7) return 0xFF;
            static constexpr uint8_t percentage[16] = { 0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15 }, stake[8] = { 0, 4, 2, 6, 1, 3, 7, 0 };
            const uint8_t upper[4] = { inputs[8], (uint8_t)(percentage[game.percentage & 15] | inputs[9]), (uint8_t)(inputs[10] | game.jackpot), (uint8_t)(stake[game.stake & 7] | inputs[11]) };
            return (uint8_t)~((inputs[n] & 0x1F) + (n < 4 ? upper[n] << 5 : (upper[n - 4] & 0x18) << 2));
        }
        case 0x20200: switch (a & 0xF0) {
            case 0x40: { static constexpr uint8_t lines[4] = { 0, 1, 3, 2 }; return (uint8_t)((inputs[15] & 1) << 2 | lines[inputs[20] & 3]); }
            case 0x90: case 0xB0: tick = false; return 0xFF;
            case 0xE0: return (uint8_t)((tick ? 3 : 0) | 0x80 | row << 3);
            } return 0xFF;
        }
        return (a & 0xFF0000) == 0x800000 ? duart_read(&duart[1], a >> 1 & 15) : 0xFF;
    }
    void board_write(uint32_t a, uint8_t v) {
        if (a >= 0x800000 && a < 0x800030) { duart_write(&duart[1], a >> 1 & 15, v); return; }
        if (a >= 0x130000 && a < 0x130010) { shown_unit = v != 0; return; }
        const size_t n = a >> 4 & 0x3F, r = (size_t)row;
        if (a >= 0x20000 && a < 0x21400) switch (n) {
        default: if (n < 32) lights.lamps(n, v); return;
        case 0x20: case 0x21: case 0x22: case 0x23: lights.lamp_which(n & 3, r, v); return;
        case 0x2F: { if (other_display) v ^= 5; const uint8_t changed = display_lines ^ v; display_lines = v; if (changed & 4) { display.reset_line(v & 4); if (!(v & 4)) plain.reset(); } if (changed & 7) display.clock(v & 1, !(v & 2)); if (changed & 0x20) second.reset_line(v & 0x20); if (changed & 0x38) second.clock(v & 8, !(v & 0x10)); return; }
        case 0x30: if ((meter_lines ^ v) & 7) { sec.on(v & 4); sec.clock(v & 2, v & 1, now); } hoppers(8, v & 8); meter_lines = v; return;
        case 0x31: hoppers(4, v == 'M'); return;
        case 0x33: reel_lines = (uint8_t)(v >> 4 & 3); drive(0, v); return;
        case 0x36: lights.lamp_level(r, v); return;
        }
        if (a >= 0x10000 && a < 0x11400) switch (n) {
        default: if (n < 16) lights.digit(n, v, true); else if (n < 32) lights.upper_digit(n - 16, v); return;
        case 0x20: case 0x21: case 0x22: case 0x23: lights.light_which(n & 3, r, v); return;
        case 0x24: if (a & 2) sounds.write(v); else sounds.select(v); return;
        case 0x2F: drive(2, v >> 1); return;
        case 0x30: hoppers(1, v & 4); return;
        case 0x31: hoppers(2, v == 'M'); return;
        case 0x33: reel_lines = (uint8_t)((reel_lines & 3) | (v & 0x30) >> 2); drive(1, reel_lines); drive(3, v); return;
        case 0x36: lights.light_level(r, v); return;
        }
    }
    void hoppers(uint8_t bit, bool on) { const uint8_t v = (uint8_t)(on ? hopper | bit : hopper & ~bit); if (v != hopper) { hopper = v; hopper_wait = HOPPER_WAIT; } }
    void drive(size_t n, uint8_t v) { if (reel[n].drive_bfm(v & 15)) turn_reels(); }
    void turn_reels() { for (size_t i = 0; i < 10; i++) if (reel[i].present()) out.reel[i] = reel[i].shown(); }
    unsigned tabs() const { unsigned v = 0; for (size_t i = 0; i < 8; i++) if (reel[i].present() && reel[i].tab()) v |= 1u << i; return v; }
    bool waiting(size_t i) const { return duart[i].isr & duart[i].imr; }
    uint8_t port_in() override { return (uint8_t)(1 | sec.answer << 1); }
    void serial(int which, uint8_t v) override { if (!which && game.data_port) port.receive(v, (int64_t)now, (int32_t)CLOCK); }

    /* The I2C bus. */
    enum Device { COLOURS = 6, SECURITY_CHIP = 0x12, VOLUME = 0x20, SMALL_MEMORY = 0x36, CARD = 0xA4, SETTINGS = 0xAE, CLOCK_CHIP = 0xDE };
    void bus_start() override {                                                         // the clock chip also watches whether the program still runs
        if (timer_control & 0xE7) { watchdog = 0; return; }
        switch (timer_control & 0x18) { case 0: watchdog = 70000000; return; case 8: watchdog = 30000000; return; case 0x10: watchdog = 10000000; return; }
    }
    bool bus_answers(uint8_t d) override { return d == COLOURS || d == SECURITY_CHIP || d == VOLUME || d == SMALL_MEMORY || d == CARD || d == SETTINGS || d == CLOCK_CHIP; }
    void bus_stop(uint8_t d) override {
        if (d != COLOURS || message[0] != 3) return;
        const size_t light = RowLights::LIGHTS + 400u + (message[4] == 0xFF ? message[5] : message[4]); if (light < out.lamp.size()) out.lamp[light] = std::max({ message[1], message[2], message[3] });
    }
    void bus_write(uint8_t d, int at, uint8_t v) override {
        const int n = at - d;
        switch (d) {
        case COLOURS: if (n >= 0) message[(size_t)n & 31] = v; return;
        case SECURITY_CHIP: if (n < 16) four[(size_t)n & 3] = n < 4 ? v : four[(size_t)n & 3]; security.write(n, v); return;
        case VOLUME: if (!n) volume_register = v; else if (n == 1 && volume_register == 3) volume = v == 0x7F ? 0 : std::max(0, 255 - 5 * v); return;
        case SMALL_MEMORY:
            if (!n) small_command = v; else if (n == 1) { small_at = v; four[0] = v; } else if (small_command != 0xA3) small[small_at++] = v; else { if (n < 5) four[(size_t)n - 1] = v; if (n == 4) mix_four(four, second_key); } return;
        case CARD:
            if (!n) { card_command = v; card_at = card_place = 0; if (v == 'S') four_answer = four; return; }
            if (card_command == 'R') { four[card_at++ & 3] = v; if (card_at == 4) mix_four(four, second_key); } else if (card_command == 'U') card_place = v; else if (card_command == 'V') { if (n == 1) card_place = v; else if (n == 2) card[card_place & 127] = v; } return;
        case SETTINGS:
            if (!n) address = v; else if (n == 1) address = (address << 8 | v) & 0xFFFF; else { if (time_control & 2) settings[address & 0x1FF] = v; address = (address & 0x1FC0) | ((address + 1) & 0x3F); } return;
        case CLOCK_CHIP:
            if (!n) { address = v; return; } if (n == 1) { address = (address << 8 | v) & 0xFFFF; return; }
            if ((time_control & 6) != 6 && address != 0x3F) return;                     // it is locked
            switch (address) { case 0x10: timer_control = v & 0xF8; break; case 0x12: time_other = v & 0x3F; break; case 0x13: time_weekday = v & 7; break; case 0x3F: time_control = v; break; }
            address = (address & 0x38) | ((address + 1) & 7); return;
        }
    }
    uint8_t bus_read(uint8_t d, int at) override {
        const int n = at - d;
        switch (d) {
        case SECURITY_CHIP: {
            if (n >= 0 && n < 8) return security.answer[(size_t)n]; if (n >= 0x12 && n < 0x16) return (uint8_t)((uint32_t)setting(CARD_NUMBER) >> 8 * (0x15 - n));
            static constexpr uint8_t name[] = { 0x12, 0x34, 0x42, 0x46, 0x47, 0x41 }; return n >= 0xC && n < 0x12 ? name[n - 0xC] : n == 0x1D ? 0x2A : 0;
        }
        case SMALL_MEMORY: return small_command == '8' ? 0 : small[small_at++];
        case CARD: return card_command == 'S' ? four_answer[card_at++ & 3] : card_command == 'U' ? card[card_place & 127] : 0xFF;
        case SETTINGS: { const int o = address & 0x1FF; const uint8_t v = o >= 0x30 && o < 0x38 && setting(DIGIT_ORDER) == 2 ? coins.hopper_key(o) : settings[(size_t)o]; /* some machines find the key of the hopper there */ address = (address & 0x1C0) | ((address + 1) & 0x3F); return v; }
        case CLOCK_CHIP: { const uint8_t v = time(address); address = (address & 0x38) | ((address + 1) & 7); return v; }
        }
        return 0xFF;
    }
    uint8_t time(uint32_t a) const {
        const std::tm t = time_now();
        switch (a) {
        case 0x10: return timer_control; case 0x12: case 0x13: return time_other; case 0x3F: return time_control;
        case 0x30: return bcd(t.tm_sec); case 0x31: return bcd(t.tm_min); case 0x32: return bcd(t.tm_hour) | 0x80; case 0x33: return bcd(t.tm_mday); case 0x34: return bcd(t.tm_mon + 1);
        case 0x35: return (uint8_t)(bcd(t.tm_year % 100) | (setting(DIGIT_ORDER) != 2 ? 0x80 : 0)); case 0x36: return (uint8_t)t.tm_wday;
        }
        return 0;
    }

    void before() override { if (key_place != NOWHERE && regs.pc == key_place) take_key(); }
    void devices(int cycles) override {
        if (watchdog && (watchdog -= cycles) <= 0) { reset(); return; }
        if ((ticks += cycles) >= TICK) { ticks -= TICK; tick = true; row = (row + 1) & 15; }
        if (hopper_wait > 0 && (hopper_wait -= cycles) <= 0) for (size_t i = 0; i < 5; i++) out.lamp[RowLights::LIGHTS + 0x100 + i] = hopper >> i & 1 ? 255 : 0;
        for (Duart68681 &d : duart) if (d.busy) duart_run(&d, cycles);
        if (!duart[1].rx_wait[1] && !(duart[1].outputs & 2) && duart[1].rx_enabled[1]) { duart_queue_character_b(&duart[1], stream.next()); if (chance.ready()) duart_queue_character_b(&duart[1], chance.next()); }
        if ((coin_ticks += cycles) >= (int)(CLOCK / 5000)) { coin_ticks -= (int)(CLOCK / 5000); coins.run(200); if (coins.restart_wanted) { reset(); return; } }
        if (video) for (size_t i = 0; i < 2; i++) screen[i].run(cycles);
        interrupt(4, tick || waiting(0) || waiting(1) || screen[0].ready() || screen[1].ready());
        display.run(cycles); second.run(cycles);
        if (other_display) { if (plain.changed) { plain.changed = false; out.letters[0] = plain.shown; } } else if (display.changed) { display.changed = false; out.letters[0] = display.shown; }
        if (second.changed) { second.changed = false; out.letters[1] = second.shown; }
        if (port.answers((int64_t)now)) uart5206_receive(&uart, 0, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(std::clamp(sounds.next(1. / SOUND_RATE) * (float)volume / 255, -1.f, 1.f) * 30000));
        if (video && (picture_wait += cycles) >= (int)CLOCK / 60) { picture_wait = 0; for (size_t i = 0; i < 2; i++) screen[i].draw(out.video[i]); }
    }

    /* The key of the security chip. If a layout has none, the program shows it: at a place that all have in common a register points to it. */
    static constexpr uint32_t NOWHERE = ~0u;
    void find_key() { static constexpr uint8_t code[] = { 0x10, 0x32, 8, 0, 0x72, 0xF, 0xC2, 0x82 }; if (auto i = std::search(rom.begin(), rom.end(), std::begin(code), std::end(code)); i != rom.end()) key_place = (uint32_t)(i - rom.begin()); }
    void take_key() { const uint32_t at = regs.dar[8 + (read(key_place + 1, 1) & 7)]; for (uint32_t i = 0; i < 16; i++) security.key[i] = (uint8_t)read(at + i, 1); key_place = NOWHERE; }

    const Game game; struct Reader { const Game *g; int operator()(int tag, uint32_t missing = 0, int place = 0) const { return (int)g->setting(tag, missing, place); } } setting; RowLights lights; VideoUnit screen[2]; std::vector<uint8_t> rom;
    std::array<uint8_t, 0x10000> ram{}; std::array<uint8_t, 0x200> settings{}; std::array<uint8_t, 0x100> small{}; std::array<uint8_t, 0x80> card{};
    std::array<Duart68681, 2> duart{}; std::array<Reel, 10> reel; CcTalk coins; ChanceBoard chance, stream; DataPort port; Bd1 display{ BLINK }, second{ BLINK }; PlainLetters plain; Ymz280b sounds; SecMeter sec; SecurityChip security; std::array<uint8_t, 8> second_key{}; std::array<uint8_t, 4> four{}, four_answer{}; std::array<uint8_t, 32> message{};
    size_t shown_unit = 0; int row = 0, ticks = 0, coin_ticks = 0, watchdog = 0, volume = 255, hopper_wait = 0, picture_wait = 0, reels = 0; bool tick = false, video = false, other_display = false;
    uint8_t doors = 14, hopper = 0, reel_lines = 0, display_lines = 0, meter_lines = 0, volume_register = 0, small_command = 0, small_at = 0, card_command = 0, card_at = 0, card_place = 0, time_control = 0, timer_control = 0, time_weekday = 0, time_other = 0; uint32_t address = 0, key_place = NOWHERE; double heard = 0;
};
}
std::unique_ptr<Machine> make_scorpion5(const Game &game) { return std::make_unique<Scorpion5>(game); }
