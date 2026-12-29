#include "chips.h"
#include <algorithm>
#include <cmath>
void Ay8910::write(uint8_t v) {
    static constexpr uint8_t used[17] = { 0xFF, 15, 0xFF, 15, 0xFF, 15, 31, 0xFF, 31, 31, 31, 0xFF, 0xFF, 15, 0xFF, 0xFF, 0 };
    reg[chosen] = v & used[chosen];
    if (chosen == 13) { envelope_counter = envelope_step = 0; holding = false; attack = v & 4 ? 15 : 0; }
}
void Ay8910::step() {
    for (int i = 0; i < 3; i++) { int period = std::max(1, reg[i * 2] | reg[i * 2 + 1] << 8); if (++counter[i] >= period) { counter[i] = 0; high[i] = !high[i]; } }
    half = !half; if (half) return;
    if (++noise_counter >= std::max<int>(1, reg[6])) { noise_counter = 0; noise = noise >> 1 | ((noise ^ noise >> 3) & 1) << 16; }
    if (++envelope_counter >= std::max(1, reg[11] | reg[12] << 8)) {
        envelope_counter = 0; if (holding) return;
        if (++envelope_step == 16) {
            uint8_t shape = reg[13]; envelope_step = 0;
            if (!(shape & 8)) { holding = true; attack = 0; envelope_step = 15; }                                  // falls silent
            else if (shape & 1) { if (shape & 2) attack ^= 15; holding = true; envelope_step = 15; }
            else if (shape & 2) attack ^= 15;
        }
    }
}
float Ay8910::level() const {
    static const auto volume = [] { std::array<float, 16> v{}; for (int i = 1; i < 16; i++) v[i] = (float)std::pow(2, (i - 15) / 2.0); return v; }();
    float sum = 0;
    for (int i = 0; i < 3; i++) {
        bool tone = high[i] || reg[7] >> i & 1, hiss = noise & 1 || reg[7] >> (i + 3) & 1; if (!tone || !hiss) continue;
        sum += volume[reg[8 + i] & 16 ? (15 - envelope_step) ^ attack : reg[8 + i] & 15];
    }
    return sum / 3;
}
float Ay8910::next(double seconds) {
    left += seconds; float sum = 0; int n = 0; while (left >= step_time) { left -= step_time; step(); sum += level(); n++; }
    return n ? sum / (float)n : level();
}

// Registers in pairs: period and silence. The last period is the kind of noise.
void Sn76489::write(uint8_t v) {
    if (v & 0x80) { chosen = v >> 4 & 7; reg[chosen] = (reg[chosen] & 0x3F0) | (v & 15); }
    else if (chosen & 1 || chosen == 6) reg[chosen] = v & 15; else reg[chosen] = (reg[chosen] & 15) | (v & 0x3F) << 4;
    if (chosen == 6) noise = 0x4000;
}
void Sn76489::shift() { const uint32_t in = (noise & 1) ^ (reg[6] & 4 ? noise >> 1 & 1 : 0); noise = noise >> 1 | in << 14; }
void Sn76489::step() {
    for (size_t i = 0; i < 3; i++) if (--counter[i] <= 0) { counter[i] = reg[i * 2] ? reg[i * 2] : 0x400; high[i] = !high[i]; if (i == 2 && high[2] && (reg[6] & 3) == 3) shift(); }
    if ((reg[6] & 3) != 3 && --counter[3] <= 0) { counter[3] = 16 << (reg[6] & 3); high[3] = !high[3]; if (high[3]) shift(); }
}
float Sn76489::level() const {
    static const auto volume = [] { std::array<float, 16> v{}; for (int i = 0; i < 15; i++) v[i] = (float)std::pow(10, -i / 10.0); return v; }();      // 2 dB for each step
    float sum = noise & 1 ? volume[reg[7] & 15] : 0; for (size_t i = 0; i < 3; i++) if (high[i]) sum += volume[reg[i * 2 + 1] & 15]; return sum / 4;
}
float Sn76489::next(double seconds) {
    left += seconds; float sum = 0; int n = 0; while (left >= step_time) { left -= step_time; step(); sum += level(); n++; }
    return n ? sum / (float)n : level();
}

// A number, then which voices play it and how loud. Or which voices stop.
void Oki6295::write(uint8_t v) {
    if (command < 0) { if (v & 0x80) command = v & 0x7F; else for (size_t i = 0; i < 4; i++) if (v >> (3 + i) & 1) voice[i].playing = false; return; }
    const size_t at = (size_t)command * 8; command = -1; if (at + 6 > rom.size()) return;
    const uint32_t start = (rom[at] << 16u | rom[at + 1] << 8u | rom[at + 2]) & 0x3FFFFu, end = (rom[at + 3] << 16u | rom[at + 4] << 8u | rom[at + 5]) & 0x3FFFFu;
    static constexpr int loudness[16] = { 32, 22, 16, 11, 8, 6, 4, 3, 2 };
    for (size_t i = 0; i < 4; i++) if (v >> (4 + i) & 1 && !voice[i].playing && start < end) voice[i] = { true, start * 2, end * 2 + 1, -2, 0, loudness[v & 15] };
}
float Oki6295::next(double seconds) {
    static constexpr int8_t change[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
    for (left += seconds * rate; left >= 1; left -= 1) {
        int sum = 0;
        for (Voice &v : voice) {
            if (!v.playing) continue; const size_t place = v.at / 2; const int n = (place < rom.size() ? rom[place] : 0) >> (v.at & 1 ? 0 : 4) & 15, size = (int)(16 * std::pow(1.1, v.step));
            const int d = (n & 4 ? size : 0) + (n & 2 ? size / 2 : 0) + (n & 1 ? size / 4 : 0) + size / 8; v.signal = std::clamp(v.signal + (n & 8 ? -d : d), -2048, 2047); v.step = std::clamp(v.step + change[n & 7], 0, 48);
            sum += v.signal * v.volume; if (v.at++ == v.end) v.playing = false;
        }
        shown = (float)sum / (2048 * 64);
    }
    return shown;
}

// The rules of the 6376 follow MAME's okim6376.cpp, copyright Mirko Buffoni and James Wallace, BSD-3-Clause. See third_party/mame.
static constexpr int volumes[3] = { 16, 8, 4 };
void Oki6376::reset() { for (Voice &v : voice) v.playing = v.waiting = false; }
void Oki6376::play(int n) {
    Voice &v = voice[n]; if (v.command == -1) return;
    if (!v.command) { for (Voice &x : voice) x.playing = false; return; }
    uint32_t at = (uint32_t)v.command * 4, start = (uint32_t)(byte(at) << 16 | byte(at + 1) << 8 | byte(at + 2)) & 0x1FFFFF;
    if (!start) { v.playing = false; return; }
    if (v.playing) { if (n || ready()) v.waiting = true; return; }
    v.playing = true; v.start = start; v.at = 0; v.count = 0; v.signal = -2; v.step = 0; if (!n) v.volume = volumes[0];
}
int Oki6376::sample(int n) {
    static constexpr int8_t change[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; Voice &v = voice[n];
    if (!v.playing) { if (v.waiting) { v.waiting = false; play(n); } if (!v.playing) return 0; }
    if (!v.count) { v.count = (byte(v.start + v.at / 2) & 0x7F) * 2; if (!v.count) { v.playing = false; return 0; } v.at += 2; }
    int nibble = byte(v.start + v.at / 2) >> (v.at & 1 ? 0 : 4) & 15, size = (int)(16 * std::pow(1.1, v.step)); v.at++; v.count--;
    int d = (nibble & 4 ? size : 0) + (nibble & 2 ? size / 2 : 0) + (nibble & 1 ? size / 4 : 0) + size / 8;
    v.signal = std::clamp(v.signal + (nibble & 8 ? -d : d), -2048, 2047); v.step = std::clamp(v.step + change[nibble & 7], 0, 48);
    return v.signal * v.volume;
}
float Oki6376::next(double seconds) {
    left += seconds * rate;
    while (left >= 1) { left -= 1; if (next_wait) next_wait--; shown = (float)(sample(0) + sample(1)) / 65536; }
    return shown;
}
void Oki6376::channel_line(bool level) {
    if (level == second) return;
    second = level;
    if (!level) { pulses = 0; channel = 1; if (voice[0].playing && st) { voice[1].command = voice[0].command; voice[1].volume = volumes[1]; } }     // an echo of the first channel
    else { voice[1].waiting = false; play(1); channel = 0; }
}
void Oki6376::start_line(bool level) {
    if (level == st) return;
    st = level;
    if (!level) { if (channel == 1) { pulses = std::min(pulses + 1, 3); voice[1].volume = volumes[pulses - 1]; } return; }
    voice[channel].command = command_latch;
    if (!channel && ready()) { voice[0].waiting = false; play(0); next_wait = 6; }
}

// The steps and the format of the samples follow MAME's upd7759.cpp, copyright Juergen Buchmueller, Mike Balfour, Howie Cohen, Olivier Galibert and Aaron Giles, BSD-3-Clause.
void Upd7759::play(uint8_t number) {
    at = 0; if (number > byte()) return;
    at = number * 2u + 5; uint32_t high = byte(); at = (high << 8 | byte()) * 2 + 1; state = HEADER; any = false; repeats = 0; adapt = level = 0; left = -400 / 640000.0;
}
void Upd7759::nibble(int n) {
    static constexpr uint8_t steps[16][8] = { { 0, 0, 1, 2, 3, 5, 7, 10 }, { 0, 1, 2, 3, 4, 6, 8, 13 }, { 0, 1, 2, 4, 5, 7, 10, 15 }, { 0, 1, 3, 4, 6, 9, 13, 19 }, { 0, 2, 3, 5, 8, 11, 15, 23 }, { 0, 2, 4, 7, 10, 14, 19, 29 }, { 0, 3, 5, 8, 12, 16, 22, 33 }, { 1, 4, 7, 10, 15, 20, 29, 43 }, { 1, 4, 8, 13, 18, 25, 35, 53 }, { 1, 6, 10, 16, 22, 31, 43, 64 }, { 2, 7, 12, 19, 27, 37, 51, 76 }, { 2, 9, 16, 24, 34, 46, 64, 96 }, { 3, 11, 19, 29, 41, 57, 79, 117 }, { 4, 13, 24, 36, 50, 69, 96, 143 }, { 4, 16, 29, 44, 62, 85, 118, 175 }, { 6, 20, 36, 54, 76, 104, 144, 214 } };
    static constexpr int8_t change[8] = { -1, -1, 0, 0, 1, 2, 2, 3 }; int d = steps[adapt][n & 7]; level += n & 8 ? -d : d; adapt = std::clamp(adapt + change[n & 7], 0, 15);
}
void Upd7759::step() {                                                                  // the time until the next step is taken from 'left'
    int clocks = 36;
    switch (state) {
    case IDLE: return;
    case HEADER: {
        if (repeats) { repeats--; at = again; }
        uint8_t h = byte(); rate = (h & 63) + 1;
        switch (h >> 6) {
        case 0: clocks = 1024 * rate; level = adapt = 0; if (!h && any) state = IDLE; break;
        case 1: count = 256; state = FIRST; break;
        case 2: state = COUNT; break;
        case 3: repeats = (h & 7) + 1; again = at; break;
        }
        any |= h != 0; if (at > rom.size()) state = IDLE;
        break; }
    case COUNT: count = byte() + 1; state = FIRST; break;
    case FIRST: data = byte(); nibble(data >> 4); clocks = rate * 4; state = --count ? SECOND : HEADER; break;
    case SECOND: nibble(data & 15); clocks = rate * 4; state = --count ? FIRST : HEADER; break;
    }
    left -= clocks / 640000.0;
}
float Upd7759::next(double seconds) { if (state == IDLE) { left = 0; return 0; } left += seconds; while (left > 0 && state != IDLE) step(); return (float)std::clamp(level, -256, 255) / 256; }

/* YMZ280B */
void Ymz280b::begin(Voice &v) { v.at = v.place[0] * 2; v.signal = v.saved_signal = v.before = v.now = 0; v.step = v.saved_step = 0x7F; v.part = 1; v.playing = true; }
void Ymz280b::write(uint8_t d) {
    const uint8_t r = chosen;
    if (r < 0x80) {
        Voice &v = voice[r >> 2 & 7]; const int shift = 24 - 8 * (r >> 5 & 3);
        if (r >= 0x20) { uint32_t &p = v.place[r & 3]; p = (p & ~(0xFFu << shift)) | (uint32_t)d << shift; return; }      // 20 is the upper byte, then 40 and 60
        switch (r & 3) {
        case 0: v.note = (v.note & 0x100) | d; return;
        case 1: v.note = (v.note & 0xFF) | (d & 1) << 8; v.loop = d & 0x10; v.mode = d >> 5 & 3; if (bool on = d & 0x80; on != v.key) { v.key = on; if (!on) v.playing = false; else if (enabled) begin(v); } return;
        case 2: v.level = d; return;
        } return;
    }
    switch (r) {
    case 0x84: read_at = (read_at & 0xFFFF) | (uint32_t)d << 16; return; case 0x85: read_at = (read_at & 0xFF00FF) | (uint32_t)d << 8; return; case 0x86: read_at = (read_at & 0xFFFF00) | d; return;
    case 0xFE: reports = d; return;
    case 0xFF: { bool on = d & 0x80; wants_interrupt = d & 0x10; if (on && !enabled) { for (Voice &v : voice) if (v.key) begin(v); } else if (!on) for (Voice &v : voice) v.playing = false; enabled = on; return; }
    }
}
bool Ymz280b::sample(Voice &v) {
    const uint32_t a = v.at / 2; v.before = v.now;
    if (v.mode == 1) {
        static constexpr int scale[8] = { 0xE6, 0xE6, 0xE6, 0xE6, 0x133, 0x199, 0x200, 0x266 }; if (v.at == v.place[1] * 2) { v.saved_signal = v.signal; v.saved_step = v.step; }
        int n = byte(a) >> (v.at & 1 ? 0 : 4) & 15, change = (2 * (n & 7) + 1) * v.step / 8; v.signal = std::clamp(v.signal + (n & 8 ? -change : change), -32768, 32767); v.step = std::clamp(v.step * scale[n & 7] >> 8, 0x7F, 0x6000); v.now = v.signal; v.at++;
    } else if (v.mode == 2) { v.now = (int8_t)byte(a) * 256; v.at += 2; }
    else if (v.mode == 3) { v.now = (int16_t)(byte(a) << 8 | byte(a + 1)); v.at += 4; } else return false;
    if (v.loop && v.at >= v.place[2] * 2) { v.at = v.place[1] * 2; v.signal = v.saved_signal; v.step = v.saved_step; }
    return v.at < v.place[3] * 2;
}
float Ymz280b::next(double seconds) {
    double sum = 0;
    for (size_t i = 0; i < 8; i++) if (Voice &v = voice[i]; v.playing) {
        int note = v.mode == 1 ? v.note & 0xFF : v.note; v.part += 44100. * (note + 1) / 256 * seconds;
        while (v.part >= 1) { v.part -= 1; if (!sample(v)) { v.playing = false; ended |= (uint8_t)(1 << i); break; } }
        sum += (v.before + (v.now - v.before) * v.part) * v.level / 255 / 32768;
    }
    return (float)sum;
}
