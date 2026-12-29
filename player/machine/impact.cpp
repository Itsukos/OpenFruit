/* JPM Impact (1993): a 68000 at 10 MHz, two serial chips, a uPD7759 for sound and an 8255 for the display and the hoppers.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "hopper.h"
#include "m68000.h"
#include "notes.h"
#include "secmeter.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/duart68681.h"
}
namespace {
enum Setting { HOPPERS = 0x18, COIN_MECH = 0x19, HAS_SEC = 0x1E };
constexpr int CLOCK = 10000000, MILLISECOND = CLOCK / 1000; constexpr uint32_t SOUND_BANK = 0x20000;

class Impact final : public Machine68000 {
public:
    explicit Impact(const Game &g) : Machine68000(CLOCK), game(g), hoppers((uint8_t)g.setting(HOPPERS, 0x50)), mech((uint8_t)g.setting(COIN_MECH)), sec_present(g.setting(HAS_SEC)) {
        rom = pairs(g.roms); if (rom.size() < 0x100) rom.resize(0x100, 0xFF); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        for (size_t i = 0; i < reel.size(); i++) reel[i].setup(g.reel[i], g.reel[i].tab == 1 ? 4 : 6, 8, 7);
        second.coin = 25; notes.reply = [this](const std::vector<uint8_t> &m) { duart_queue_b(&duart[0], m.data(), (uint8_t)m.size(), 0); };
        reset();
    }
    void reset() override {
        now = 0; for (int i = 0; i < 2; i++) { Duart68681 &d = duart[i]; duart_reset(&d, i + 1); d.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&d); } duart_inputs_on(&duart[0], METER_SENSE);
        duart[0].sent[0] = { [](void *m, uint8_t v) { auto *s = (Impact *)m; s->port.receive(v, (int64_t)s->now, CLOCK); }, this }; duart[0].sent[1] = { [](void *m, uint8_t v) { ((Impact *)m)->notes.receive(v); }, this };
        display.reset_line(false); display.reset_line(true); port.reset(); notes.reset(); sec = {}; voice.stop(); port_a = port_c = 0; port_directions = 0x9B; lines = lamp_data = 0; digit_data = 0; column = 0; bank = 0; sound_lines = 0; volume = steps = way = 0; measured = false;
        out.lamp = {}; reset_processor();
    }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    CoinTimes coin_times() const override { return { 9, 100, 5, 0 }; }
    bool coin_input(int input) const override { return input >> 3 == 9; }               // longer than a tenth of a second is a jam to the program
    bool reader_note(int number) override { return notes.insert(number); }
    void turn(Switch which, bool on) override {
        const uint32_t n = which == BACK_DOOR ? game.setting(BACK_DOOR_INPUT, 0xFF) : which == CASH_DOOR ? game.setting(CASH_DOOR_INPUT, 0xFF) : which == REFILL_KEY ? game.setting(REFILL_INPUT, 0xFF) : game.setting(TEST_INPUT, 0xFF);
        static constexpr int usual[4] = { 0x20, 0x3D, 0x3B, 0 }; if (which == TEST_BUTTON && n == 0xFF) return; press(n == 0xFF ? usual[which] : (int)n, on);
    }
private:
    enum { METER_SENSE = 0x10 };
    uint32_t read(uint32_t a, int size) override {
        if (a < 0x100000) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | (a + (uint32_t)i < rom.size() ? rom[a + (uint32_t)i] : 0xFF); return v; }
        if (a >= 0x400000 && a < 0x410000) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | ram[(a + (uint32_t)i) & 0xFFFF]; return v; }
        if (a < 0x480000 || a > 0x4801FF || size != 1) { strange++; return 0; }
        const int r = a >> 1 & 15;
        switch (a >> 5 & 15) {
        case 0: return duart_read(&duart[0], (uint8_t)r);
        case 1: return r > 9 ? 0xFF : (uint8_t)~(inputs[(size_t)r] | (r == 0 ? game.switches[0] : r == 1 ? game.percentage : r == 2 ? game.stake << 4 | game.jackpot : r == 9 ? mech << 5 : 0));
        case 2: { uint8_t v = 0; for (size_t i = 0; i < 8; i++) if (reel[i].present() && reel[i].tab()) v |= 1 << i; return v; }
        case 3: switch (r & 3) {
            case 0: return port_directions & 0x10 ? 0xFF : port_a;
            case 1: return (uint8_t)(0xE0 | first.sees(false) | second.sees(hoppers == 0x40) << 3 | (!sec_present || sec.answer) << 2);
            case 2: { const uint8_t in = (port_directions & 8 ? 0xF0 : 0) | (port_directions & 1 ? 0x0F : 0); return (uint8_t)((port_c & ~in) | (((~inputs[10] & 0x20) | hoppers) & in)); }
            } return 0xFF;
        case 4: return voice.idle();
        case 14: switch (r) { case 12: return (uint8_t)~inputs[13]; case 13: return (uint8_t)~inputs[14]; case 14: return (uint8_t)~inputs[11]; case 15: return (uint8_t)~inputs[12]; } return 0xFF;
        case 15: return duart_read(&duart[1], (uint8_t)r);
        }
        return 0;
    }
    void write(uint32_t a, int size, uint32_t v) override {
        if (a >= 0x400000 && a < 0x410000) { for (int i = 0; i < size; i++) ram[(a + (uint32_t)i) & 0xFFFF] = (uint8_t)(v >> 8 * (size - 1 - i)); return; }
        if (a < 0x480000 || a > 0x4801FF) { if (a >= 0x100000) strange++; return; }
        if (size == 4) { write(a, 2, v >> 16); write(a + 2, 2, v & 0xFFFF); return; }
        const int r = a >> 1 & 15;
        if (size == 2) { if ((a & 0x1E0) == 0xA0) board(r, (uint16_t)v); else strange++; return; }
        switch (a >> 5 & 15) {
        case 0: { duart_write(&duart[0], (uint8_t)r, (uint8_t)v); if (duart[0].outputs_changed & 0xFC) for (size_t i = 0; i < 6; i++) out.lamp[0x100 + i] = duart[0].outputs >> (i + 2) & 1 ? 255 : 0; return; }
        case 1: duart_write(&duart[1], (uint8_t)r, (uint8_t)v); return;
        case 3: ports(r & 3, (uint8_t)v); return;
        case 4: if (r == 0) { if (voice.idle()) voice.play((uint8_t)v); } else if (r == 1) sound_control((uint8_t)v); return;
        case 5: if (r == 5) digit_data = (uint8_t)v; else if (r == 6) level[(column + 1) & 15] = v & 15; else if (r == 7) strobe((uint8_t)v); return;
        case 15: duart_write(&duart[1], (uint8_t)r, (uint8_t)v); return;
        }
    }
    // The 8255: outputs for the hoppers and the display.
    void ports(int r, uint8_t v) {
        if (r == 3 && v & 0x80) { port_directions = v; port_a = port_c = 0; hopper_lines(); return; }
        if (r == 0) { port_a = v; hopper_lines(); return; }
        if (r == 3) { const uint8_t bit = (uint8_t)(1 << (v >> 1 & 7)); v = v & 1 ? port_c | bit : port_c & ~bit; } else if (r != 2) return;
        port_c = v; display.reset_line(v & 4); display.clock(v & 1, v & 2); out.letters[0] = display.shown;
    }
    void hopper_lines() {
        const bool l = port_a & 0x80; if (!(hoppers & 0x40)) first.drive(port_a & 1, l); if (!(hoppers & 0x10)) second.drive(port_a & 0x44, l);
    }
    void board(int r, uint16_t v) {
        switch (r) {
        case 0: return;
        case 1: for (size_t i = 0; i < 4; i++) turn_reel(i, v >> 4 * i & 15); return;
        case 2: turn_reel(4, v & 15); turn_reel(5, v >> 4 & 15); return;
        case 3: {
            if ((lines ^ v) & 0x10) { const bool powered = v & 0x10, l = port_a & 0x90; if (!(hoppers & 0x40)) first.drive(powered && port_a & 1, l); if (!(hoppers & 0x10)) second.drive(powered && port_a & 0x44, l); }
            if (sec_present) { const uint8_t s = (uint8_t)~(v >> 10); if ((lines ^ v) & 0x8C00) { sec.on(s & 0x20); sec.clock(s & 2, s & 1, now); } }
            else { out.meters = v >> 10; if (out.meters) duart_inputs_keep(&duart[0], (uint8_t)~METER_SENSE); else duart_inputs_on(&duart[0], METER_SENSE); }
            lines = v; return;
        }
        case 4: lamp_data = v; return;
        }
        strange++;
    }
    void turn_reel(size_t i, uint8_t coils) { if (reel[i].drive_bfm(coils)) out.reel[i] = reel[i].shown(); }
    // Sixteen columns with sixteen lamps and a digit each. A column can be dimmed.
    void strobe(uint8_t v) {
        if (!(v & 0x10)) { lamps(column, 0); digits.write(column, 0, now, &out.digit[0], &out.digit_light[0]); return; }
        column = v & 15; lamps(column, lamp_data); digits.write(column, digit_data, now, &out.digit[0], &out.digit_light[0]);
    }
    void lamps(int c, uint16_t v) {
        const int was = shown_column; low.write(c, (uint8_t)v, now, &dark[0]); high.write(c, (uint8_t)(v >> 8), now, &dark[128]); shown_column = c; if (was < 0 || was == c) return;
        static constexpr uint8_t dim[16] = { 90, 101, 112, 123, 134, 145, 156, 167, 178, 189, 200, 211, 222, 233, 244, 255 };
        for (size_t i = 0, w = (size_t)was; i < 8; i++) { out.lamp[w * 16 + i] = (uint8_t)(bright(dark[w * 8 + i]) * dim[level[w]] / 255); out.lamp[w * 16 + 8 + i] = (uint8_t)(bright(dark[128 + w * 8 + i]) * dim[level[w]] / 255); }
    }
    static int bright(int v) { return std::min(255, v * 5 / 4); }                        // there is a short pause between two columns
    // Stops the sound, picks a part of the samples, and turns the volume a step up or down. The program first turns it all the way to know how far it goes.
    void sound_control(uint8_t v) {
        bank = v >> 1 & 3; voice.rom = std::span<const uint8_t>(game.sound).subspan(std::min<size_t>(bank * SOUND_BANK, game.sound.size())); if (!(v & 1)) voice.stop();
        if ((sound_lines ^ v) & 0x10 && !(v & 0x50)) {
            const int to = v & 0x20 ? 1 : -1; if (!measured) { if (way && way != to) measured = true; else steps = std::min(steps + 1, 99); } way = to; volume = std::clamp(volume + to, 0, 99);
        }
        sound_lines = v;
    }
    void devices(int cycles) override {
        for (Duart68681 &d : duart) if (d.busy) duart_run(&d, cycles);
        if (duart[0].isr & duart[0].imr || duart[1].isr & duart[1].imr) interrupt(5);
        if (port.answers((int64_t)now)) duart_receive_a(&duart[0], DataPort::ACKNOWLEDGE);
        if ((ticks += cycles) >= MILLISECOND) { ticks -= MILLISECOND; first.tick(); second.tick(); }
        const float loud = steps ? gain_of((float)std::min(volume, steps) / (float)steps) : 0;
        for (heard += cycles; heard >= CLOCK / (double)SOUND_RATE; heard -= CLOCK / (double)SOUND_RATE) sound.push_back((int16_t)(std::clamp(voice.next(1.0 / SOUND_RATE) * loud, -1.f, 1.f) * 30000));
    }

    const Game &game; const uint8_t hoppers, mech; const bool sec_present; std::vector<uint8_t> rom; std::array<uint8_t, 0x10000> ram{}; std::array<Duart68681, 2> duart{};
    Upd7759 voice; DataPort port; NoteReader notes; SecMeter sec; LetterDisplay display; std::array<Reel, 10> reel; Hopper first, second; LampRow low, high; DigitRow digits; std::array<uint8_t, 256> dark{}; std::array<uint8_t, 16> level{ 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15 };
    uint8_t port_a = 0, port_c = 0, port_directions = 0x9B, digit_data = 0, sound_lines = 0; uint16_t lines = 0, lamp_data = 0; int column = 0, shown_column = -1, volume = 0, steps = 0, way = 0, ticks = 0; size_t bank = 0; bool measured = false; double heard = 0;
};
}
std::unique_ptr<Machine> make_impact(const Game &g) { return std::make_unique<Impact>(g); }
