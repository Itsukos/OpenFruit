/* Barcrest MPU5 (1995): a 68340 with a second serial chip, a custom chip for lamps, switches and sound commands, a security chip, and cards for more lamps and for reels
   that hang on a serial line. The hardware's behaviour, the messages of the cards and the numbers of a layout's settings are those of MFME. */
#include "cctalk.h"
#include "dataport.h"
#include "m68340.h"
#include "secmeter.h"
#include <algorithm>
#include <cstring>
#include <ctime>
#include <map>
extern "C" {
#include "../../src/chips/duart68681.h"
}
namespace {
enum Setting { COIN_MECH = 0x19, HOPPERS = 0x1C, HAS_SEC = 0x1E, REEL_MOTORS = 0x27, REEL_MOTORS_2 = 0x4E, REEL_CARD_ANSWERS = 0x4F, REEL_SENSORS = 0x50, REEL_SENSORS_2 = 0x51, NO_METER_SENSE = 0x31, LAMP_CARD_3_GROUPS = 0x33, HOPPER_MODELS = 0x90, ACCEPTORS, SECURITY = 0x46, SECURITY_CODE = 0x47, NO_LAMP_CHECK = 0x48, REEL_CARD_SWITCHES = 0x4E, MISSING_LAMP_CARD = 0x92, LARGE_MEMORY = 0xAA };
constexpr int TICK = 20000, HOPPER_TICK = 0x4083, IDLE_TICKS = 750;
constexpr uint8_t reversed(int v) { return (uint8_t)((v & 1) << 3 | (v & 2) << 1 | (v & 4) >> 1 | (v & 8) >> 3); }
uint16_t crc16(uint16_t crc, uint8_t v) { crc ^= v; for (int i = 0; i < 8; i++) crc = (uint16_t)(crc & 1 ? crc >> 1 ^ 0xA001 : crc >> 1); return crc; }

// The security chip: a small processor with the switches for stake, jackpot and percentage, a code, and a clock. Two lines to it, one back.
class SecurityChip {
public:
    int type = 0; uint8_t first = 0, percentage = 0, switches = 0, jackpot = 0; std::array<uint8_t, 4> code{};
    void reset() { *this = SecurityChip{ type, first, percentage, switches, jackpot, code }; }
    void data(bool v) {
        if (clock_line) {
            started = true;
            if (!type) { list = { first, reversed(switches >> 4), reversed(switches & 15), reversed(percentage), jackpot }; } else { left = 0; list = { (uint8_t)(first << 4 | jackpot) }; bits = 0; taken = 0; }
            at = 0; out = list[0];
        }
        line = v;
    }
    void clock(bool v) {
        if (!v && clock_line && !started) {
            taken = (uint8_t)(taken << 1 | line); out <<= 1;
            if (++bits == 8) { if (!type) at++; else byte(taken); taken = 0; bits = 0; out = at < list.size() ? list[at] : 0; }
        } else if (v && !clock_line) answer = out >> 7;
        started = false; clock_line = v;
    }
    bool answer = false;
private:
    void one(uint8_t v) { left = 1; list = { v }; at = 0; }
    void byte(uint8_t v) {
        if (!left) {
            command = v; at = 0; if (v > 4) return;
            left = v == 4 ? 1 : 2; list = { 0, 0 }; if (!v) list = { reversed(percentage), (uint8_t)(reversed(switches >> 4) << 4 | reversed(switches & 15)) };
            return;
        }
        left--; at++; if (!left) return;
        if (command == 1 && v < 4) one(code[v]);
        else if (command == 2) {
            uint32_t time = (uint32_t)std::time(nullptr) + 0x83AA7E80u;                 // seconds since 1900
            if (v == 0x16) one(type == 2 && !asked++ ? 0x5A : 0xA5); else one((uint8_t)(time >> 8 * (3 - (v >= 0x1C && v < 0x20 ? v - 0x1C : 0))));
        }
    }
    bool clock_line = false, line = false, started = false; std::vector<uint8_t> list{ 0 }; size_t at = 0; uint8_t out = 0, taken = 0, command = 0; int bits = 0, left = 0, asked = 0;
public:
    SecurityChip() = default;
    SecurityChip(int t, uint8_t f, uint8_t p, uint8_t s, uint8_t j, std::array<uint8_t, 4> c) : type(t), first(f), percentage(p), switches(s), jackpot(j), code(c) {}
};

// Sampled sound out of the program's own ROM: eight channels.
class Samples {
public:
    const std::vector<uint8_t> *rom = nullptr;
    struct Channel { const std::vector<int16_t> *data = nullptr; double at = 0, step = 0; float left = 1, right = 1; int rate = 16000; };
    std::array<Channel, 8> channel;
    void play(int c, uint32_t address) { const auto &s = sample(address & 0x7FFFFF); channel[(size_t)c].data = s.empty() ? nullptr : &s; channel[(size_t)c].at = 0; }
    void stop(int c) { channel[(size_t)c].data = nullptr; }
    float next() {
        float v = 0;
        for (Channel &c : channel) if (c.data) {
            size_t i = (size_t)c.at; float part = (float)(c.at - (double)i), a = (*c.data)[i], b = i + 1 < c.data->size() ? (*c.data)[i + 1] : 0;
            v += (a + (b - a) * part) / 32768 * (c.left + c.right) / 2; if ((c.at += (double)c.rate / SOUND_RATE) >= (double)c.data->size()) c.data = nullptr;
        }
        return v;
    }
    static int rate(uint8_t number) {
        static constexpr std::pair<uint8_t, int> rates[] = { { 15, 2000 }, { 14, 2118 }, { 13, 2244 }, { 12, 2519 }, { 11, 2669 }, { 10, 2996 }, { 9, 3363 }, { 8, 3775 }, { 7, 4000 }, { 30, 4237 }, { 6, 4489 }, { 28, 5039 }, { 5, 5339 }, { 26, 5656 },
            { 47, 5993 }, { 4, 6349 }, { 45, 6727 }, { 24, 7127 }, { 44, 7550 }, { 3, 8000 }, { 62, 8475 }, { 22, 8979 }, { 41, 9513 }, { 79, 10079 }, { 2, 10678 }, { 77, 11313 }, { 39, 11986 }, { 20, 12699 }, { 75, 13454 }, { 56, 14254 }, { 110, 15101 },
            { 1, 16000 }, { 126, 16951 }, { 143, 17959 }, { 36, 19027 }, { 71, 20158 }, { 18, 21357 }, { 105, 22627 }, { 35, 23972 }, { 52, 25398 }, { 172, 26908 }, { 120, 28508 }, { 239, 30203 }, { 0, 32000 } };
        for (auto r : rates) if (r.first == number) return r.second;
        return 0;
    }
private:
    const std::vector<int16_t> &sample(uint32_t address) {
        auto found = decoded.find(address); if (found != decoded.end()) return found->second;
        std::vector<int16_t> &to = decoded[address]; if (address < 16 || address >= rom->size() || std::memcmp(&(*rom)[address - 16], "SAMP", 4)) return to;
        const uint8_t *head = &(*rom)[address - 16], *data = head + 16; size_t room = rom->size() - address, count = (size_t)head[6] << 24 | (size_t)head[7] << 16 | (size_t)head[8] << 8 | head[9];
        if (head[12] != 1) { count = std::min(count, room / 2); to.resize(count); for (size_t i = 0; i < count; i++) to[i] = (int16_t)(data[2 * i] | data[2 * i + 1] << 8); return to; }
        static constexpr int16_t steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
            876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
        static constexpr int8_t move[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int level = 0, index = 0; count = std::min(count, room * 2); to.resize(count);
        for (size_t i = 0; i < count; i++) {
            int n = data[i / 2] >> (i & 1 ? 0 : 4) & 15, step = steps[index], change = step >> 3; if (n & 4) change += step; if (n & 2) change += step >> 1; if (n & 1) change += step >> 2;
            level = std::clamp(n & 8 ? level - change : level + change, -32768, 32767); index = std::clamp(index + move[n & 7], 0, 88); to[i] = (int16_t)level;
        }
        return to;
    }
    std::map<uint32_t, std::vector<int16_t>> decoded;
};

// A motor that pushes out coins, and two sensors that a coin passes. A tick is about a millisecond.
struct Hopper {
    void drive(bool on) { if (on && !motor) { state = 0; wait = 120; } motor = on; if (!on) first = second = false; }
    void tick() {
        if (!motor || --wait > 0) return;
        switch (state) { case 0: first = true; wait = 5; break; case 1: second = true; wait = 20; break; case 2: first = false; wait = 5; break; default: second = false; wait = 120; }
        state = (state + 1) & 3;
    }
    bool motor = false, first = false, second = false; int state = 0, wait = 0;
};

class Mpu5 final : public Machine68340 {
public:
    explicit Mpu5(const Game &g) : game(g), setting{ &g } {
        if (g.roms.size() < 2) { if (!g.roms.empty()) rom = g.roms[0]; }
        else for (size_t k = 0; k + 1 < g.roms.size() + 1; k += 2) {                    // pairs: one file has the upper half of each word
            size_t base = k * 0x80000; for (size_t half = 0; half < 2 && k + half < g.roms.size(); half++) {
                const auto &f = g.roms[k + half]; if (rom.size() < base + 2 * f.size()) rom.resize(base + 2 * f.size(), 0xFF); for (size_t i = 0; i < f.size(); i++) rom[base + 2 * i + half] = f[i];
            }
        }
        if (rom.size() < 0x1000) rom.resize(0x1000, 0xFF); ram.assign(setting(LARGE_MEMORY) ? 0x20000 : 0x10000, 0); std::copy_n(g.memory.begin(), std::min(g.memory.size(), ram.size()), ram.begin());
        security.type = setting(SECURITY); security.first = (uint8_t)g.stake; security.percentage = (uint8_t)g.percentage; security.jackpot = (uint8_t)g.jackpot; security.switches = g.switches[1];
        uint32_t c = g.setting(SECURITY_CODE); for (int i = 0; i < 4; i++) security.code[(size_t)i] = (uint8_t)(c >> 8 * i);
        if (!c) find_code();
        hopper_kind = setting(HOPPERS); sec_present = setting(HAS_SEC); samples.rom = &rom;
        coins.fit(g);
        coins.reply = [this](const std::vector<uint8_t> &m) { duart_queue_b(&duart, m.data(), (uint8_t)m.size(), 0); };
        for (size_t i = 0; i < 10; i++) reel[i].setup(g.reel[i], g.reel[i].steps - 2, 3, -1);
        reset();
    }
    void reset() override {
        now = 0; lamp_cards.clear(); reel_cards.clear(); frame = {}; idle_ticks = 0; duart_reset(&duart, 0); port.reset(); duart.sent[0] = { [](void *m, uint8_t v) { ((Mpu5 *)m)->port.receive(v, (int64_t)((Mpu5 *)m)->now, ((Mpu5 *)m)->clock); }, this }; duart.sent[1] = { [](void *m, uint8_t v) { ((Mpu5 *)m)->coins.receive(v); duart_receive_b(&((Mpu5 *)m)->duart, v); }, this }; coins.reset();
        select_register = 0xFF; select = 0; lamp_data = digit_data = meters = 0; crc = 0; sound_ready = 0; sound_status = 0x99; sound_command = 0; skip = 0; low_nibble = 0; security.reset(); sec = {}; hopper = {}; display = {}; samples.channel = {}; reset_chip(); hopper_sense();
    }
    bool serial_coin(bool note, int number) override { return coins.insert(note ? CcTalk::NOTES : CcTalk::COINS, number); }
    CoinTimes coin_times() const override { return { 10, 100, 25, 0 }; }
    void turn(Switch which, bool on) override {
        static constexpr int tags[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (int n = setting(tags[which], 0xFF); n != 0xFF) press(n, on);
    }
    std::vector<uint8_t> memory() const override { return ram; }
private:
    struct LampCard; struct ReelCard;
    /* What the chip selects reach: ROM, devices, and RAM twice. */
    uint32_t outside_read(int s, uint32_t a, int size) override {
        if (s == 1) { a &= 0x7FFFFF; if (a + (uint32_t)size <= rom.size()) { const uint8_t *p = &rom[a]; return size == 2 ? (uint32_t)(p[0] << 8 | p[1]) : size == 4 ? (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3] : p[0]; } return 0; }        // some programs have the sums of memory that is not there
        if (s >= 3) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | ram[(a + (uint32_t)i) & (ram.size() - 1)]; return v; }
        if (s == 2) { uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | device_read(a - sim.base[1] + (uint32_t)i); return v; }
        return 0;
    }
    void outside_write(int s, uint32_t a, int size, uint32_t v) override {
        if (s >= 3) for (int i = 0; i < size; i++) ram[(a + (uint32_t)i) & (ram.size() - 1)] = (uint8_t)(v >> 8 * (size - 1 - i));
        else if (s == 2) { if (size == 1) device_write(a - sim.base[1], (uint8_t)v); else if ((a & 0xF0) == 0xD0) device_write(a - sim.base[1], v != 0); else for (int i = 0; i < size; i++) if ((a & 0xF0) != 0xF0) device_write(a - sim.base[1] + (uint32_t)i, (uint8_t)(v >> 8 * (size - 1 - i))); }
    }
    uint8_t device_read(uint32_t o) {
        switch (o & 0xF0) {
        case 0xD0: if (security.type) extra += 250; return security.answer;
        case 0xE0: duart_set_inputs(&duart, board_lines((int)o & 15)); return duart_read(&duart, o & 15);
        case 0xF0: switch (o & 15) {
            case 1: return sound_status; case 2: return playing(); case 5: return select_register; case 8: case 0xA: return (uint8_t)crc;
            case 0xD: hopper_sense(); return (uint8_t)((select >= 1 && select <= 4 ? inputs[(size_t)select - 1] << 4 : 0) | low_nibble);
            case 0xF: return (uint8_t)~(setting(COIN_MECH) << 2 | inputs[10]);
            } return 0;
        }
        return 0;
    }
    void device_write(uint32_t o, uint8_t v) {
        switch (o & 0xF0) {
        case 0xD0: if (security.type) extra += 250; if ((o & 14) == 4) security.data(v & 1); else if ((o & 14) == 6) security.clock(v != 0); return;
        case 0xE0: { uint8_t old = duart.outputs; duart_write(&duart, o & 15, v); if (old != duart.outputs) board_outputs(old); return; }
        case 0xF0: switch (o & 15) {
            case 1: lamp_data = v; lamp_row.write(select - 1, v, now, &out.lamp[0]); note_lamps(); return;
            case 3: digit_data = v; digits(); return;
            case 5: { select_register = v; uint8_t on = (uint8_t)~v; select = 0; if (on && !(on & (on - 1))) while (!(on >> select++ & 1)) {} if (select) { lamp_row.write(select - 1, lamp_data, now, &out.lamp[0]); note_lamps(); } else lamp_row.select(-1, now, &out.lamp[0]); digits(); return; }
            case 7: switched(0x228, v); return;
            case 9: if (sec_present) { sec.on(!(v & 4)); sec.clock(!(v & 1), !(v & 2), now); } else { meters = v; out.meters = v; } return;
            case 0xB: if (v & 0x40) sound_order(); return;
            case 0xD: crc = crc16(crc, v); return;
            }
        }
    }
    void switched(size_t first, uint8_t v) { for (size_t i = 0; i < 8; i++) out.lamp[first + i] = v >> i & 1 ? 255 : 0; }
    void note_lamps() { if (select < 1 || select > 8) return; uint8_t &seen = lamps_seen[(size_t)select - 1]; if (lamp_data & ~seen) new_lamp = true; seen = lamp_data; }
    void digits() { if (select) for (size_t i = 0; i < 8; i++) { uint32_t bit = 1u << (select - 1); uint32_t &d = out.digit[i]; d = digit_data >> i & 1 ? d | bit : d & ~bit; out.digit_light[i] = 255; } }

    /* The second serial chip is mostly used for its six inputs and eight outputs. */
    uint8_t board_lines(int r) {
        uint8_t v = 0; if (0x100 >> select & game.switches[0]) v |= 1; if (!setting(NO_METER_SENSE)) v |= 6;
        if ((r == 0xD || r == 4) && lamp_data && select && !setting(NO_LAMP_CHECK)) { if (new_lamp) v |= 8; new_lamp = false; }
        if (sec_present ? !sec.answer : meters != 0) v |= 0x10; if ((duart.outputs & 15) != 15) v |= 0x20; return v;
    }
    void board_outputs(uint8_t old) {
        uint8_t v = duart.outputs, changed = old ^ v; for (size_t i = 0; i < 4; i++) out.lamp[0x230 + i] = v >> i & 1 ? 0 : 255;
        if (hopper_kind != 4 && hopper_kind != 7) { hopper[0].drive(!(v & 1)); hopper[1].drive(!(v & 4)); }
        if (changed & 0x20) display.reset_line(v & 0x20); if (changed & 0x40) display.clock(v & 0x40, v & 0x80);
        if (changed & 0x60) out.letters[0] = display.shown;
    }
    void hopper_sense() {
        int a = hopper[0].first, b = hopper[0].second, c = hopper[1].first, o = duart.outputs, v = 0, one = a ^ (o >> 1 & 1), two = c ^ (o >> 3 & 1);      // the program can turn the light of the sensors off
        switch (hopper_kind) { case 0: v = one; break; case 1: v = 3 - b - 2 * a; break; case 2: v = one | two << 2; break; case 6: v = one | two << 3; break; case 3: v = a; break; case 4: v = 15; break; case 5: v = one | 14; break; case 7: v = ~inputs[13]; break; }
        low_nibble = (uint8_t)(v & 15);
    }

    /* Sound. The program leaves its order in its memory and the interrupt table says where. */
    void sound_order() {
        if (sound_ready < 2) { sound_ready++; sound_status = 0x99; return; }
        uint8_t b[18]; uint32_t at = read(regs.vbr + 0x5C, 4); for (uint32_t i = 0; i < 18; i++) b[i] = (uint8_t)read(at + i, 1);
        sound_command = b[0]; int c = b[0] >> 5; if (skip) { skip--; sound_status = 3; return; }
        auto &ch = samples.channel[(size_t)c]; sound_status = 0;
        switch (b[0] & 31) {
        case 0: sound_status = 0x99; break;
        case 1: case 2: samples.play(c, (uint32_t)(b[2] << 24 | b[3] << 16 | b[4] << 8 | b[5])); break;
        case 3: break;
        case 4: case 5: samples.stop(c); break;
        case 6: for (int i = 0; i < 8; i++) samples.stop(i); break;
        case 7: if (int r = Samples::rate(b[1])) ch.rate = r; break;
        case 8: ch.left = std::min(255, b[0xE] * 2) / 255.f; break;
        case 9: ch.right = std::min(255, b[0x10] * 2) / 255.f; break;
        case 0xB: skip = 1; break;
        case 0xC: sound_status = 3; break;
        case 0xA: case 0xD: case 0xE: break;
        default: sound_status = 1;
        }
    }
    uint8_t playing() const {
        int c = sound_command & 15; if (!c) return 0x85; if (c == 12) return sound_command == 12 ? 0 : 1;
        uint8_t v = 0; for (size_t i = 0; i < 8; i++) if (samples.channel[i].data) v |= 1 << i;
        return v;
    }

    void before() override { if (code_place && regs.pc == code_place) take_code(); }
    void clock_changed() override { duart.cycles_per_clock = (int32_t)((uint64_t)clock * 64 / 3686400); duart_update_timing(&duart); }
    bool dma_waits(int channel) override { return channel == 0 || uart.outputs & 0x40; }
    uint8_t port_a_in() override { return (uint8_t)~inputs[11]; }
    void port_a_out(uint8_t v) override { switched(0x220, v); }
    void devices(int cycles) override {
        if ((ticks += cycles) >= TICK) {
            ticks -= TICK; for (auto &c : reel_cards) c->tick();
            if (idle_ticks < IDLE_TICKS && ++idle_ticks == IDLE_TICKS) { for (auto &c : lamp_cards) if (!c->first) c->reset(); for (auto &c : reel_cards) if (!c->first) c->reset(); }
            if (++slow == 10) { slow = 0; for (auto &c : lamp_cards) c->tick(); }
        }
        if ((hopper_ticks += cycles) >= HOPPER_TICK) { hopper_ticks -= HOPPER_TICK; hopper[0].tick(); hopper[1].tick(); }
        if ((coin_ticks += cycles) >= (int)(clock / 5000)) { coin_ticks = 0; coins.run(200); if (coins.restart_wanted) { reset(); return; } }
        if (duart.isr & duart.imr) interrupt(3, duart.ivr);
        if (duart.busy) duart_run(&duart, cycles);
        if (port.answers((int64_t)now)) duart_receive_a(&duart, DataPort::ACKNOWLEDGE);
        for (heard += cycles; heard >= clock / (double)SOUND_RATE; heard -= clock / (double)SOUND_RATE) sound.push_back((int16_t)(std::clamp(samples.next(), -1.f, 1.f) * 30000));
    }

    /* Security codes. If a layout has none, the program shows it: it compares the code with its own at a place that all have in common. */
    void find_code() {
        for (size_t i = 0; i + 104 < rom.size(); i += 2) if (!std::memcmp(&rom[i], "OLD ", 4)) {
            for (size_t k = i + 4; k < i + 104; k += 2) if (rom[k] == 0xB0 && (rom[k + 1] == 0x92 || rom[k + 1] == 0x94 || rom[k + 1] == 0x95)) { code_place = (uint32_t)k; return; }
        }
    }
    void take_code() {
        uint32_t code = regs.dar[0], to = regs.dar[8 + (rom[code_place + 1] & 7)]; for (int i = 0; i < 4; i++) security.code[(size_t)i] = (uint8_t)(code >> 8 * (3 - i));
        write(to, 4, code); code_place = 0;
    }

    /* The cards on the serial line. A message starts with 7F, and 7F within a message is sent twice. */
    void serial_a(uint8_t v) override {
        idle_ticks = 0;
        if (!frame.escaped && v == 0x7F) { frame.escaped = true; return; }
        bool start = frame.escaped && v != 0x7F; frame.escaped = false;
        if (start) { frame = {}; frame.bytes = { 0x7F, v }; frame.crc = crc16(0xFFFF, v); frame.left = -1; return; }
        if (frame.bytes.empty()) return;
        frame.crc = crc16(frame.crc, v); frame.bytes.push_back(v); size_t n = frame.bytes.size();
        if (n == 3) { frame.head = 3; frame.left = (v & 15) == 15 ? -2 : (v & 15) + 2; frame.length = v & 15; return; }
        if (frame.left == -2) { frame.head = 4; frame.length = v; frame.left = v + 2; return; }
        if (--frame.left) return;
        if (!frame.crc) message();
        frame.bytes.clear();
    }
    struct Card {
        Card(Mpu5 &mm, int n) : m(mm), number(n) {}
        virtual ~Card() = default; virtual void reset() { toggle = 1; first = true; } virtual void command(int c, const uint8_t *d, int length) = 0; virtual void tick() = 0;
        void answer(std::initializer_list<uint8_t> data) { count = 0; for (uint8_t v : data) reply[(size_t)count++] = v; answered = true; refused = false; }
        Mpu5 &m; int number, toggle = 1; bool first = true, answered = false, refused = false; std::array<uint8_t, 32> reply{}; int count = 0; std::vector<uint8_t> sent;
    };
    void message() {
        const uint8_t address = frame.bytes[1], kind = address >> 4, control = frame.bytes[2]; const uint8_t *data = &frame.bytes[(size_t)frame.head]; int length = frame.length, number = address >> 1 & 7;
        if (kind == 15) { for (auto &c : lamp_cards) if ((address & 15) == 15 || !(address & 15)) to_card(*c, control, data, length, true); for (auto &c : reel_cards) if ((address & 15) == 15 || (address & 15) == 1) to_card(*c, control, data, length, true); return; }
        Card *card = nullptr;
        if (kind == 0) { if (int skip_card = setting(MISSING_LAMP_CARD); skip_card && skip_card == number) return; for (auto &c : lamp_cards) if (c->number == number) card = c.get(); if (!card && lamp_cards.size() < 4) { lamp_cards.push_back(std::make_unique<LampCard>(*this, number, (int)lamp_cards.size())); card = lamp_cards.back().get(); } }
        else if (kind == 1) { for (auto &c : reel_cards) if (c->number == number) card = c.get(); if (!card && number < 2) { reel_cards.push_back(std::make_unique<ReelCard>(*this, number)); card = reel_cards.back().get(); } }
        if (!card) return;
        if ((address & 1) == card->toggle && !card->first) { uart68340_queue_a(&uart, card->sent.data(), (int32_t)card->sent.size(), 1); return; }
        card->toggle = address & 1; to_card(*card, control, data, length, false);
    }
    void to_card(Card &c, uint8_t control, const uint8_t *data, int length, bool everyone) {
        c.answered = false; bool restart = false; int what = control >> 4;
        if (what == 0 || what == 2) c.answer({}); else if (what == 1) return;
        else if (what == 15) { switch (length > 0 ? data[0] : 0) { case 0x10: c.answer({}); restart = true; break; case 0x15: case 0x18: c.answer({}); break; case 0x19: c.answer({ 0x50 }); break; case 0x11: case 0x13: case 0x14: case 0x16: case 0x17: return; default: c.command(what, data, length); } }
        else c.command(what, data, length);
        if (c.answered && !everyone) {
            std::vector<uint8_t> s = { 0x7F, frame.bytes[1] }; if (c.first) { s.push_back(0xF1); s.push_back(0xF0); c.first = false; } else if (c.refused) { s.push_back(0xF1); s.push_back(0xF4); } else { s.push_back((uint8_t)c.count); s.insert(s.end(), c.reply.begin(), c.reply.begin() + c.count); }
            uint16_t sum = 0xAAAA; for (size_t i = 1; i < s.size(); i++) sum = crc16(sum, s[i]);
            s.push_back((uint8_t)sum); s.push_back((uint8_t)(sum >> 8)); c.sent = s; uart68340_queue_a(&uart, s.data(), (int32_t)s.size(), 1);
        }
        if (restart) c.reset();
    }

    // Two or three groups of 64 lamps, eight digits, a display and 16 switches.
    struct LampCard final : Card {
        LampCard(Mpu5 &mm, int n, int order) : Card(mm, n), place(order) { groups = m.setting(LAMP_CARD_3_GROUPS) ? 3 : 2; base = 0x40 + order * groups * 64; on.fill(0xFA); }
        void reset() override { Card::reset(); on.fill(0xFA); period = 0x1F; state = {}; digit = {}; letters = {}; show_digits(); }
        void command(int c, const uint8_t *d, int length) override {
            switch (c) {
            case 8: if (length > 3) write_all(d + 4, d + length); switches(); return;
            case 9: if (length == 1) { bool lit = d[0] & 4; if (!lit) letters.reset_line(false); letters.reset_line(true); answer({ 0 }); } else { letters.reset_line(false); letters.reset_line(true); answer({}); } show_letters(); return;
            case 10: for (int i = 0; i < length; i++) letters.byte(d[i]); show_letters(); answer({}); return;
            case 11: write_all(d, d + length); switches(); return;
            case 12: test = length ? d[0] + 1 : 1; answer({}); return;
            case 13: { bool lit = new_lamp && !test && !m.setting(NO_LAMP_CHECK); new_lamp = false; test = 0; answer({ (uint8_t)(lit ? 0x20 : 0) }); return; }
            case 14: if (length == 1) on.fill(d[0]); else if (length >= 8) { std::copy_n(d, 8, on.begin()); if (length >= 16 && d[8]) period = d[8]; } answer({}); return;
            case 15: if (length && d[0] == 0x12) answer({ 1, 0, 3 }); else if (length && d[0] == 0xFD) answer({ (uint8_t)(groups == 3 ? 8 : 0) }); else if (length && d[0] == 0xFE) answer({}); return;
            }
        }
        void switches() { size_t i = (size_t)(4 + 2 * number); answer({ m.inputs[i], m.inputs[i + 1] }); }
        void write_all(const uint8_t *d, const uint8_t *end) {
            for (int group = -1; group < groups && d + 2 <= end; group++) {             // -1: the digits
                uint8_t columns = *d++, rows = *d++;
                for (int column = 0; column < 8 && d < end; column++) if (columns & 0x80 >> column) {
                    uint8_t low = *d++, high = low; if (rows & 0x80 >> column && d < end) high = *d++;
                    for (int bit = 0; bit < 8; bit++) {
                        uint8_t v = (uint8_t)((low >> bit & 1) | (high >> bit & 1) << 1);
                        if (group < 0) { uint32_t &g = digit[(size_t)bit]; g = v ? g | 1u << column : g & ~(1u << column); } else { uint8_t &s = state[(size_t)(group * 64 + bit * 8 + column)]; if (v && !s) new_lamp = true; s = v; }
                    }
                }
            }
            show_digits();
        }
        void show_digits() { for (size_t i = 0; i < 8; i++) { size_t n = (size_t)(8 + place * 8) + i; m.out.digit[n] = digit[i]; m.out.digit_light[n] = 255; } }
        void show_letters() { if (place + 1 < (int)m.out.letters.size()) m.out.letters[(size_t)place + 1] = letters.shown; }
        void tick() override {
            for (size_t i = 0; i < (size_t)groups * 64; i++) { int part = std::min(255, on[i & 7] * 255 / std::max(1, (int)period + 0xDB)); const int level[4] = { 0, part, 255 - part, 255 }; if ((size_t)base + i < m.out.lamp.size() && (size_t)base + i < 0x220) m.out.lamp[(size_t)base + i] = (uint8_t)level[state[i]]; }
        }
        int place, groups = 2, base = 0x40, test = 0; bool new_lamp = false; uint8_t period = 0x1F; std::array<uint8_t, 8> on{}; std::array<uint8_t, 192> state{}; std::array<uint32_t, 8> digit{}; LetterDisplay letters;
    };

    // Five reels, each with a small program of steps and pauses that the main program sends in pieces.
    struct ReelCard final : Card {
        struct Motor { int wait = 0, at = NONE, position = 0, order = 0; uint8_t coils = 0, last = 0, turns = 0; bool again = false, moved = false, tab = false, backwards = false; std::array<uint8_t, 24> steps{}; std::array<uint8_t, 3> lamp{}; };
        static constexpr int NONE = 0xFF, LENGTH = 18;
        ReelCard(Mpu5 &mm, int n) : Card(mm, n) { on.fill(0x1F); }
        void reset() override { Card::reset(); away = seen = 0; for (Motor &r : motor) r = {}; }
        void step(Motor &r) {
            uint8_t by = (uint8_t)((r.order & 7) - 2); r.position += by; if (by > 0x7F) r.turns--; if (r.position > 0xFF) r.turns++; r.position &= 0xFF;
            static constexpr uint8_t phases[8] = { 9, 1, 3, 2, 6, 4, 0xC, 8 }; r.coils = phases[r.position & 7]; if (r.coils != r.last) { r.moved = true; r.last = r.coils; }
        }
        void tick() override {
            for (int i = 0; i < 5; i++) {
                Motor &r = motor[(size_t)i]; r.moved = false;
                if (r.tab) { int p = r.position & 7; if (!r.backwards) { if (!p) { r.position = 0; r.turns = 0; } } else if (p < 5) { if (p < 4) { r.position = p; r.turns = 0; } } else { r.position |= 0xF8; r.turns = 0xFF; } }
                if (r.at != NONE && --r.wait < 1) {
                    int k = r.at;
                    for (int guard = 0; guard < 64; guard++) {
                        if (k >= LENGTH) { r.at = NONE; break; }
                        uint8_t b = r.steps[(size_t)k];
                        if (!(b & 0x80)) { if (r.again) step(r); r.again = true; if (b & 0x40) { r.wait = r.steps[(size_t)k + 1] + (b & 0x3F) * 0x100; k += 2; } else { r.wait = b; k++; } r.at = k; break; }
                        int what = b & 7;
                        if (what == 5) { static constexpr uint8_t phases[8] = { 9, 1, 3, 2, 6, 4, 0xC, 8 }; r.order = b; r.coils = phases[r.steps[(size_t)k + 1] & 7]; k += 2; }
                        else if (what == 6) { int left = r.steps[(size_t)k + 1] << 8 | r.steps[(size_t)k + 2]; if (!left) k += 3; else { left--; r.steps[(size_t)k + 1] = (uint8_t)(left >> 8); r.steps[(size_t)k + 2] = (uint8_t)left; k = std::max(0, k + 1 - ((b >> 3 & 15) + 1)); } }
                        else if (what == 7) { r.order = b; r.at = NONE; break; }
                        else { r.again = false; r.order = b; step(r); k++; }
                    }
                }
                if (r.moved) {
                    size_t n = (size_t)(number * 5 + i); if (m.reel[n].drive(r.coils)) m.out.reel[n] = m.reel[n].shown();
                    uint8_t bit = (uint8_t)(1 << i); r.tab = m.reel[n].present() && m.reel[n].tab() != m.game.reel[n].inverted; if (r.tab) { away &= ~bit; seen |= bit; } else away |= bit;
                }
            }
        }
        void command(int c, const uint8_t *d, int length) override {
            Motor &r = motor[length > 0 && c != 15 ? std::min<size_t>(d[0], 4) : length > 1 ? std::min<size_t>(d[1], 4) : 0];
            switch (c) {
            case 5: {
                int free = std::min(r.at, NONE); int start = r.at;
                for (int k = start; k < LENGTH; k++) { uint8_t b = r.steps[(size_t)k]; if (!(b & 0x80)) { if (b & 0x40) k++; continue; } int what = b & 7; if (what == 7) break; if (what == 6) { k -= b >> 3 & 15; free = std::min(free, std::max(k, 0)); break; } if (what == 5) k++; }
                int n = std::min({ length - 1, free, LENGTH }); if (start != NONE && n > 0) { std::memmove(&r.steps[(size_t)(free - n)], &r.steps[(size_t)free], (size_t)std::max(0, LENGTH - free)); std::memcpy(&r.steps[(size_t)(LENGTH - n)], d + 1, (size_t)n); r.at -= n; }
                answer({ (uint8_t)free }); return; }
            case 6: answer({}); return;
            case 7: answer({ away, seen }); return;
            case 8: answer_shortened(r, d, length); return;
            case 9: if (r.at != NONE) { answer({}); refused = true; return; } { int n = std::clamp(length - 1, 0, LENGTH); std::memcpy(&r.steps[(size_t)(LENGTH - n)], d + 1, (size_t)n); r.at = LENGTH - n; r.again = false; seen &= ~(1 << d[0]); answer({}); } return;
            case 10: if (r.turns != (r.position < 0x7F ? 0 : 0xFF)) answer({ (uint8_t)r.at, r.turns, (uint8_t)r.position }); else answer({ (uint8_t)r.at, (uint8_t)r.position }); return;
            case 11: for (int k = 0; k < 3 && 2 * k + 1 < length; k++) for (int i = 0; i < 5; i++) { uint8_t v = (uint8_t)((d[2 * k] >> (i + 3) & 1) | (d[2 * k + 1] >> (i + 3) & 1) << 1), &old = motor[(size_t)i].lamp[(size_t)k]; if (v && v != old) new_lamp = true; old = v; } show(); answer({}); return;
            case 12: test = length ? d[0] + 1 : 1; answer({}); return;
            case 13: { bool lit = new_lamp && !test && !m.setting(NO_LAMP_CHECK); new_lamp = false; test = 0; answer({ (uint8_t)(lit ? 0x20 : 0) }); return; }
            case 14: if (length == 1 || length == 2) on.fill(d[0]); else if (length >= 3) std::copy_n(d, 3, on.begin()); show(); answer({}); return;
            case 15: switch (length ? d[0] : 0) {
                case 0xFC: if (length > 4) r.backwards = d[4] & 2; answer({}); return;
                case 0x12: answer({ 1, (uint8_t)(m.setting(REEL_CARD_ANSWERS) >> (number ? 1 : 0) & 1), 3 }); return;
                case 0xFA: { int a = number ? REEL_MOTORS_2 : REEL_MOTORS, b = number ? REEL_SENSORS_2 : REEL_SENSORS; answer({ (uint8_t)m.setting(a, 0, 1), (uint8_t)m.setting(b, 0, 1), (uint8_t)(~m.setting(a) & 0xFA), (uint8_t)(~m.setting(b) & 0xF8) }); return; }     // the links that say what kinds of reel are there
                case 0xFB: if (r.at != NONE) { answer({}); refused = true; } else { if (length > 3) { r.turns = d[2]; r.position = d[3]; } answer({}); } return;
                case 0xFD: answer({ 0, 0x12 }); return;
                case 0xFE: answer({}); return;
                } return;
            }
        }
        // Fewer turns, so that the reel stops where the program wants it now. Tells by how many steps.
        void answer_shortened(Motor &r, const uint8_t *d, int length) {
            int gone = 0, k = r.at;
            if (k != NONE) {
                while (k < LENGTH) { uint8_t b = r.steps[(size_t)k]; if (!(b & 0x80)) { if (b & 0x40) k++; } else { if ((b & 7) > 5) break; if ((b & 7) == 5) k++; } k++; }
                if (k < LENGTH && (r.steps[(size_t)k] & 7) != 7 && length > 2) {
                    int left = r.steps[(size_t)k + 1] << 8 | r.steps[(size_t)k + 2], turn = d[1] << 8 | d[2]; if (turn) while (turn * 2 < left) { left -= turn; gone += turn; }
                    for (int i = 3; i + 1 < length; i += 2) if (int by = d[i] << 8 | d[i + 1]; by < left) { left -= by; gone += by; break; }
                    r.steps[(size_t)k + 1] = (uint8_t)(left >> 8); r.steps[(size_t)k + 2] = (uint8_t)left;
                }
            }
            answer({ (uint8_t)(gone >> 8), (uint8_t)gone });
        }
        void show() { for (size_t k = 0; k < 3; k++) for (size_t i = 0; i < 5; i++) { int part = std::min(255, on[k] * 255 / 0xFA); const int level[4] = { 0, part, 255 - part, 255 }; m.out.lamp[480 + (size_t)number * 24 + k * 8 + i] = (uint8_t)level[motor[i].lamp[k]]; } }
        std::array<Motor, 5> motor; uint8_t away = 0, seen = 0; int test = 0; bool new_lamp = false; std::array<uint8_t, 3> on{};
    };

    const Game &game; std::vector<uint8_t> rom, ram;
    struct Reader { const Game *g; int operator()(int tag, uint32_t missing = 0, int place = 0) const { return (int)g->setting(tag, missing, place); } } setting;
    Duart68681 duart{}; SecurityChip security; SecMeter sec; Samples samples; CcTalk coins; DataPort port; LetterDisplay display; LampRow lamp_row; std::array<Reel, 10> reel; std::array<Hopper, 2> hopper; std::vector<std::unique_ptr<LampCard>> lamp_cards; std::vector<std::unique_ptr<ReelCard>> reel_cards;
    struct { bool escaped = false; std::vector<uint8_t> bytes; uint16_t crc = 0; int left = 0, head = 3, length = 0; } frame;
    int hopper_kind = 0, sec_present = 0, select = 0, ticks = 0, slow = 0, idle_ticks = 0, hopper_ticks = 0, coin_ticks = 0, sound_ready = 0, skip = 0; double heard = 0; uint32_t code_place = 0; uint16_t crc = 0;
    uint8_t select_register = 0xFF, lamp_data = 0, digit_data = 0, meters = 0, sound_status = 0x99, sound_command = 0, low_nibble = 0; bool new_lamp = false; std::array<uint8_t, 8> lamps_seen{};
};
}
std::unique_ptr<Machine> make_mpu5(const Game &game) { return std::make_unique<Mpu5>(game); }
