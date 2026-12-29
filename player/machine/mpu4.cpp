/* Barcrest MPU4 (1987): a 6809 with six 6821 ports and a 6840 timer, and a card for the program that often has a second pair of those for its sampled sound.
   How the board is wired follows MAME's mpu4.cpp and mpu4_oki_sampled_sound.cpp, copyright James Wallace and David Haywood, BSD-3-Clause. See third_party/mame.
   Which choices a layout can make, and their numbers, are MFME's. */
#include "dataport.h"
#include "machine.h"
#include "mpu4.h"
#include "../sound/chips.h"
#include <algorithm>
#include <cstring>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/pia6821.h"
#include "../../src/chips/ptm6840.h"
}
#include "../../src/cpu/m6809/m6809.h"
namespace {
enum Setting { PROTECTION_DATA = 5, REELS, HOPPER, DIGITS = 9, LAMPS, SOUND = 0xE, PROTECTION, NO_MAINS_SIGNAL = 0x16, INVERTED_INPUTS, DOOR_INVERTED = 0x1A, BANKS = 0x3B, SCRAMBLED = 0x53, NO_LAMP_CHECK = 0x48 };
enum ReelWiring { REELS_4, REELS_5_ODD, REELS_6_METERS, REELS_5_HIGH, REELS_5_MIDDLE, REELS_7, REELS_6_AUX, REELS_6_METERS_ONLY };
enum LampCard { LAMPS_NONE, LAMPS_SMALL, LAMPS_LARGE_A, LAMPS_LARGE_B, LAMPS_LARGE_C, LAMPS_SMALL_INVERTED };
enum DigitCard { DIGITS_BOARD, DIGITS_CARD_A, DIGITS_CARD_B, DIGITS_CARD_A_INVERTED = 4, DIGITS_METERS, DIGITS_TWO_BANKS = 7 };
enum SoundCard { SOUND_YAMAHA = 4, SOUND_NEC };
enum Port { LAMP_PORT, INPUT_PORT, AUX_PORT, SOUND_PORT, REEL_PORT, DOOR_PORT, SAMPLE_PORT, PORTS };          // IC3 to IC8, and the one on the sound card
constexpr double CLOCK = 1720000; constexpr int MAINS_HALF = 17200, STROBE_TIME = 12865, HOPPER_COIN = 172000, COILS_SLOW = 50;

class Mpu4 final : public Machine {
public:
    explicit Mpu4(const Game &g, Mpu4Card *joined = nullptr) : game(g), card(joined), line(joined ? joined->line : nullptr) {
        for (const auto &r : g.roms) rom.insert(rom.begin(), r.begin(), r.end());       // the first file is the end of the memory
        if (rom.size() < 0x10000) rom.insert(rom.begin(), 0x10000 - rom.size(), 0xFF);
        size_t whole = 0x10000; while (whole < rom.size() && whole < 0x80000) whole *= 2;
        rom.resize(whole, 0xFF); if (int k = setting(SCRAMBLED); k == 1 || k == 2) unscramble(k == 2);
        ram.fill(0); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        reels = setting(REELS); lamps = setting(LAMPS); digits = setting(DIGITS); hopper = setting(HOPPER); sound_card = setting(SOUND); banks = setting(BANKS); protection = setting(PROTECTION);
        if (auto i = g.layout.machine.find(PROTECTION_DATA); i != g.layout.machine.end()) std::copy_n(i->second.begin(), std::min<size_t>(i->second.size(), codes.size()), codes.begin());
        known_codes = codes[1] != 0; if (protection == 1 && !codes[0]) find_codes(); if (line) more.resize(0x8000);
        static constexpr int tabs[7][2] = { { 0x5C, 4 }, { 4, 12 }, { 0x5C, 3 }, { 0x5D, 2 }, { 0x5F, 1 }, { 0, 5 }, { 0x5E, 2 } };
        for (int i = 0; i < 10; i++) { int t = g.reel[i].tab; reel[i].setup(g.reel[i], tabs[t < 7 ? t : 0][0], tabs[t < 7 ? t : 0][1], -1); }
        samples.rom = nec.rom = g.sound; reset();
    }
    void reset() override {
        now = 0; interrupts = 0; bank = banks == 1 || banks == 2; bank_written = 0; mains = 0; strobe = 0; strobe_left = 0;
        ptm_reset(&timer, (uint32_t)CLOCK); ptm_wire_clock(&timer, 0, 1); ptm_wire_clock(&timer, 1, 2); ptm_wire_clock(&timer, 2, 0);
        ptm_reset(&sample_timer, (uint32_t)CLOCK); ptm_wire_clock(&sample_timer, 0, 1); ptm_wire_gate(&sample_timer, 2, 0);
        for (int i = 0; i < PORTS; i++) { pia_connect(&pia[i], (uint8_t)(i + 3), &interrupts); pia_reset(&pia[i]); }
        pia_set_cb1(&pia[SOUND_PORT], 1); pia_set_cb1(&pia[INPUT_PORT], 1); duart_reset(&duart, 1); duart.cycles_per_clock = 1; duart_update_timing(&duart); samples.reset(); samples.set_rate(16000); music.reset(); port.reset(); wire.reset((int)(CLOCK / 1200));
        cpu = {}; state = 0; cpu.cc = 0x50; cpu.pc = (uint32_t)(read(0xFFFE) << 8 | read(0xFFFF));
    }
    void run(int microseconds) override {
        for (budget += microseconds * CLOCK / 1e6; budget > 0;) { int cycles = instruction(); budget -= cycles; now += cycles; devices(cycles); }
    }
    bool coin_input(int input) const override { return input >= 0x2C && input <= 0x2F; }     // the four lines of the coin device
    void turn(Switch which, bool on) override {
        static constexpr int tags[3] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT }, usual[3] = { 0x17, 0xFF, 0x16 };
        if (which != TEST_BUTTON) { int n = setting(tags[which], 0xFF); if (n == 0xFF) n = usual[which]; if (n != 0xFF) press(n, on); return; }
        if (int n = setting(TEST_INPUT, 0xFF); n != 0xFF) press(n, on);
        test_line = on ? 0 : 0x20; hopper_lines();
    }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    uint32_t place() const override { return cpu.pc; }
    bool alive() const override { return strange < 1000; }
    void roll(int x, int y) override { for (int i = 0; i < 2; i++) ball_left[i] = std::clamp(ball_left[i] + (i ? x - y : x + y), -400, 400); }
private:
    // The programs of Crystal Gaming have the lines to their ROM mixed up, differently for each 8 bytes.
    void unscramble(bool inverted) {
        struct Way { uint8_t flip, to[8]; }; static constexpr Way ways[8] = { { 0xCA, { 4, 5, 6, 7, 2, 0, 1, 3 } }, { 0xCA, { 4, 5, 6, 7, 2, 0, 1, 3 } }, { 0x30, { 6, 3, 0, 7, 5, 2, 4, 1 } }, { 0x89, { 2, 6, 5, 0, 7, 4, 1, 3 } },
            { 0x14, { 1, 6, 3, 4, 5, 2, 7, 0 } }, { 0x40, { 6, 7, 4, 5, 2, 3, 0, 1 } }, { 0xCB, { 4, 5, 6, 7, 0, 1, 2, 3 } }, { 0xC0, { 4, 2, 7, 6, 0, 3, 5, 1 } } };
        for (uint32_t a = 0; a < 0x10000; a++) { const Way &w = ways[(a >> 3 & 3) | (a >> 4 & 4)]; uint8_t v = rom[a] ^ w.flip, o = 0; for (int i = 0; i < 8; i++) o |= (v >> i & 1) << w.to[i]; rom[a] = inverted ? ~o : o; }
    }
    int instruction() {
        const bool from_video = line && line->interrupt(); bool wanted = interrupts || timer.status & 0x80 || sample_timer.status & 0x80 || (duart.isr & duart.imr);
        if (from_video) if (uint32_t t = m6809_interrupt(&cpu, &state, M6809_IRQ, &host, this)) return (int)t;
        if (wanted) if (uint32_t t = m6809_interrupt(&cpu, &state, line ? M6809_FIRQ : M6809_IRQ, &host, this)) return (int)t;     // the card with a screen has the usual line for itself
        wanted |= from_video;
        if (state & (M6809_WAITING | M6809_SYNCING)) { if (wanted) state &= ~M6809_SYNCING; else return 4; }
        return (int)m6809_step(&cpu, &state, &host, this);
    }
    void devices(int cycles) {
        for (int i = 0; i < cycles; i++) {
            ptm_step(&timer);
            if (timer.timer[1].pin != pia[LAMP_PORT].line[0].c1) pia_set_ca1(&pia[LAMP_PORT], timer.timer[1].pin);
        }
        if (!(sample_timer.timer[0].control & 1)) ptm_run(&sample_timer, cycles);
        if (strobe_left > 0 && (strobe_left -= cycles) <= 0) strobes(false);
        if ((mains_left -= cycles) <= 0) { mains_left += MAINS_HALF; if (!setting(NO_MAINS_SIGNAL)) { mains ^= 4; pia_set_ca1(&pia[INPUT_PORT], mains); } }
        if (coils_wait > 0 && (coils_wait -= cycles) <= 0) { const Pia6821 &p = pia[REEL_PORT]; meters((uint8_t)((p.output[1] & 0x7F) | (p.line[1].c2 ? 0x80 : 0))); }
        for (Payout &p : payout) p.run(cycles);
        if (game.data_port) {
            if (const int v = wire.run(cycles); v >= 0) port.receive((uint8_t)v, (int64_t)now, (int32_t)CLOCK);
            if (port.answers((int64_t)now)) wire.send(DataPort::ACKNOWLEDGE);
            pia_set_cb1(&pia[INPUT_PORT], wire.level);
        }
        beeper += (timer.timer[2].pin ? 1.f : 0.f) * (float)cycles; heard += cycles;
        while (heard >= CLOCK / SOUND_RATE) sound_sample();
        if (samples.ready() != nar || samples.idle() != idle) sample_lines();
    }
    // One sample of sound. The slow filter takes out the level that the chips have when they are silent.
    void sound_sample() {
        double cycles = heard; heard -= CLOCK / SOUND_RATE; float v = beeper / (float)cycles * 0.2f + ay.next(1.0 / SOUND_RATE) * 0.6f; beeper = 0;
        if (sound_card == SOUND_YAMAHA) v += music.next(1.0 / SOUND_RATE) * 3;
        v += (sound_card == SOUND_NEC ? nec.next(1.0 / SOUND_RATE) : samples.next(1.0 / SOUND_RATE) * gain_of(volume)) * 0.9f; rest += (v - rest) * 0.001f; sound.push_back((int16_t)std::clamp((v - rest) * 24000, -32767.f, 32767.f));
    }

    uint32_t in_rom(uint32_t a) const { return (a + bank * 0x10000) & (uint32_t)(rom.size() - 1); }
    uint8_t read(uint32_t a) {
        a &= 0xFFFF; if (a < 0x800) return ram[a]; if (line && a >= 0x4000 && a < 0xC000) return more[a - 0x4000]; if (a >= 0x1000) return rom[in_rom(a)];
        if (line && a >> 4 == 0x80) return a & 1 ? line->read() : line->status();
        switch (a >> 4) {
        case 0x80: case 0x81: case 0x82: case 0x83: return protection_read(a);
        case 0x85: return bank_written;
        case 0x88: if (has_samples()) { pia[SAMPLE_PORT].input[1] = (uint8_t)(samples.ready() << 7 | samples.idle() << 6); return pia_read(&pia[SAMPLE_PORT], a & 3); } return sound_card == SOUND_NEC && nec.idle() && nec_lines & 1 ? 8 : 0;
        case 0x8C: return ptm_read(&sample_timer, a & 7);
        case 0x8E: hopper_lines(); return duart_read(&duart, a & 15);
        case 0x90: return ptm_read(&timer, a & 7);
        case 0xA0: return pia_read(&pia[LAMP_PORT], a & 3);
        case 0xB0: pia[INPUT_PORT].input[1] = reel_lines(); return pia_read(&pia[INPUT_PORT], a & 3);
        case 0xC0: return aux_read(a & 3);
        case 0xD0: pia[SOUND_PORT].input[0] = ay.read(); return pia_read(&pia[SOUND_PORT], a & 3);
        case 0xE0: pia[REEL_PORT].input[1] = out.meters ? 0x80 : 0; return pia_read(&pia[REEL_PORT], a & 3);          // the board can feel that a meter takes current
        case 0xF0: pia[DOOR_PORT].input[0] = switches(); return pia_read(&pia[DOOR_PORT], a & 3);
        }
        strange++; return 0;
    }
    void write(uint32_t a, uint8_t v) {
        a &= 0xFFFF; if (a < 0x800) { ram[a] = v; return; } if (line && a >= 0x4000 && a < 0xC000) { more[a - 0x4000] = v; return; } if (a >= 0x1000) return;
        if (line && a >> 4 == 0x80) { if (a & 1) line->write(v); else line->set(v); return; }
        switch (a >> 4) {
        case 0x80: case 0x81: case 0x82: case 0x83: protection_write(a, v); return;
        case 0x85: if (!(banks & 1) && (a == 0x850 || a == 0x858)) { bank_written = v; bank = (bank & 4) | (v & 3); } return;
        case 0x87: if (!(banks & 1) && a == 0x878) bank = (bank & 3) | (v & 1) << 2; return;
        case 0x88: if (has_samples()) sample_port(a & 3, v); else if (sound_card == SOUND_NEC) nec_port(a & 1, v); else if (sound_card == SOUND_YAMAHA) { if (a & 1) music.write(v); else music.select(v); } return;
        case 0x8C: ptm_write(&sample_timer, a & 7, v); if ((a & 3) == 3) samples.set_rate(ptm_sample_rate(&sample_timer)); return;
        case 0x8E: duart_write(&duart, a & 15, v); if (hopper == 1 || hopper == 3 || hopper == 6) payout[0].light = payout[1].light = !(duart.outputs & 8); return;
        case 0x90: ptm_write(&timer, a & 7, v); return;
        case 0xA0: lamp_port(a & 3, v); return;
        case 0xB0: input_port(a & 3, v); return;
        case 0xC0: aux_port(a & 3, v); return;
        case 0xD0: sound_port(a & 3, v); return;
        case 0xE0: reel_port(a & 3, v); return;
        case 0xF0: door_port(a & 3, v); return;
        }
        strange++;
    }

    /* The strobe: one of eight rows of lamps, digits and switches. After a while without a change, the board turns the lamps off. */
    void strobes(bool on) { active = on; if (on) return; for (int i = 0; i < 4; i++) lamp_row[i].write(strobe, 0, now, &out.lamp[(size_t)i * 64]); for (int i = 0; i < 2; i++) digit_row[i].write(strobe, 0, now, &out.digit[(size_t)i * 8], &out.digit_light[(size_t)i * 8]); }
    void strobe_bit(int bit, bool level) {
        if (level) strobe |= bit; else strobe &= ~bit;
        for (int i = 0; i < (small_card() ? 2 : 4); i++) lamp_row[i].select(strobe, now, &out.lamp[(size_t)i * 64]);
        for (int i = 0; i < 2; i++) digit_row[i].select(strobe, now, &out.digit[(size_t)i * 8], &out.digit_light[(size_t)i * 8]);
    }
    bool small_card() const { return lamps == LAMPS_SMALL || lamps == LAMPS_SMALL_INVERTED; }
    void lamp_write(int set, int row, uint8_t v) { lamp_row[set].write(row, active ? v : 0, now, &out.lamp[(size_t)set * 64]); }
    void digit_write(int set, uint8_t v) { digit_row[set].write(strobe, active ? v : 0, now, &out.digit[(size_t)set * 8], &out.digit_light[(size_t)set * 8]); }
    void switched(int first, uint8_t v) { for (int i = 0; i < 8; i++) out.lamp[(size_t)(first + i)] = v >> i & 1 ? 255 : 0; }
    // Five digits of eight segments in each row, taken over one by one.
    void digit_card(uint8_t latch, uint8_t v) { for (int i = 0; i < 5; i++) if (!(latch >> i & 1)) { size_t n = (size_t)(strobe * 8 + i); out.digit[n] = v; out.digit_light[n] = 255; } }
    void two_reels(uint8_t v, int first) { one_reel(v, first); one_reel(v >> 4, first + 1); }
    void one_reel(int coils, int n) { if (reel[n].drive((uint8_t)coils)) out.reel[(size_t)n] = reel[n].shown(); }

    void lamp_port(int r, uint8_t v) {                                                  // IC3
        Pia6821 &p = pia[LAMP_PORT]; pia_write(&p, (uint8_t)r, v);
        if (p.written[0]) { lamp_write(0, strobe, p.output[0]); if (active && p.output[0]) lamp_current = true; } if (p.written[1]) { lamp_write(1, strobe, p.output[1]); if (active && p.output[1]) lamp_current = true; }
        if (card && card->reset_line) card->reset_line((p.control[0] & 0x30) == 0x30, !(p.control[0] & 0x20));
        if (p.c2_changed[1]) { display.reset_line(p.line[1].c2); out.letters[0] = display.shown; }
    }
    void input_port(int r, uint8_t v) {                                                 // IC4
        Pia6821 &p = pia[INPUT_PORT]; pia_write(&p, (uint8_t)r, v);
        if (p.c2_changed[0]) strobe_bit(2, p.line[0].c2);
        if (p.written[0] && lamps != LAMPS_LARGE_B && (digits == DIGITS_BOARD || digits == DIGITS_METERS)) digit_write(0, p.output[0]);
        if (p.written[1] && reels) {
            static constexpr uint8_t order[8] = { 0, 4, 2, 6, 1, 5, 3, 7 }, order_7[8] = { 3, 1, 5, 6, 4, 2, 0, 7 }; int n = p.output[1] >> 4 & 7; seen_reel = reels == REELS_7 ? order_7[n] : order[n];
        }
    }
    uint8_t reel_lines() const {
        uint8_t v = (uint8_t)(mains | (wire.level ? 0x80 : 0)); int at[4] = { 0x40, 0x20, 0x10, 8 };
        if (reels) { if (!reel[seen_reel].present() || reel[seen_reel].tab()) v |= 8; } else for (int i = 0; i < 4; i++) if (!reel[i].present() || reel[i].tab()) v |= at[i];
        if (active && !setting(NO_LAMP_CHECK) && (pia[LAMP_PORT].output[0] || pia[LAMP_PORT].output[1])) v |= 2;
        return v;
    }
    // The two wheels at the ball stand at 45 degrees. It turns no more than a step for each time the program looks.
    uint8_t ball_lines() {
        static constexpr uint8_t wheel[2][4] = { { 0, 0x40, 0x50, 0x10 }, { 0, 0x20, 0xA0, 0x80 } }; uint8_t v = (uint8_t)(wheel[0][ball_at[0] & 3] | wheel[1][ball_at[1] & 3]);
        for (int i = 0; i < 2; i++) { int s = std::clamp(ball_left[i], -1, 1); ball_left[i] -= s; ball_at[i] += s; }
        return v;
    }
    uint8_t aux_read(int r) {
        Pia6821 &p = pia[AUX_PORT]; int invert = setting(INVERTED_INPUTS); uint8_t a = inputs[4], b = inputs[5]; if (invert & 2) a = ~a; if (invert & 1) b = ~b;
        if (line) { a = 0; if (!r && p.control[0] & 4) a = ball_lines(); }
        if (hopper == 4) a |= payout[0].seen() ? 4 : 0; else if (hopper == 8) a |= payout[0].seen() ? 8 : 0; else if (hopper == 6) a |= (payout[0].seen() ? 8 : 0) | (payout[1].seen() ? 4 : 0); else if (hopper == 2) b |= payout[0].seen() ? 8 : 0;
        bool light = lamps == LAMPS_LARGE_A && card_current && active; if (light) a |= 0x40;
        p.input[0] = a; p.input[1] = b; uint8_t v = pia_read(&p, (uint8_t)r);
        if (!r && lamps == LAMPS_LARGE_A && p.control[0] & 4) v = light ? v | 0x40 : v & ~0x40;     // this line is stronger than the output of the 6821
        return v;
    }
    void aux_port(int r, uint8_t v) {                                                   // IC5
        Pia6821 &p = pia[AUX_PORT]; pia_write(&p, (uint8_t)r, v); if (p.c2_changed[0]) wire.machine_line(p.line[0].c2);
        uint8_t a = p.output[0], b = p.output[1], segments = pia[INPUT_PORT].output[0];
        if (p.changed[0]) { if (reels == REELS_7) two_reels(a, 1); else if (reels == REELS_6_AUX) two_reels(a, 4); if (hopper == 2) payout[0].light = a & 0x10; }
        if (p.written[0]) switch (lamps) {
        case LAMPS_NONE: if (digits == DIGITS_CARD_B) digit_card(a, ~segments); else if (digits != DIGITS_CARD_A && digits != DIGITS_METERS) digit_write(1, a); break;
        case LAMPS_SMALL: case LAMPS_SMALL_INVERTED: if (active) small_lamps(a); break;
        case LAMPS_LARGE_A: case LAMPS_LARGE_B: case LAMPS_LARGE_C: large_lamps(a, segments); break;
        }
        if (p.changed[1]) { switched(0x108, ~b & p.direction[1]); if (hopper == 4) payout[0].drive(b & 1), payout[0].light = b & 8; }
        if (p.written[1]) {
            if (digits == DIGITS_CARD_A) digit_card((b & 7) | 0x18, ~segments); else if (digits == DIGITS_CARD_A_INVERTED) digit_card((b & 7) | 0x18, segments);
            else if (digits == DIGITS_TWO_BANKS) { uint8_t c = p.changed[1]; if (c & 0x80 && !(b & 0x80) == !(b & 8)) digit_write(0, ~segments); else if (c & 8 && b & 0x80) digit_write(1, ~segments); }
        }
        if (p.c2_written[1]) ay_bus();
    }
    // Each row is written three times: nothing, the lamps, nothing.
    void small_lamps(uint8_t a) { lamp_row[2].write(a & 7, (uint8_t)(a >> 3) ^ 0x1F, now, &out.lamp[128]); }
    void large_lamps(uint8_t a, uint8_t segments) {
        card_current = false; if ((a & 0x80) == card_half) return;
        card_half = a & 0x80; card_current = a & 0x3F; if (active) lamp_write(card_half ? 2 : 3, strobe, a & 0x3F);
        if (lamps == LAMPS_LARGE_B) digit_write(card_half ? 1 : 0, ~segments);
    }
    // The sound chip hangs on a port instead of the bus.
    void ay_bus() { if (pia[AUX_PORT].line[1].c2) return; const Pia6821 &p = pia[SOUND_PORT]; if (!p.line[1].c2) return; if (p.line[0].c2) ay.select(p.output[0]); else ay.write(p.output[0]); }
    void sound_port(int r, uint8_t v) {                                                 // IC6
        Pia6821 &p = pia[SOUND_PORT]; pia_write(&p, (uint8_t)r, v); if (p.changed[1]) two_reels(p.output[1], reels == REELS_7 ? 3 : 0);
        if (p.c2_written[0] || p.c2_written[1]) ay_bus();
    }
    void reel_port(int r, uint8_t v) {                                                  // IC7
        Pia6821 &p = pia[REEL_PORT]; pia_write(&p, (uint8_t)r, v);
        if (p.c2_changed[0]) { if (p.line[0].c2) { strobe_left = STROBE_TIME; active = true; } strobe_bit(1, p.line[0].c2); }
        if (p.changed[0]) two_reels(p.output[0], reels == REELS_7 ? 5 : 2);
        if (p.changed[1] & 0x7F && digits == DIGITS_METERS) digit_write(1, p.output[1] & 0x7F);
        if (p.changed[1] & 0x7F || p.c2_changed[1]) coils_wait = COILS_SLOW;                // the program sets these lines one after another
    }
    void meters(uint8_t v) {
        if (hopper == 1 || hopper == 2 || hopper == 6) payout[0].drive(v & 0x10); if (hopper == 6) payout[1].drive(v & 0x20); if (hopper == 13) payout[0].drive(v & 0x80);
        int odd = (v >> 4 & 8) | (v >> 3 & 4) | (v >> 2 & 2) | (v & 1); uint8_t coils = v;
        switch (reels) {
        case REELS_4: if (hopper && hopper != 3 && hopper != 5 && hopper != 8 && hopper != 9 && hopper != 11) coils &= 15; break;
        case REELS_5_ODD: one_reel(odd, 4); coils = 0; break;
        case REELS_6_METERS: two_reels(v, 4); coils = 0; break;
        case REELS_5_HIGH: one_reel(v >> 4, 4); coils &= 15; break;
        case REELS_5_MIDDLE: one_reel(v >> 2 & 15, 4); coils &= 3; break;
        case REELS_7: one_reel(odd, 0); coils = 0; break;
        case REELS_6_AUX: coils &= 15; break;
        case REELS_6_METERS_ONLY: one_reel(v & 15, 4); coils &= 0xF0; break;
        }
        out.meters = coils;
    }
    uint8_t switches() const {
        switch (strobe) {
        case 0: case 4: return (uint8_t)(inputs[0] | game.stake << (line ? 6 : 5) | (hopper == 13 && payout[0].seen() ? 4 : 0));
        case 1: case 5: return (uint8_t)(inputs[1] | game.jackpot | game.percentage << 4);
        case 2: return (uint8_t)(inputs[2] ^ game.setting(DOOR_INVERTED));
        case 3: return inputs[3];
        case 6: return game.switches[0];
        default: return game.switches[1];
        }
    }
    void door_port(int r, uint8_t v) {                                                  // IC8
        Pia6821 &p = pia[DOOR_PORT]; pia_write(&p, (uint8_t)r, v); uint8_t b = p.output[1];
        if (p.c2_changed[0]) strobe_bit(4, p.line[0].c2);
        if (p.changed[1]) {
            switched(0x100, b);
            if (hopper == 3 || hopper == 9 || hopper == 10) { payout[0].drive(b & 1); if (hopper != 10) payout[0].light = !(b & 4); if (hopper == 9) payout[1].drive(b & 2), payout[1].light = !(b & 4); }
            else if (hopper == 5) { payout[0].drive(!(b & 0x10)); payout[1].drive(!(b & 0x20)); payout[0].light = payout[1].light = !(b & 4); } else if (hopper == 8) payout[0].drive(b & 4);
        }
        if (p.c2_changed[1]) {
            if (card && card->display) { if (const int answer = card->display(p.line[1].c2, pia[LAMP_PORT].line[0].c2); answer >= 0) pia_set_cb2(&pia[LAMP_PORT], answer); }
            else { display.clock(p.line[1].c2, pia[LAMP_PORT].line[0].c2); out.letters[0] = display.shown; }
        }
    }

    /* Coins that are paid out. The motor pushes one past the light every tenth of a second. */
    struct Payout {
        bool motor = false, light = false; int left = HOPPER_COIN; int coins = 0;
        void drive(int on) { motor = on != 0; if (!motor) left = HOPPER_COIN; }
        void run(int cycles) { if (motor && (left -= cycles) <= 0) { left = HOPPER_COIN; coins++; } }
        bool seen() const { return (motor && left < HOPPER_COIN / 4) != light; }                     // a coin takes away the light, if the program has it on
    };
    void hopper_lines() { bool two = hopper == 5 || hopper == 6 || hopper == 9, one = two || hopper == 1 || hopper == 3 || hopper == 10; duart_set_inputs(&duart, (uint8_t)((one && payout[0].seen() ? 0x10 : 0) | (two ? payout[1].seen() ? 0x20 : 0 : test_line))); }

    /* The card with sampled sound. */
    bool has_samples() const { return sound_card < 4 || sound_card > 7; }
    void nec_port(int r, uint8_t v) { if (!r) { nec_number = v & 0x1F; nec_new = true; return; } if (!(v & 8)) nec.stop(); else if (nec_new && v & 1 && !(nec_lines & 1)) { nec.play(nec_number); nec_new = false; } nec_lines = v; }
    void sample_lines() { nar = samples.ready(); idle = samples.idle(); pia_set_ca1(&pia[SAMPLE_PORT], idle); pia_set_cb1(&pia[SAMPLE_PORT], nar); }
    void sample_port(int r, uint8_t v) {
        Pia6821 &p = pia[SAMPLE_PORT]; pia_write(&p, (uint8_t)r, v); uint8_t b = p.output[1];
        if (p.c2_changed[1] && banks == 1) bank = p.line[1].c2;
        if (p.written[0]) samples.latch(p.output[0]);
        if (p.changed[1] & 4) ptm_set_gate(&sample_timer, 2, b & 4 ? 1 : 0);
        if (p.changed[1] & 0x20 && !(b & 0x20)) volume = std::clamp(volume + (b & 0x10 ? 1.f : -1.f) / 32, 0.f, 1.f);
        if (p.changed[1] & 3) { samples.channel_line(b & 2); samples.start_line(b & 1); }
        if (p.c2_changed[0] && !p.line[0].c2) samples.reset();
        sample_lines();
    }

    /* The characteriser: a chip that answers questions, so that a program only runs with its own. Most programs have the right answers in themselves, to compare with. */
    uint8_t protection_read(uint32_t a) {
        switch (protection) {
        case 0:
            if ((a & 7) == 3) return codes[(size_t)(0x40 + lamp_question)] & 0xFC;
            if ((a & 7) == 1) return rom[in_rom(cpu.u)];
            if ((a & 7) == 0 || (a & 7) == 4) { uint8_t v = known_codes ? codes[(size_t)question] : cpu.x < 0x800 ? ram[cpu.x] : rom[in_rom(cpu.x)]; if (a & 4) question = (question + 1) & 63; return v; }
            return 0;
        case 1: {
            static constexpr uint8_t answers[10] = { 0, 4, 4, 0xC, 0xC, 0x1C, 0x14, 0x2C, 0x5C, 0x2C }; uint8_t extra = ~codes[9];
            if (right) { uint8_t v = answers[question++]; if (question == 10) question = 0; return v; }
            if (asked == codes[1]) return (uint8_t)(extra << 6) | 0x3C;
            if (asked == codes[2]) return extra & 0xFC;
            return 0xFC; }
        case 2: return codes[0];
        default: return codes[(size_t)question & 63];
        }
    }
    void protection_write(uint32_t a, uint8_t v) {
        switch (protection) {
        case 0:
            if ((a & 0x17) == 0) question = v ? (question + 1) & 63 : 0;
            else if ((a & 0x17) == 2) { lamp_question = 0; for (int i = 0; i < 8; i++) if (v == i * i) lamp_question = i; }
            else if ((a & 0x13) == 0x12 && !v) question = 0;
            return;
        case 1: {
            static constexpr uint8_t order[10] = { 6, 0, 7, 0, 8, 0, 7, 0, 0, 8 };
            asked = v; right = v == codes[order[question]]; if (right) return;
            question = 0; if (!v) { zeros++; return; }
            if (zeros == 6 && learned < 4) { zeros = 0; if (!codes[(size_t)++learned]) codes[(size_t)learned] = v; } else zeros = learned = 0;
            return; }
        case 2: question = (question + 1) & 63; return;
        default: question = v >= 0x28 && v < 0x30 ? v - 0x28 : 8;
        }
    }
    // The first program that checks this kind also has everything to answer it.
    void find_codes() {
        static constexpr uint8_t answers[10] = { 0, 4, 4, 0xC, 0xC, 0x1C, 0x14, 0x2C, 0x5C, 0x2C }, first[6] = { 0x86, 0xFC, 0xA4, 0x49, 0xA1, 0x89 }, second[3] = { 0x86, 0x40, 0xB4 }, third[8] = { 0x27, 2, 0x86, 0xFF, 0x2A, 1, 0x5C, 0xC8 };
        size_t list = 0, back = 0; bool extra = false;
        for (size_t i = 0x1000; i + 0x10 < rom.size(); i++) {
            const uint8_t *p = &rom[i]; if (!list && !std::memcmp(p, answers, 10)) list = i;
            if (!back && !std::memcmp(p, first, 6)) back = (size_t)(p[6] << 8 | p[7]);
            if (!extra && !std::memcmp(p, second, 3) && !std::memcmp(p + 5, third, 8)) { codes[9] = p[13] ^ 0x64; extra = true; }
        }
        if (!list || !back || back + 1 > list) return;
        const uint8_t *q = &rom[list - back - 1]; if (q[1] == q[3] && q[1] == q[5] && q[1] == q[7] && q[1] == q[8] && q[2] == q[6] && q[4] == q[9]) { codes[6] = q[0]; codes[0] = q[1]; codes[7] = q[2]; codes[8] = q[4]; }
    }

    static uint8_t bus_read(void *m, uint32_t a) { return ((Mpu4 *)m)->read(a); }
    static void bus_write(void *m, uint32_t a, uint8_t v) { ((Mpu4 *)m)->write(a, v); }
    static constexpr M6809Host host = { bus_read, bus_write };
    const Game &game; Mpu4Card *card; Acia6850 *line;                                                   // to the card with a 68000 and a screen
    int ball_left[2] = {}, ball_at[2] = {}; std::vector<uint8_t> rom, more; std::array<uint8_t, 0x800> ram{};
    struct Reader { const Game *g = nullptr; int operator()(int tag, uint32_t missing = 0) const { return (int)g->setting(tag, missing); } } setting{ &game };
    int reels = 0, lamps = 0, digits = 0, hopper = 0, sound_card = 0, banks = 0, protection = 0;
    M6809Registers cpu{}; uint8_t state = 0; uint64_t now = 0; double budget = 0; int strange = 0; uint32_t interrupts = 0; int bank = 0; uint8_t bank_written = 0;
    DataPort port; WireSerial wire; Ptm6840 timer{}, sample_timer{}; std::array<Pia6821, PORTS> pia{}; Duart68681 duart{};
    int strobe = 0, strobe_left = 0, mains_left = MAINS_HALF, seen_reel = 0; bool active = false, lamp_current = false, card_current = false; uint8_t mains = 0, card_half = 0;
    std::array<LampRow, 4> lamp_row; std::array<DigitRow, 2> digit_row; std::array<Reel, 10> reel; LetterDisplay display; std::array<Payout, 2> payout;
    Ay8910 ay{ CLOCK }; Oki6376 samples; Upd7759 nec; Ym2413 music; uint8_t nec_number = 0, nec_lines = 0, test_line = 0x20; int coils_wait = 0; bool nec_new = false; bool nar = false, idle = false; float volume = 1, beeper = 0, rest = 0; double heard = 0;
    std::array<uint8_t, 0x48> codes{}; bool known_codes = false, right = false; uint8_t asked = 0; int question = 0, lamp_question = 0, zeros = 0, learned = 0;
};
}
std::unique_ptr<Machine> make_mpu4(const Game &game) { return std::make_unique<Mpu4>(game); }
std::unique_ptr<Machine> make_mpu4_with_card(const Game &game, Mpu4Card &card) { return std::make_unique<Mpu4>(game, &card); }
