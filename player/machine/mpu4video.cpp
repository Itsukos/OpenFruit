/* Barcrest MPU4 Video (about 1991): an MPU4 with a second board that has a 68000, a screen and better sound. A serial line joins the two.
   How the board is wired follows MAME's mpu4vid.cpp, copyright James Wallace and David Haywood, BSD-3-Clause. See third_party/mame.
   Which choices a layout can make, and their numbers, are MFME's. */
#include "m68000.h"
#include "mpu4.h"
#include "../sound/chips.h"
#include <cstring>
extern "C" {
#include "../../src/chips/duart68681.h"
#include "../../src/chips/pia6821.h"
#include "../../src/chips/ptm6840.h"
}
namespace {
enum Setting { PROTECTION = 0xF, SOUND_WIRING = 0x47, OTHER_PALETTE = 0x4C, MORE_MEMORY = 0x4D, PERCENTAGE_THERE = 0x52 };
constexpr uint32_t CLOCK = 10000000; constexpr int ROW_TIME = 5550, ROWS = 37, ACROSS = 63;

// Signetics SCN2674: counts the rows of the screen, and tells the program where it is.
class ScreenTimer {
public:
    enum { READY = 2, SPLIT_1 = 4, SPLIT_2 = 1, LINE = 8, BLANK = 0x10 };
    uint8_t interrupts = 0; int row = ROWS - 1; bool shown = false;
    void reset() { int r = row; *this = ScreenTimer(); row = r; }
    uint32_t start() const { return (uint32_t)(data[6] | data[7] << 8); }
    uint8_t read(uint32_t r) const { return r == 0 ? interrupts : r == 1 ? status : data[r & 7]; }
    void write(uint32_t r, uint8_t v) {
        if (r > 1) { if (r < 8) data[r] = v; return; }
        if (!r) { setup[index] = v; if (index < 14) index++; return; }
        if (!v) { reset(); return; }
        if (v == 0xA2 || v == 0xA4 || (v >= 0xA9 && v <= 0xAD) || v == 0xBB || v == 0xBD) { busy = true; status &= ~0x20; }       // moves characters when the beam is not on the screen
        else if ((v & 0xF0) == 0x10) index = std::min(v & 15, 14);
        else switch (v >> 5) {
        case 1: if (v & 8) { shown = v & 1; } break;
        case 2: interrupts &= ~(v & 0x1F); status &= ~(v & 0x1F); break;
        case 3: enabled |= v & 0x1F; break;
        case 4: enabled &= ~(v & 0x1F); break;
        }
    }
    bool run(int cycles) {                                                              // true when a row is complete
        if ((left -= cycles) > 0) return false;
        left += ROW_TIME; if (++row >= ROWS) row = 0;
        happens(LINE); if (row == setup[12]) happens(SPLIT_1); else if (row == setup[13]) happens(SPLIT_2);
        if (!row) { happens(BLANK); if (busy) { busy = false; status |= 0x20; happens(READY); } }
        return true;
    }
private:
    void happens(uint8_t what) { status |= what; interrupts |= enabled & what; }
    std::array<uint8_t, 15> setup{}; std::array<uint8_t, 8> data{}; int index = 0, left = ROW_TIME; uint8_t status = 0x20, enabled = 0; bool busy = false;
};

class Mpu4Video final : public Machine68000 {
public:
    explicit Mpu4Video(const Game &g) : Machine68000(CLOCK), game(g), board(make_mpu4_with_card(g, to_board)) {
        rom = pairs(g.video_roms); rom.resize(rom.size() + 4, 0xFF); samples.rom = g.sound; other_palette = g.setting(OTHER_PALETTE); more_memory = g.setting(MORE_MEMORY); Machine68000::out.video[0] = { ACROSS * 8, ROWS * 8, std::vector<uint32_t>(ACROSS * 8 * ROWS * 8, 0xFF000000), 0 }; start();
    }
    void reset() override { board->reset(); start(); }
    void turn(Switch which, bool on) override { board->inputs = inputs; board->turn(which, on); inputs = board->inputs; }
    bool has_ball() const override { return true; } void roll(int x, int y) override { board->roll(x, y); }
    bool coin_input(int input) const override { return board->coin_input(input); }
    std::vector<uint8_t> memory() const override { return board->memory(); }
    bool alive() const override { return Machine68000::alive() && board->alive(); }
private:
    void start() {
        now = 0; card_line.reset(); board_line.reset(); ptm_reset(&timer, 0x1A3EC0); ptm_wire_clock(&timer, 0, 1); ptm_wire_clock(&timer, 2, 0); ptm_reset(&sample_timer, 1000000);
        pia_connect(&pia, 0, nullptr); pia_reset(&pia); duart_reset(&duart, 1); duart.cycles_per_clock = (int32_t)((uint64_t)CLOCK * 64 / 3686400); duart_update_timing(&duart);
        screen.reset(); music.reset(); samples.reset(); samples.set_rate(16000); colours.fill(0xFF000000); reset_processor();
    }
    /* Memory: the program, more of it for some, what is on the screen, the characters' pictures, and the devices. */
    uint8_t *place_of(uint32_t a) {
        if (a >= 0x600000 && a < 0x640000 && more_memory) return &more[a - 0x600000];
        if (a >= 0x800000 && a < 0x820000) return &text[a - 0x800000];
        if (a >= 0xC00000 && a < 0xC20000) return &pictures[a - 0xC00000];
        return nullptr;
    }
    uint32_t read(uint32_t a, int size) override {
        a &= 0xFFFFFF; const uint8_t *p = place_of(a); if (!p && a < 0x800000) { if (a + 4 > rom.size()) return ~0u >> (32 - 8 * size); p = &rom[a]; }
        if (p) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | p[i]; return v; }
        return size == 1 ? device_read(a) : (uint32_t)device_read(a) << (size * 8 - 8);
    }
    void write(uint32_t a, int size, uint32_t v) override {
        a &= 0xFFFFFF; if (uint8_t *p = place_of(a)) { for (int i = 0; i < size; i++) p[i] = (uint8_t)(v >> (8 * (size - 1 - i))); return; }
        if (a >= 0x800000) device_write(a, (uint8_t)(v >> (size * 8 - 8)));
    }
    uint8_t device_read(uint32_t a) {
        const uint8_t r = a >> 1 & 7;
        if (a >> 16 == 0xA0) return other_palette ? r == 2 ? mask : 0 : r & 1 ? 0 : palette_read();
        if (a >> 16 == 0xB0) return screen.read(r);
        switch (a & 0xFFFF00) {
        case 0xE00000: case 0xFF8000: return r & 1 ? card_line.read() : card_line.status();
        case 0xE01000: case 0xFF9000: return ptm_read(&timer, r);
        case 0xE02000: pia.input[1] = (uint8_t)(0x10 | (game.setting(PERCENTAGE_THERE) ? ~game.percentage & 15 : 0)); return pia_read(&pia, r & 3);
        case 0xE03000: return ptm_read(&sample_timer, r);
        case 0xE04000: return duart_read(&duart, a >> 1 & 15);
        case 0xE05000: return question;
        case 0xFFA000:
            if ((a & 0xF0) == 0x40) return ptm_read(&sample_timer, r);
            if ((a & 0xF0) == 0x60) { pia.input[1] = (uint8_t)(samples.ready() << 7 | samples.idle() << 6); return pia_read(&pia, r & 3); }
            break;
        case 0xFFD000:                                                                  // a chip that answers questions, so that a program only runs with its own
            if (game.setting(PROTECTION)) return question & 0xFC;
            if (game.answers.empty()) return (uint8_t)regs.dar[0];                          // no list of its answers: say what the program will compare it with
            if (size_t n = (size_t)answer * 64 + question; n < game.answers.size()) answer = game.answers[n] & 0x3F; else answer = 0;
            return (uint8_t)((answer & 0x3E) << 2);
        }
        strange++; return 0;
    }
    void device_write(uint32_t a, uint8_t v) {
        const uint8_t r = a >> 1 & 7;
        if (a >> 16 == 0xA0) { if (other_palette) other_write(r, v); else if (r & 1) colour_at = v & 0x1F; else palette_write(v); return; }
        if (a >> 16 == 0xB0) { screen.write(r, v); return; }
        switch (a & 0xFFFF00) {
        case 0x900000: if (a & 2) music.select(v); else music.write(v); return;
        case 0xE00000: case 0xFF8000: if (r & 1) card_line.write(v); else { card_line.set(v); board_line.carrier(card_line.request()); } return;
        case 0xE01000: case 0xFF9000: ptm_write(&timer, r, v); return;
        case 0xE02000: sound_port(r & 3, v, !game.setting(SOUND_WIRING)); return;
        case 0xE03000: sample_rate(r, v); return;
        case 0xE04000: duart_write(&duart, a >> 1 & 15, v); return;
        case 0xE05000: question = v; return;
        case 0xFFD000: question = v & 0x3F; return;
        case 0xFFA000: if ((a & 0xF0) == 0x40) { sample_rate(r, v); return; } if ((a & 0xF0) == 0x60) { sound_port(r & 3, v, false); return; } break;
        }
        strange++;
    }
    void sample_rate(uint8_t r, uint8_t v) { ptm_write(&sample_timer, r, v); if ((r & 3) == 3) samples.set_rate(ptm_sample_rate(&sample_timer)); }
    void sound_port(uint8_t r, uint8_t v, bool lines_on_a) {
        pia_write(&pia, r, v); const uint8_t a = pia.output[0], b = pia.output[1];
        if (lines_on_a && pia.c2_changed[0]) sample_lines(a >> 7, pia.line[0].c2);
        if (pia.changed[0] & (lines_on_a ? 0x7F : 0xFF)) samples.latch(a);
        if (lines_on_a && pia.changed[0] & 0x80) sample_lines(a >> 7, pia.line[0].c2);
        if (pia.changed[1] & 3) sample_lines(b >> 1 & 1, b & 1);
    }
    void sample_lines(bool second, bool start) { samples.channel_line(second); samples.start_line(start); }

    /* Colours. An EF9369 has 16 of 12 bits, that the program changes while the picture goes out. The other chip has 256 of 18 bits. */
    uint8_t palette_read() { uint8_t v = parts[colour_at]; if (colour_at & 1) v &= 15; colour_at = (colour_at + 1) & 31; return v; }
    void palette_write(uint8_t v) {
        static constexpr uint8_t level[16] = { 0, 0x1F, 0x3C, 0x57, 0x70, 0x87, 0x9C, 0xAF, 0xC0, 0xCF, 0xDC, 0xE7, 0xF0, 0xF7, 0xFC, 0xFF };
        parts[colour_at] = v; const size_t n = colour_at >> 1; const uint8_t low = parts[n * 2], high = parts[n * 2 + 1] & 15; colours[n] = 0xFF000000 | (uint32_t)level[high] << 16 | (uint32_t)level[low >> 4] << 8 | level[low & 15]; colour_at = (colour_at + 1) & 31;
    }
    void other_write(uint8_t r, uint8_t v) {
        if (r == 4) { colour_at = v; part = 0; } else if (r == 2) mask = v;
        else if (r == 1) { mixed = mixed << 8 | (uint8_t)(v << 2); if (++part == 3) { part = 0; colours[colour_at++] = 0xFF000000 | (mixed & 0xFFFFFF); } }
    }
    // One row of 63 characters. The memory starts with a list of where each row is.
    void draw_row(int row) {
        uint32_t *line = &out.video[0].pixels[(size_t)row * 8 * ACROSS * 8]; if (!screen.shown) return;
        auto word = [&](uint32_t n) { const uint8_t *p = &text[n * 2 & 0x1FFFF]; return (uint32_t)(p[0] << 8 | p[1]); };
        const uint32_t entry = screen.start() + (uint32_t)row * 2, at = (word(entry) & 0xFF) | (word(entry + 1) & 0x3F) << 8, kind = word(entry + 1) & 0xC0;
        for (uint32_t x = 0; x < ACROSS; x++) {
            const uint32_t c = word(at + x), attribute = c >> 12; const uint8_t *p = &pictures[(c & 0xFFF) * 32]; const uint32_t *colour = &colours[other_palette ? attribute * 16 : 0];
            for (uint32_t y = 0; y < 8; y++) {
                const uint8_t *q = p + (kind ? (y >> 1) + (kind & 0x40 ? 4 : 0) : y) * 4;       // some rows show the upper or lower half of characters, twice as high
                for (uint32_t i = 0; i < 8; i++) { uint32_t v = (q[0] << i >> 4 & 8) | (q[1] << i >> 5 & 4) | (q[2] << i >> 6 & 2) | (q[3] << i >> 7 & 1); if (!other_palette) v &= attribute; line[(size_t)y * ACROSS * 8 + x * 8 + i] = colour[v]; }
            }
        }
    }

    void devices(int cycles) override {
        for (tick += cycles; tick >= 10; tick -= 10) {
            ptm_step(&timer); ptm_step(&sample_timer);
            if (timer.timer[0].pin_fell) { timer.timer[0].pin_fell = 0; card_line.run(1, [this](uint8_t v) { board_line.receive(v); }); board_line.run(1, [this](uint8_t v) { card_line.receive(v); }); }
        }
        card_line.carrier(board_line.request()); card_line.hold(board_line.interrupt()); board_line.hold(card_line.interrupt());
        if (duart.busy) duart_run(&duart, cycles);
        const int row = screen.row; if (screen.run(cycles)) { draw_row(row); if (!screen.row) out.video[0].turn++; }
        if (duart.isr & duart.imr) interrupt(6); if (screen.interrupts) interrupt(3); else if (card_line.interrupt()) interrupt(2); else if (timer.status & 0x80) interrupt(1);
        if ((board_wait += cycles) >= 100) {
            board_wait -= 100; board->inputs = inputs; board->run(10); auto video = std::move(out.video); if (board_shown++ % 100 == 0) out = board->out; out.video = std::move(video);
            for (int16_t v : board->sound) sound.push_back((int16_t)std::clamp(v + (music.next(1.0 / SOUND_RATE) * 0.6f + samples.next(1.0 / SOUND_RATE) * 0.6f) * 24000, -32767.f, 32767.f)); board->sound.clear();
        }
    }

    const Game &game; Acia6850 card_line{ 1, true }, board_line{ 1, true }; Mpu4Card to_board{ &board_line, {}, {} }; std::unique_ptr<Machine> board; std::vector<uint8_t> rom;
    std::vector<uint8_t> text = std::vector<uint8_t>(0x20004), pictures = std::vector<uint8_t>(0x20004), more = std::vector<uint8_t>(0x40004);
    Ptm6840 timer{}, sample_timer{}; Pia6821 pia{}; Duart68681 duart{}; ScreenTimer screen; Saa1099 music; Oki6376 samples;
    std::array<uint8_t, 32> parts{}; std::array<uint32_t, 256> colours{}; uint8_t colour_at = 0, mask = 0, question = 0, answer = 0; int part = 0; uint32_t mixed = 0; bool other_palette = false, more_memory = false; int tick = 0, board_wait = 0, board_shown = 0;
};
}
std::unique_ptr<Machine> make_mpu4_video(const Game &game) { return std::make_unique<Mpu4Video>(game); }
