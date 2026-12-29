/* JPM System 5 (1988): a 68000 with a 6821, a 6840 for the time and a 6850 for the data port. Sound comes from an SAA1099 or a YM2413, and speech from a uPD7759.
   The hardware's behaviour, where everything is connected and the numbers of a layout's settings are those of MFME. */
#include "../sound/chips.h"
#include "acia6850.h"
#include "dataport.h"
#include "m68000.h"
#include <algorithm>
#include <bit>
extern "C" {
#include "../../src/chips/pia6821.h"
#include "../../src/chips/ptm6840.h"
}
namespace {
enum Setting { PERCENTAGE_KEY = 0x24, MUSIC_CHIP = 0x26, SIX_SLIDES = 0xA1 };
constexpr uint32_t CLOCK = 8000000; constexpr int CYCLES_FOR_TIMER = 10, CYCLES_FOR_LINE = 26;
constexpr size_t REELS = 8, SPEECH_BANK = 0x20000;

class System5 final : public Machine68000 {
public:
    explicit System5(const Game &g) : Machine68000(CLOCK), game(g), has_music(g.setting(MUSIC_CHIP)), six_slides(g.setting(SIX_SLIDES)), key((uint8_t)g.setting(PERCENTAGE_KEY)), rom(0x40000) {
        for (size_t k = 0; k < g.roms.size(); k++) for (size_t i = 0; i < g.roms[k].size(); i++) if (const size_t at = (k >> 1) * 0x10000 + i * 2 + (k & 1); at < rom.size()) rom[at] = g.roms[k][i];      // each pair of files has a place of its own
        std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin()); for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], 8);
        pia_connect(&pia, 0, nullptr); reset();
    }
    void reset() override {
        now = 0; pia_reset(&pia); ptm_reset(&timer, 0x1A3EC0); line.reset(); port.reset(); tones.reset(); music.reset(); voice.stop(); display.reset_line(false); display.reset_line(true); board = {}; bank = 0; timer_time = 0; out.lamp = {}; out.meters = 0; reset_processor();
    }
    bool coin_input(int input) const override { return input >= 0x3A && input <= 0x3E; }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    CoinTimes coin_times() const override { return { 7, 100, 5, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }, usual[4] = { 0x28, 0x29, -1, -1 };
        const uint32_t n = game.setting(settings[which], 0xFF); if (const int i = n == 0xFF ? usual[which] : (int)n; i >= 0) press(i, on);
    }
private:
    // The board: lamps and digits at 4C000, reels and more lamps at 48000.
    uint32_t read(uint32_t a, int size) override {
        // The chain of the reels comes back turned by one place per reel fitted: the program counts them that way.
        if (size == 4 && a == 0x48000) { int n = 0; for (const Reel &r : reel) n += r.present() ? 4 : 0; const uint32_t v = (uint32_t)board[12] << 24 | board[13] << 16 | board[14] << 8 | board[15]; return std::rotr(v, n & 31); }
        if (size == 4) return read(a, 2) << 16 | read(a + 2, 2);
        if (a < 0x40000) return size == 2 ? (uint32_t)(rom[a & 0x3FFFE] << 8 | rom[a | 1]) : rom[a];
        if (a < 0x44000) return size == 2 ? (uint32_t)(ram[a & 0x3FFE] << 8 | ram[(a | 1) & 0x3FFF]) : ram[a & 0x3FFF];
        if (size == 2) {
            if (a >= 0x48000 && a < 0x48020) { const size_t r = a & 0x1E; return r == 4 ? (uint16_t)~(inputs[7] << 8 | inputs[6]) : r < 4 ? (uint32_t)(board[r + 12] << 8 | board[r + 13]) : (uint32_t)(board[r] << 8 | board[r + 1]); }
            if (a >= 0x4C000 && a < 0x4C100) return (uint32_t)(lights[a & 0xFE] << 8 | lights[(a & 0xFE) | 1]);
            strange++; return 0;
        }
        if (a >= 0x46020 && a < 0x460A0) switch (a >> 5 & 7) {
            case 1: return a & 2 ? line.read() : line.status();
            case 2: return ptm_read(&timer, a >> 1 & 7);
            case 3: pia.input[0] = (uint8_t)~(inputs[5] | (out.meters != 0) << 7); return pia_read(&pia, a >> 1 & 3);
            default: return 0xFF;
        }
        if (a >= 0x48000 && a < 0x48020) { if (a != 0x48013) return board[a & 31]; uint8_t v = 0; int n = 0; for (size_t i = 0; i < REELS; i++) if (reel[i].present()) { v |= reel[i].tab() << i; n++; } return (uint8_t)(v << (8 - n)); }
        if (a >= 0x4C000 && a < 0x4C080) return lights[a & 0x7F];
        if (a >= 0x4C080 && a < 0x4C100) { const size_t r = a >> 1 & 63; return r < 2 ? (uint8_t)~game.switches[r] : r == 2 ? (uint8_t)~key : r < 8 ? (uint8_t)~inputs[r - 3] : 0xFF; }
        if (a == 0x4C101) return 0x14u + voice.idle();
        if (a == 0x4C105 || a == 0x44003) return 0;
        strange++; return 0;
    }
    void write(uint32_t a, int size, uint32_t v) override {
        if (size == 4) { write(a, 2, v >> 16); write(a + 2, 2, v & 0xFFFF); return; }
        if (a >= 0x40000 && a < 0x44000) { if (size == 2) { ram[a & 0x3FFE] = (uint8_t)(v >> 8); a |= 1; } ram[a & 0x3FFF] = (uint8_t)v; return; }
        if (a >= 0x4C000 && a < 0x4C100) {
            if (size == 2) { lights[a & 0xFE] = (uint8_t)(v >> 8); a |= 1; } lights[a & 0xFF] = (uint8_t)v; const size_t n = a >> 3 & 31; if (n > 15) return;
            switch (a >> 1 & 3) { case 0: lamps(n * 16, (uint8_t)v); return; case 1: lamps(n * 16 + 8, (uint8_t)v); return; case 2: out.digit[n] = (uint8_t)v; out.digit_light[n] = 255; return; }
            return;
        }
        if (a >= 0x48000 && a < 0x48020) {
            const size_t r = a & 31;
            if (size == 2) {
                board[r] = (uint8_t)(v >> 8); board[r | 1] = (uint8_t)v;
                if (r == 8 || r == 10) { two_reels((r - 8) * 2, (uint8_t)v); two_reels((r - 8) * 2 + 2, (uint8_t)(v >> 8)); } else if (r == 12 || r == 14) { six_lamps((r - 12) * 2, (uint8_t)v); six_lamps((r - 12) * 2 + 2, (uint8_t)(v >> 8)); } else if (r == 6) { if (six_slides) lamps(0x100, (uint8_t)(v >> 10)); else lamps(0x120, (uint8_t)(v >> 11)); }
                return;
            }
            board[r] = (uint8_t)v; if (r >= 8 && r < 12) two_reels((r - 8 & 2) * 2 + (r & 1 ? 0 : 2), (uint8_t)v); else if (r >= 12 && r < 16) six_lamps((r & 2) * 2 + (r & 1 ? 0 : 2), (uint8_t)v);
            return;
        }
        if (size == 2) { if (a >= 0x44000) strange++; return; }
        if (a >= 0x46020 && a < 0x460C0) switch (a >> 5 & 7) {
            case 1: if (a & 2) line.write((uint8_t)v); else line.set((uint8_t)v); return;
            case 2: ptm_write(&timer, a >> 1 & 7, (uint8_t)v); return;
            case 3: pia_write(&pia, a >> 1 & 3, (uint8_t)v); if (pia.changed[1] & 0x7F) out.meters = pia.output[1] & 0x7F; return;
            case 5: if (has_music) { if (a & 2) music.write((uint8_t)v); else music.select((uint8_t)v); } else if (a & 2) tones.select((uint8_t)v); else tones.write((uint8_t)v); return;
            default: return;
        }
        if (a >= 0x4C100 && a < 0x4C120) switch (a & 15) {
            case 1: if (voice.idle()) speak((uint8_t)v); return;
            case 3: display.reset_line(v & 4); display.clock(v & 1, v & 2); out.letters[0] = display.shown; return;
            case 5: bank = v >> 1 & 3; if (!v) voice.stop(); return;
        }
        if (a < 0x44000 || a > 0x4FFFF) strange++;
    }
    void speak(uint8_t n) { const size_t at = bank * SPEECH_BANK; if (at >= game.sound.size()) return; voice.rom = std::span(game.sound).subspan(at, std::min(SPEECH_BANK, game.sound.size() - at)); voice.play(n); }
    void lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void six_lamps(size_t first, uint8_t v) { for (size_t i = 0; i < 3; i++) { out.lamp[0x100 + first + i * 8] = v >> (2 - i) & 1 ? 255 : 0; out.lamp[0x101 + first + i * 8] = v >> (6 - i) & 1 ? 255 : 0; } }
    void two_reels(size_t first, uint8_t v) { static constexpr uint8_t coils[4] = { 12, 6, 9, 3 }; for (size_t i = 0; i < 2; i++) if (Reel &r = reel[first + i]; r.drive(coils[v >> i * 4 & 3])) out.reel[first + i] = r.shown(); }
    void devices(int cycles) override {
        for (timer_time += cycles; timer_time >= CYCLES_FOR_TIMER; timer_time -= CYCLES_FOR_TIMER) ptm_run(&timer, 1);
        line.run(cycles, [this](uint8_t v) { port.receive(v, (int64_t)now, CLOCK); }); if (port.answers((int64_t)now) && game.data_port) line.receive(DataPort::ACKNOWLEDGE);
        if (line.interrupt()) interrupt(4); else if (timer.status & 0x80) interrupt(3);
        for (heard += cycles; heard >= (double)CLOCK / SOUND_RATE; heard -= (double)CLOCK / SOUND_RATE) sound.push_back((int16_t)std::clamp((has_music ? music.next(1.0 / SOUND_RATE) : tones.next(1.0 / SOUND_RATE)) * 20000 + voice.next(1.0 / SOUND_RATE) * 14000, -32767.0f, 32767.0f));
    }

    const Game &game; const bool has_music, six_slides; const uint8_t key; std::vector<uint8_t> rom; std::array<uint8_t, 0x4000> ram{}; std::array<uint8_t, 0x100> lights{}; std::array<uint8_t, 32> board{}; Pia6821 pia{}; Ptm6840 timer{}; Acia6850 line{ CYCLES_FOR_LINE }; DataPort port;
    std::array<Reel, REELS> reel; LetterDisplay display; Saa1099 tones; Ym2413 music; Upd7759 voice; size_t bank = 0; int timer_time = 0; double heard = 0;
};
}
std::unique_ptr<Machine> make_system5(const Game &g) { return std::make_unique<System5>(g); }
