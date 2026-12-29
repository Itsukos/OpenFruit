/* An MPU4 with a plasma display of 128 by 32 dots (Barcrest's Big Chief and others). The display has a 68000 and an 8530 with two serial lines.
   The MPU4 sends to it over the two lines it usually has for its display of letters. What is on the board follows MFME. */
#include "m68000.h"
#include "mpu4.h"
extern "C" {
#include "../../src/chips/scc8530.h"
}
namespace {
constexpr uint32_t CLOCK = 9830400, ROM_SIZE = 0x40000, RAM = 0x400000, RAM_SIZE = 0x100000;
class Mpu4Plasma final : public Machine68000 {
public:
    explicit Mpu4Plasma(const Game &g) : Machine68000(CLOCK), rom(pairs(g.video_roms)), board(make_mpu4_with_card(g, card)) {
        rom.resize(ROM_SIZE + 4, 0); card.display = [this](bool clock, bool data) { return bit(clock, data); };
        card.reset_line = [this](bool ready, bool reset) { if (ready) armed = true; else if (reset && armed) { armed = false; start(); } };
        scc_connect(&serial); serial.set_dtr[0] = { [](void *m, uint8_t on) { if (!on) me(m)->at = ACROSS * DOWN; }, this }; serial.set_dtr[1] = { [](void *m, uint8_t on) { if (on) me(m)->sent = 0; }, this };
        serial.sent[1] = { [](void *m, uint8_t v) { me(m)->dots(v); }, this }; start();
    }
    void reset() override { board->reset(); start(); }
    void turn(Switch which, bool on) override { board->inputs = inputs; board->turn(which, on); inputs = board->inputs; }
    bool coin_input(int input) const override { return board->coin_input(input); }
    std::vector<uint8_t> memory() const override { return board->memory(); }
    bool alive() const override { return Machine68000::alive() && board->alive(); }
private:
    static constexpr int ACROSS = 16, DOWN = 32; static Mpu4Plasma *me(void *m) { return (Mpu4Plasma *)m; }
    void start() { at = ACROSS * DOWN; sent = 0; scc_reset(&serial, 2); reset_processor(); }
    // A character from the MPU4 is a low start bit, eight bits and a stop bit. The other way, it takes a bit from the 8530 when the clock goes low.
    int bit(bool clock, bool data) {
        if (!clock) return scc_next_bit(&serial, 0);
        if (bits == 0) { if (!data) bits = 1; } else if (bits == 9) { bits = 0; scc_receive(&serial, 0, shift); } else { bits++; shift = (uint8_t)(shift >> 1 | (data ? 0x80 : 0)); }
        return -1;
    }
    // The picture goes out from the last byte to the first, 16 bytes for each row.
    void dots(uint8_t v) { if (++sent > ACROSS || !at) return; picture[(size_t)--at] = v; if (!at) std::copy(picture.begin(), picture.end(), out.frame.begin()); }

    uint8_t *place_of(uint32_t a) { return a < ROM_SIZE ? &rom[a] : a >= RAM && a < RAM + RAM_SIZE ? &ram[a - RAM] : nullptr; }
    uint32_t read(uint32_t a, int size) override {
        if (const uint8_t *p = place_of(a)) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | p[i]; return v; }
        if (a >= 0xFFFF00) return (uint32_t)scc_read(&serial, a >> 1 & 3) << (size * 8 - 8);
        if (a != RAM - 1) strange++; return 0;
    }
    void write(uint32_t a, int size, uint32_t v) override {
        if (a >= RAM && a < RAM + RAM_SIZE) { uint8_t *p = place_of(a); for (int i = 0; i < size; i++) p[i] = (uint8_t)(v >> (8 * (size - 1 - i))); }
        else if (a >= 0xFFFF00) scc_write(&serial, a >> 1 & 3, (uint8_t)(v >> (size * 8 - 8))); else strange++;
    }
    void devices(int cycles) override {
        scc_run(&serial, (uint8_t)std::min(cycles, 255)); if (scc_interrupt_wanted(&serial)) interrupt(3, 0x1C);
        if ((wait += cycles) < 100) return;
        const int time = wait / 10; wait -= time * 10; board_time += time * 10 * 1000000.0 / CLOCK; const int whole = (int)board_time; board_time -= whole;
        board->inputs = inputs; board->run(whole); if (++looked % 100 == 0) { auto frame = out.frame; out = board->out; out.frame = frame; }
        sound.insert(sound.end(), board->sound.begin(), board->sound.end()); board->sound.clear();
    }
    std::vector<uint8_t> rom, ram = std::vector<uint8_t>(RAM_SIZE + 4); Mpu4Card card; std::unique_ptr<Machine> board; Scc8530 serial{};
    std::array<uint8_t, ACROSS * DOWN> picture{}; int at = 0, sent = 0, bits = 0, wait = 0, looked = 0; double board_time = 0; uint8_t shift = 0; bool armed = false;
};
}
std::unique_ptr<Machine> make_mpu4_plasma(const Game &game) { return std::make_unique<Mpu4Plasma>(game); }
