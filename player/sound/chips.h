// Sound chips. Each gives the level at a moment when asked, and is told how much time passes.
#pragma once
#include <memory>
#include <array>
#include <cstdint>
#include <span>
// General Instrument AY-3-8910 and 8913: three tones, noise, and an envelope.
class Ay8910 {
public:
    explicit Ay8910(double clock) : step_time(8 / clock) {}
    void select(uint8_t r) { chosen = r & 15; if (r > 15) chosen = 16; }
    void write(uint8_t value); uint8_t read() const { return chosen < 16 ? reg[chosen] : 0xFF; }
    float next(double seconds);                                                         // average level over this time, 0 to 1
    void reset() { reg = {}; reg[7] = 0xFF; }
private:
    void step(); float level() const;
    double step_time, left = 0; std::array<uint8_t, 17> reg{ 0, 0, 0, 0, 0, 0, 0, 0xFF }; uint8_t chosen = 0;
    std::array<int, 3> counter{}; std::array<bool, 3> high{}; int noise_counter = 0, envelope_counter = 0, envelope_step = 0; bool half = false, holding = false; uint8_t attack = 0; uint32_t noise = 1;
};
// Texas Instruments SN76489: three tones and noise.
class Sn76489 {
public:
    explicit Sn76489(double clock) : step_time(16 / clock) {}
    void write(uint8_t value); float next(double seconds); void reset() { *this = Sn76489(16 / step_time); }      // 0 to 1
private:
    void step(); void shift(); float level() const;
    double step_time, left = 0; std::array<int, 8> reg{ 0, 15, 0, 15, 0, 15, 0, 15 }; int chosen = 0; std::array<int, 4> counter{}; std::array<bool, 4> high{}; uint32_t noise = 0x4000;
};
// Philips SAA1099: six tones, two noises and two envelopes, each side with its own level. We mix both sides.
class Saa1099 {
public:
    void reset() { *this = Saa1099(); } void select(uint8_t r); void write(uint8_t v);
    float next(double seconds);                                                         // -1 to 1
private:
    struct Voice { int left = 0, right = 0, pitch = 0, octave = 0, envelope_left = 16, envelope_right = 16; bool tone = false, noise = false, high = false; double wait = 0; };
    struct Envelope { bool on = false, mirrored = false, coarse = false, outside = false; int shape = 0, step = 0; }; struct Noise { int rate = 0; double wait = 0; uint32_t bits = 0xFFFFFFFF; };
    static double speed(const Voice &v) { return (double)(31250 << v.octave) / (511 - v.pitch); }        // changes per second
    void envelope(size_t n); std::array<Voice, 6> voice{}; std::array<Envelope, 2> envelopes{}; std::array<Noise, 2> noises{}; uint8_t chosen = 0; bool on = false;
};
// OKI MSM6376: plays numbered samples from a ROM, on two channels.
class Oki6376 {
public:
    std::span<const uint8_t> rom;
    void set_rate(double samples_per_second) { rate = samples_per_second; }
    void reset(); void latch(uint8_t v) { command_latch = v & 0x7F; }
    void start_line(bool level); void channel_line(bool level);                         // ST and 2CH
    bool ready() const { return !next_wait; }                                           // NAR: a new number is allowed
    void say(int n, uint8_t number) { voice[(size_t)n].command = number & 0x7F; voice[(size_t)n].volume = 16; voice[(size_t)n].waiting = false; play(n); }      // for a board that starts samples in its own way
    bool playing(int n) const { return voice[(size_t)n].playing; }
    bool idle() const { return !voice[0].playing && !voice[1].playing; }                // BUSY
    float next(double seconds);                                                         // -1 to 1
private:
    struct Voice { bool playing = false; int command = -1; bool waiting = false; uint32_t start = 0, at = 0; int count = 0, signal = -2, step = 0, volume = 0; };
    void play(int channel); int sample(int channel); uint8_t byte(uint32_t at) const { return at < rom.size() ? rom[at] : 0; }
    std::array<Voice, 2> voice; double rate = 16000, left = 0; float shown = 0; uint8_t command_latch = 0; int channel = 0, pulses = 0, next_wait = 0; bool st = true, second = true;
};
// OKI MSM6295: plays numbered samples from a ROM, on four voices.
class Oki6295 {
public:
    std::span<const uint8_t> rom; void set_rate(double samples_per_second) { rate = samples_per_second; } void reset() { voice = {}; command = -1; }
    void write(uint8_t v); uint8_t playing() const { uint8_t v = 0; for (size_t i = 0; i < 4; i++) v |= (uint8_t)(voice[i].playing << i); return v; }
    float next(double seconds);                                                         // -1 to 1
private:
    struct Voice { bool playing = false; uint32_t at = 0, end = 0; int signal = -2, step = 0, volume = 0; };
    std::array<Voice, 4> voice; int command = -1; double rate = 7575, left = 0; float shown = 0;
};
// NEC uPD7759: one voice, with samples from a ROM.
class Upd7759 {
public:
    std::span<const uint8_t> rom;
    void play(uint8_t number); void stop() { state = IDLE; level = 0; }
    bool idle() const { return state == IDLE; }
    float next(double seconds);                                                         // -1 to 1
private:
    enum State { IDLE, HEADER, COUNT, FIRST, SECOND } state = IDLE;
    void step(); void nibble(int n); uint8_t byte() { uint8_t v = at < rom.size() ? rom[at] : 0; at++; return v; }
    uint32_t at = 0, again = 0; int repeats = 0, count = 0, rate = 1, adapt = 0, level = 0; bool any = false; uint8_t data = 0; double left = 0;
};
// Yamaha YM2413, music with instruments. See third_party/ymfm.
class Ym2413 {
public:
    Ym2413(); ~Ym2413();
    void reset(); void select(uint8_t number); void write(uint8_t value);
    float next(double seconds);                                                         // -1 to 1
private:
    struct Chip; std::unique_ptr<Chip> chip; double left = 0; float last = 0;
};
// Yamaha YMZ280B: eight voices with samples from a ROM.
class Ymz280b {
public:
    std::span<const uint8_t> rom;
    void reset() { *this = Ymz280b{ rom }; } void select(uint8_t r) { chosen = r; } void write(uint8_t v);
    uint8_t status() { uint8_t v = ended; ended = 0; return v; } uint8_t read() { return byte(read_at++ & 0xFFFFFF); }
    bool interrupt() const { return wants_interrupt && ended & reports; }                // while a voice that the program waits for has ended
    float next(double seconds);                                                         // -1 to 1
    Ymz280b() = default; explicit Ymz280b(std::span<const uint8_t> r) : rom(r) {}
private:
    struct Voice { bool key = false, loop = false, playing = false; int mode = 0, note = 0, level = 0, signal = 0, step = 0x7F, saved_signal = 0, saved_step = 0x7F, before = 0, now = 0; std::array<uint32_t, 4> place{}; uint32_t at = 0; double part = 0; };      // place: start, loop start, loop end, end. at: in halves of a byte
    uint8_t byte(uint32_t a) const { return a < rom.size() ? rom[a] : 0; } bool sample(Voice &v); static void begin(Voice &v);
    std::array<Voice, 8> voice{}; uint8_t chosen = 0, ended = 0, reports = 0; bool enabled = false, wants_interrupt = false; uint32_t read_at = 0;
};
