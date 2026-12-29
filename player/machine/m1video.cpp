/* Maygay's M1 with a screen (1991): a 68000 at 8 MHz with a picture made by an Intel 82716, a 68681, a 6821 and an 8279 for lamps and switches, and a YM2413.
   An 8052 on a serial line moves the reels and starts the speech of a uPD7759.
   The hardware's behaviour and where everything is connected are those of MFME. */
#include "../sound/chips.h"
#include "dataport.h"
#include "i8279.h"
#include "m68000.h"
#include <algorithm>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/mcs51_chip.h"
#include "../../src/chips/pia6821.h"
#include "../../src/draw/video.h"
}
namespace {
constexpr uint32_t CLOCK = 8000000, SLAVE_CLOCK = 1000000, RAM = 0x80000, RAM_SIZE = 0x20000, UPPER_ROM = 0x100000, ROM_HALF = 0x80000, SCREEN_WORDS = 0x40000;
constexpr int PICTURE = CLOCK / 60, LINE = 487, TICK = 80000, PATIENCE = 200000, REELS = 4;

class M1Video final : public Machine68000 {
public:
    explicit M1Video(const Game &g) : Machine68000(CLOCK), game(g), rom(UPPER_ROM + ROM_HALF, 0), slave_rom(0x10000, 0), screen(SCREEN_WORDS) {
        // The first four files are the lower half of the program, the others the upper one.
        const auto part = [&](size_t from, size_t to) { std::vector<std::vector<uint8_t>> f; for (size_t i = from; i < std::min(to, g.roms.size()); i++) f.push_back(g.roms[i]); return pairs(f); };
        const auto put = [](const std::vector<uint8_t> &v, std::vector<uint8_t> &to, size_t at, size_t room) { std::copy_n(v.begin(), std::min(v.size(), room), to.begin() + (ptrdiff_t)at); };
        put(part(0, 4), rom, 0, ROM_HALF); put(part(4, 8), rom, UPPER_ROM, ROM_HALF); if (!g.video_roms.empty()) put(g.video_roms[0], slave_rom, 0, slave_rom.size());
        std::copy_n(g.memory.begin(), std::min<size_t>(g.memory.size(), RAM_SIZE), ram.begin()); voice.rom = g.sound;
        for (size_t i = 0; i < REELS; i++) reel[i].setup_usual(g.reel[i], 1);
        out.video[0] = { MAYGAY_ACROSS, MAYGAY_DOWN, std::vector<uint32_t>((size_t)MAYGAY_ACROSS * MAYGAY_DOWN, 0xFF000000), 1 };
        for (Switch s : { BACK_DOOR, CASH_DOOR }) turn(s, false);
        reset();
    }
    void reset() override { now = 0; patience = 0; waiting = 0; port.reset(); screen.assign(screen.size(), 0); out.lamp = {}; out.meters = 0; chips_reset(); lamps.reset(); music.reset(); reset_processor(); }
    std::vector<uint8_t> memory() const override { return { ram.begin(), ram.end() }; }
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT };
        if (const uint32_t n = game.setting(settings[which], 0xFF); n != 0xFF) press((int)n, on);
    }
private:
    static M1Video *me(void *m) { return (M1Video *)m; }
    void outside_reset() override { chips_reset(); }
    void chips_reset() {
        pia_connect(&pia, 0, nullptr); pia_reset(&pia); video = {}; video[2] = 0x200; video[3] = 0x8000;
        duart_reset(&duart, 1); duart.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&duart);
        duart.sent[0] = { [](void *m, uint8_t v) { Mcs51Chip &s = me(m)->slave; s.rx_data = v; s.bit9 = 0; s.rx_ready = 1; }, this };
        duart.sent[1] = { [](void *m, uint8_t v) { M1Video &x = *me(m); x.port.receive(v, (int64_t)x.now, CLOCK); if (x.game.data_port) duart_queue_character_b(&x.duart, v); }, this };
        slave = {}; slave.features = MCS51_80C552; slave.ram_top = 0xFF; slave.interrupts = 6; mcs51_chip_reset(&slave, &slave_host, this); slave_left = 0; data = 0; strobes = 0; coils = {}; speaking = false; voice.stop();
    }

    // The second processor. Port 1 has data, port 3 says what it is for.
    static const Mcs51ChipHost slave_host;
    uint8_t slave_in(uint32_t p) { if (p != 1 || strobes & 0x10) return 0xFF; uint8_t v = (uint8_t)(~game.switches[1] << 4); for (size_t i = 0; i < REELS; i++) if (!reel[i].present() || !reel[i].tab()) v |= (uint8_t)(1 << i); return v; }
    void slave_out(uint32_t p, uint8_t v) {
        if (p == 1) { data = v; return; }
        if (p != 3) return;
        const uint8_t up = (uint8_t)(v & ~strobes), down = (uint8_t)(strobes & ~v); strobes = v;
        if (up & 0x80) two_reels(0); if (up & 0x20) two_reels(2);
        if (down & 0x40 && !speaking) { voice.play((uint8_t)(data + 1)); speaking = true; }
        if (down & 4) voice.stop();
    }
    void two_reels(size_t first) { if (coils[first / 2] == data) return; coils[first / 2] = data; for (size_t i = 0; i < 2; i++) if (reel[first + i].drive_bfm(i ? data & 15 : data >> 4)) out.reel[first + i] = reel[first + i].shown(); }

    uint8_t *place_of(uint32_t a) { return a < ROM_HALF || (a >= UPPER_ROM && a < UPPER_ROM + ROM_HALF) ? &rom[a] : a >= RAM && a < RAM + RAM_SIZE ? &ram[a - RAM] : nullptr; }
    uint32_t read(uint32_t a, int size) override {
        if (const uint8_t *p = place_of(a)) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | p[i]; return v; }
        if (size == 4) return read(a, 2) << 16 | read(a + 2, 2);
        const uint32_t n = (a & 0xFF) >> 1;
        switch (a >> 16) {
        case 0x82: return size == 1 ? lamps.read(a & 2 ? 1 : 0, [this](int row) { return (uint8_t)~(row ? inputs[(size_t)row] : game.switches[0]); }) : 0;
        case 0x84: return 0x5A;
        case 0x86: return 0;
        case 0x88: case 0x89: { if (size == 1) return 0; uint32_t v = 0; const uint32_t w = (a & 0x1FFFF) >> 1; if ((video[2] & 0xFFF0) == (w & 0xFFF0)) v = video[w & 15]; if ((video[3] & 0xF800u) <= w) v = screen[window(w)]; return v; }
        case 0x8A: if (size != 1) return 0; duart_set_inputs(&duart, inputs[8]); return duart_read(&duart, (uint8_t)n);
        case 0x8C: if (size != 1) return 0; pia.input[1] = 0xF0; return pia_read(&pia, (uint8_t)n);
        }
        strange++; return 0;
    }
    void write(uint32_t a, int size, uint32_t v) override {
        if (a >= RAM && a < RAM + RAM_SIZE) { for (int i = 0; i < size; i++) ram[a - RAM + (uint32_t)i] = (uint8_t)(v >> 8 * (size - 1 - i)); return; }
        if (size == 4) { write(a, 2, v >> 16); write(a + 2, 2, v & 0xFFFF); return; }
        const uint32_t n = (a & 0xFF) >> 1; const uint8_t b = (uint8_t)v;
        if (size == 2) {
            if (a >> 17 != 0x44) { if (a >> 16 != 0x84) strange++; return; }
            const uint32_t w = (a & 0x1FFFF) >> 1; if ((video[2] & 0xFFF0) == (w & 0xFFF0)) screen[w & 15] = (uint16_t)v; if ((video[3] & 0xF800u) <= w) screen[window(w)] = (uint16_t)v; return;
        }
        switch (a >> 16) {
        case 0x80: a & 2 ? music.write(b) : music.select(b); return;
        case 0x82:
            if (const int place = lamps.write(a & 2 ? 1 : 0, b); place == 16) { for (size_t i = 0; i < 16; i++) dim.write(i * 8, 0, out.lamp.data()); } else if (place >= 0) dim.write((size_t)place * 8, lamps.shown(place), out.lamp.data());
            return;
        case 0x86: if ((n & 15) == 4 && !b) patience = PATIENCE; return;
        case 0x8A: duart_write(&duart, (uint8_t)n, b); return;
        case 0x8C: pia_write(&pia, (uint8_t)n, b); if (pia.changed[0]) for (size_t i = 0; i < 8; i++) out.lamp[0x100 + i] = b >> i & 1 ? 255 : 0; if (pia.changed[1]) out.meters = pia.output[1]; return;
        }
        strange++;
    }
    // The 82716 shows a part of its memory to the processor.
    uint32_t window(uint32_t w) const { static constexpr uint32_t banks[4] = { 0, 0x20000, 0x10000, 0x30000 }; return (w - (video[3] & 0xF800u) + banks[video[5] >> 7 & 3] + (video[5] & video[4] & 0xF800u)) & (SCREEN_WORDS - 1); }
    void picture() {
        // The program changes the registers in memory. The chip takes them at the end of a picture, if the first one allows it.
        if (screen[0] & 1) std::copy_n(screen.begin(), 16, video.begin()); else { video[0] = screen[0]; video[8] = screen[8]; }
        Video &v = out.video[0]; Bitmap b = { v.pixels.data(), v.width, v.height, { 0, 0, v.width, v.height } }; uint32_t colours[16];
        maygay_video_draw(&b, (const uint8_t *)video.data(), (uint8_t *)screen.data(), colours, blink, 0); v.turn++; waiting |= 1 << 3; video[11] = video[8];
        const int length = ((video[0] & 0x1F00) >> 8) * 8 + 8, share = video[0] >> 13;          // how long strips blink, and for which part of that time they are visible
        if (share == 7) blink = true;
        if (blink_left) blink_left--;
        if (!blink_left && share != 7) { blink_left = (blink ? 7 - share : share + 1) * length / 8; blink = !blink; }
    }
    void devices(int cycles) override {
        if (duart.busy) duart_run(&duart, cycles);
        for (slave_left += cycles; slave_left > 0;) { slave_left -= std::max(1, mcs51_chip_run(&slave, &slave_host, this)) * (int)(CLOCK / SLAVE_CLOCK); if (slave.sent) { slave.sent = 0; duart_queue_character_a(&duart, slave.tx_data); } }
        if ((line_time += cycles) >= LINE) { line_time -= LINE; video[11]++; }
        if ((picture_time += cycles) >= PICTURE) { picture_time -= PICTURE; picture(); }
        if ((tick_time += cycles) >= TICK) { tick_time -= TICK; waiting |= 1 << 1; }
        if (duart.isr & duart.imr) waiting |= 1 << 5;
        for (uint32_t level : { 5u, 3u, 1u }) if (waiting >> level & 1 && interrupt(level)) { waiting &= ~(1 << level); break; }
        if (port.answers((int64_t)now) && game.data_port) duart_queue_character_b(&duart, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= (double)CLOCK / SOUND_RATE; heard -= (double)CLOCK / SOUND_RATE) sound.push_back((int16_t)std::clamp((music.next(1.0 / SOUND_RATE) * 2.5f + voice.next(1.0 / SOUND_RATE) * 0.9f) * 24000, -32767.f, 32767.f));
        if (speaking && voice.idle()) { speaking = false; mcs51_chip_line(&slave, MCS51_INT1, 1); mcs51_chip_line(&slave, MCS51_INT1, 0); }
        if (patience > 0 && (patience -= cycles) <= 0) reset();                         // the watchdog
    }

    const Game &game; std::vector<uint8_t> rom, slave_rom; std::array<uint8_t, RAM_SIZE> ram{}; std::vector<uint16_t> screen; std::array<uint16_t, 16> video{};
    Pia6821 pia{}; Duart68681 duart{}; I8279 lamps; DimLamps<128> dim; Ym2413 music; Upd7759 voice; Mcs51Chip slave{}; DataPort port; std::array<Reel, REELS> reel; std::array<uint8_t, 2> coils{};
    uint8_t data = 0, strobes = 0; bool speaking = false, blink = false; int waiting = 0, slave_left = 0, line_time = 0, picture_time = 0, tick_time = 0, patience = 0, blink_left = 0; double heard = 0;
};
const Mcs51ChipHost M1Video::slave_host = { [](void *m, uint32_t a) { return me(m)->slave_rom[a & 0xFFFF]; }, [](void *m, uint32_t p) { return me(m)->slave_in(p); }, [](void *m, uint32_t p, uint8_t v) { me(m)->slave_out(p, v); },
    [](void *, uint32_t) { return (uint8_t)0xFF; }, [](void *, uint32_t, uint8_t) {}, [](void *, uint32_t, uint8_t) {}, [](void *, uint32_t, uint8_t) {} };
}
std::unique_ptr<Machine> make_m1_video(const Game &g) { return std::make_unique<M1Video>(g); }
