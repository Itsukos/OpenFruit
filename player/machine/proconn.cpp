/* Project Coin's Proconn board (about 1989), which Coinworld and Maygay used too: a Z80 at 3.7 MHz with five PIOs, a CTC and an SIO, a YM2149 and a uPD7759.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "machine.h"
#include "soundports.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/z80_family.h"
}
#include "../../src/cpu/z80/z80.h"
namespace {
enum Setting { SECURITY_DATA = 5, HOPPERS = 0x18, BOARD = 0x4B, NO_LETTERS = 0x72 };
enum { FIRST_HOPPER = 0x40, SECOND_HOPPER = 0x10 };                                     // these bits are set when there is none
constexpr int CLOCK = 3686400, MILLISECOND = CLOCK / 1000, REELS_WAIT = 1000, VOICE_WAIT = 3612; constexpr uint32_t SOUND_BANK = 0x20000;

// A display of four lines of twenty letters, with a processor of its own.
struct TextScreen {
    std::array<uint8_t, 80> text; size_t at; uint8_t command; bool escape, place;
    TextScreen() { reset(); }
    void reset() { text.fill(' '); at = 0; command = 0; escape = place = false; }
    void write(uint8_t v) {
        if (place) { place = false; at = v % text.size(); return; }
        if (escape) { escape = false; if (v == 'H') place = true; else if (v == 'I') reset(); return; }
        switch (v) {
        case 8: at = (at + text.size() - 1) % text.size(); return;
        case 0xC: at = 0; return;
        case 0xE: text.fill(' '); return;
        case 0x1B: escape = true; return;
        case 9: case 0xA: case 0xD: case 0x11: case 0x12: case 0x15: case 0x16: case 0x18: case 0x19: return;
        default: text[at] = v; at = (at + 1) % text.size();
        }
    }
};

class Proconn final : public Machine {
public:
    explicit Proconn(const Game &g) : game(g), hoppers((uint8_t)g.setting(HOPPERS)), other_board(g.setting(BOARD) == 1), no_letters(g.setting(NO_LETTERS) == 1) {
        for (const auto &r : g.roms) rom.insert(rom.end(), r.begin(), r.end()); rom.resize(0x10000, 0xFF);
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        if (auto i = g.layout.machine.find(SECURITY_DATA); i != g.layout.machine.end()) std::copy_n(i->second.begin(), std::min(i->second.size(), security.size()), security.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup_usual(g.reel[i], 1);
        for (Hopper &h : hopper) { h.coin = 31; h.pause = 170; } reset();
    }
    void reset() override {
        now = 0; for (Z80Pio &p : pio) z80pio_reset(&p); z80ctc_reset(&timer); z80sio_reset(&serial); for (uint32_t i = 0; i < 2; i++) z80sio_set_clock(&serial, i, CLOCK, CLOCK / 48);
        port.reset(); tones.reset(); io = {}; voice.stop(); voice_wait = 0; control = number = 0; chosen = speaking = false; screen.reset(); display.reset_line(false); display.reset_line(true);
        row = 0; reels_wait = tick = 0; last = {}; note = 0; note_wait = note_step = 0; note_seen = notes_allowed = false; hidden = {}; cpu = {}; cpu.sp = cpu.af = 0xFFFF;
    }
    void run(int microseconds) override {
        for (budget += microseconds * (CLOCK / 1e6); budget > 0;) { const int cycles = instruction(); budget -= cycles; now += (uint64_t)cycles; devices(cycles); }
    }
    bool coin_input(int input) const override { return input >= 0x34 && input <= 0x37; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    CoinTimes coin_times() const override { return { 6, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x26, 0xF, 0xFF, 0xFF };
        int n = (int)game.setting(settings[which], 0xFF); if (n == 0xFF) n = usual[which]; if (n != 0xFF) press(n, on);
    }
private:
    enum { SWITCHES, LETTERS, ROWS, DIGITS, LAMPS };                                    // the PIOs
    int instruction() {
        if (cpu.iff1 && !hidden.after_ei && z80ctc_interrupt_wanted(&timer)) if (const uint32_t t = z80_interrupt(&cpu, &hidden, z80ctc_acknowledge(&timer), &host, this)) return (int)t;
        return (int)z80_step(&cpu, &hidden, &host, this);
    }
    void devices(int cycles) {
        z80ctc_run(&timer, cycles); z80sio_run(&serial, cycles);
        if (serial.port[0].sent) { serial.port[0].sent = 0; if (game.data_port) port.receive(serial.port[0].sent_character, (int64_t)now, CLOCK); } if (port.answers((int64_t)now)) z80sio_receive(&serial, DataPort::ACKNOWLEDGE);
        if (serial.port[1].sent) { serial.port[1].sent = 0; screen.write(serial.port[1].sent_character); out.text = screen.text; }
        if ((tick += cycles) >= MILLISECOND) { tick -= MILLISECOND; for (Hopper &h : hopper) h.tick(); notes(); }
        if (reels_wait && (reels_wait -= cycles) <= 0) {                                // the program sets half of the coils at a time
            reels_wait = 0; uint32_t v = pio[LETTERS].out[0] << 8 | pio[SWITCHES].out[1];
            for (size_t i = 4; i-- > 0; v >>= 2) { const uint8_t coils = (uint8_t)((v & 3) | (v & 0x300) >> 6); if (coils && coils != last[i]) { last[i] = coils; if (reel[i].drive(coils)) out.reel[i] = reel[i].shown(); } }
        }
        if (voice_wait && (voice_wait -= cycles) <= 0) { voice_wait = 0; voice.play(sample); }
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) {
            const double t = 1.0 / SOUND_RATE; const float v = tones.next(t) * 0.5f + voice.next(t) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f));
        }
    }
    // A note reader: row 11 has a line for each kind of note that the player puts in. It holds the note until the program has taken it.
    void notes() {
        const uint8_t in = inputs[11] & 7;
        if (!in) { if (note_seen) { note_seen = false; if (note == 5) { inputs[8] |= 1; note = 0; note_lamps(0); } } }
        else if (!note_seen) { note_seen = true; if (!note && !note_wait && notes_allowed) { note_wait = 1; note_step = in == 1 ? 543 : in < 4 ? 136 : 27; } }
        if (!note_wait || --note_wait) return;
        switch (note) {
        case 0: note = 1; note_wait = note_step; inputs[8] &= ~1; break;
        case 1: note = 2; note_wait = note_step; inputs[10] |= 0x80; break;
        case 2: note = 3; note_wait = note_step; inputs[10] &= ~0x80; break;
        case 3: note = 4; note_wait = note_step; inputs[8] |= 1; break;
        case 4: if (in) { note = 5; inputs[8] &= ~1; } else note = 0;
        }
        note_lamps(note);
    }
    void note_lamps(int n) { for (int i = 0; i < 4; i++) out.lamp[(size_t)(0x91 + i)] = i + 1 == std::min(n, 4) ? 255 : 0; }
    uint8_t sensors() const { uint8_t v = 0xFF; for (size_t i = 0; i < reel.size(); i++) if (reel[i].present() && reel[i].tab()) v &= ~(1 << i); return v; }

    uint8_t in(uint32_t p) {
        const uint8_t u = (uint8_t)~p; const uint32_t reg = (p >> 9 & 1) | (p >> 7 & 2);
        switch (u >> 3) {
        case 0:
            switch (u & 7) {
            case 0: return z80sio_read(&serial, reg);
            case 1: return (uint8_t)z80ctc_read(&timer, reg);
            case 4: return tones.read();
            case 5: { const uint32_t n = p >> 12 & 15; return (uint8_t)~(n < 8 ? security[n >> 1] >> (n & 1) * 4 & 7 : 0); }
            case 6: return 0xFB;
            } return (uint8_t)p;
        case 1: return (uint8_t)z80pio_read(&pio[LAMPS], reg);
        case 2: pio[DIGITS].in[0] = hoppers & FIRST_HOPPER ? inputs[7] : hopper[0].blocked ? 2 : 0; return (uint8_t)z80pio_read(&pio[DIGITS], reg);
        case 4: pio[ROWS].in[1] = (uint8_t)~inputs[6]; pio[ROWS].in[0] = (other_board ? (sensors() & 15u) << 3 : (speaking ? 0 : 8u) | (sensors() & 15u) << 4) ^ inputs[10]; return (uint8_t)z80pio_read(&pio[ROWS], reg);
        case 8: pio[LETTERS].in[1] = (uint32_t)(hoppers & SECOND_HOPPER ? sensors() >> 4 & 1 : hopper[1].blocked) | inputs[8]; return (uint8_t)z80pio_read(&pio[LETTERS], reg);
        case 0x10: {
            uint32_t v = 0; for (size_t i = 0; i < 6; i++) v = v << 1 | ((i == 5 ? game.switches[0] : inputs[i]) >> row & 1);
            if (chosen && !voice_wait && voice.idle()) { if (control & 0x40) speaking = chosen = false; else { speaking = true; voice.play(sample); } }      // a sound repeats for as long as its line is low
            pio[SWITCHES].in[0] = (~v & 0x3F) | (!other_board && row & 1 ? 0x80 : 0); pio[SWITCHES].in[1] = inputs[9]; return (uint8_t)z80pio_read(&pio[SWITCHES], reg);
        }
        } return (uint8_t)p;
    }
    void write_port(uint32_t p, uint8_t v) {
        const uint8_t u = (uint8_t)~p; const uint32_t reg = (p >> 9 & 1) | (p >> 7 & 2); const bool data = !(reg & 2);
        switch (u >> 3) {
        case 0:
            switch (u & 7) {
            case 0: z80sio_set_lines(&serial, inputs[12]); z80sio_write(&serial, reg, v); return;
            case 1: z80ctc_write(&timer, reg, v); return;
            case 2: tones.select(v & 15); io.chosen = v & 15; return;
            case 3: {
                tones.write(v); const uint8_t turned = io.write(v); const uint8_t lines = io.lines[1]; out.meters = io.lines[0]; if (!(turned & 2)) return;
                if (!(hoppers & FIRST_HOPPER)) hopper[0].drive(lines & 4); if (!(hoppers & SECOND_HOPPER)) hopper[1].drive(lines & 8);
                if (reel[4].drive_bfm(lines >> 4)) out.reel[4] = reel[4].shown(); return;
            }
            case 5: speak(v); return;
            case 6: if (!no_letters) { display.reset_line(p & 0x400); display.hold(false); out.letters[0] = display.shown; } return;
            } return;
        case 1: z80pio_write(&pio[LAMPS], reg, v); if (data) { low.write((int)row, (uint8_t)pio[LAMPS].out[0], now, dark.data()); high.write((int)row, (uint8_t)pio[LAMPS].out[1], now, dark.data() + 64); } return;
        case 2:
            z80pio_write(&pio[DIGITS], reg, v); if (pio[DIGITS].changed[0] & 0x7F) lamps(0x80, pio[DIGITS].out[0]);
            if (pio[DIGITS].written[1]) digits.write((int)row, (uint8_t)pio[DIGITS].out[1], now, out.digit.data(), out.digit_light.data());
            return;
        case 4:
            z80pio_write(&pio[ROWS], reg, v);
            if (pio[ROWS].written[0] && (pio[ROWS].out[0] & 7) != row) {
                const size_t done = row; row = pio[ROWS].out[0] & 7; low.select((int)row, now, dark.data()); high.select((int)row, now, dark.data() + 64);
                for (size_t i = 0; i < 8; i++) { out.lamp[done * 16 + i] = dark[done * 8 + i]; out.lamp[done * 16 + 8 + i] = dark[64 + done * 8 + i]; }
            }
            if (pio[ROWS].changed[1]) lamps(0x88, pio[ROWS].out[1]);
            return;
        case 8:
            z80pio_write(&pio[LETTERS], reg, v); if (data && reg & 1) { const uint32_t o = pio[LETTERS].out[1]; display.clock(!(o & 8), !(o & 4)); out.letters[0] = display.shown; }
            if (pio[LETTERS].changed[0] && !other_board) reels_wait = REELS_WAIT; return;
        case 0x10: {
            Z80Pio &o = pio[SWITCHES]; z80pio_write(&o, reg, v);
            if (other_board) { static constexpr uint8_t coils[4] = { 6, 3, 12, 9 }; for (size_t i = 0; i < 4; i++) if (reel[i].drive(coils[o.out[1] >> (6 - 2 * i) & 3])) out.reel[i] = reel[i].shown(); }
            else if (o.changed[1]) reels_wait = REELS_WAIT;
            if (o.changed[1] & 1) { notes_allowed = o.out[1] & 1; out.lamp[0x90] = notes_allowed ? 255 : 0; }
            return;
        }
        }
    }
    void lamps(size_t first, uint32_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    // Lines of the speech chip: 0-5 the number, or in part the bank, 5 low stops it, 6 starts it when it goes low, 7 keeps the number.
    void speak(uint8_t v) {
        const uint8_t turned = v ^ control; control = v; if (turned & v & 0x80) number = v & 0x3F;
        if (turned & 0x20 && v & 0x80 && !(v & 0x20)) { voice.stop(); voice_wait = 0; chosen = speaking = false; }
        if (turned & 0x40 && !(v & 0x40) && v & 0x20 && !speaking) {
            size_t bank = (v & 3u) | (v >> 2 & 4u); if (bank == 4 && game.sound.size() <= 2 * SOUND_BANK) bank = 1;      // the second chip, right after the first one's data
            if (bank * SOUND_BANK >= game.sound.size()) return; voice.rom = std::span<const uint8_t>(game.sound).subspan(bank * SOUND_BANK); if (number > voice.rom[0]) return; sample = number; chosen = speaking = true; voice_wait = VOICE_WAIT;
        }
    }
    static uint8_t bus_read(void *m, uint32_t a) { const Proconn &p = *(Proconn *)m; a &= 0xFFFF; return a >= 0xF000 && a < 0xF800 ? p.ram[a - 0xF000] : p.rom[a]; }
    static void bus_write(void *m, uint32_t a, uint8_t v) { a &= 0xFFFF; if (a >= 0xF000 && a < 0xF800) ((Proconn *)m)->ram[a - 0xF000] = v; }
    static uint8_t bus_in(void *m, uint32_t p) { return ((Proconn *)m)->in(p); }
    static void bus_out(void *m, uint32_t p, uint8_t v) { ((Proconn *)m)->write_port(p, v); }
    static void bus_reti(void *m) { z80ctc_return(&((Proconn *)m)->timer); }
    static void bus_retn(void *) {}
    static constexpr Z80Host host = { bus_in, bus_out, bus_read, bus_write, bus_reti, bus_retn };
    const Game &game; const uint8_t hoppers; const bool other_board, no_letters; std::vector<uint8_t> rom; std::array<uint8_t, 0x800> ram{}; std::array<uint8_t, 4> security{}; Z80Registers cpu{}; Z80Hidden hidden{};
    std::array<Z80Pio, 5> pio{}; Z80Ctc timer{}; Z80Sio serial{}; std::array<Reel, 5> reel; std::array<Hopper, 2> hopper; LetterDisplay display; TextScreen screen; DataPort port; SoundPorts io; Ay8910 tones{ CLOCK / 2 }; Upd7759 voice;
    LampRow low, high; DigitRow digits; std::array<uint8_t, 128> dark{}; std::array<uint8_t, 4> last{}; uint64_t now = 0; double budget = 0, heard = 0; float rest = 0; uint32_t row = 0;
    int reels_wait = 0, voice_wait = 0, tick = 0, note = 0, note_wait = 0, note_step = 0; uint8_t control = 0, number = 0, sample = 0; bool chosen = false, speaking = false, note_seen = false, notes_allowed = false;
};
}
std::unique_ptr<Machine> make_proconn(const Game &g) { return std::make_unique<Proconn>(g); }
