#include "machine.h"
#include <algorithm>
void Machine::coin_line(bool on) {
    if (coin_code & 0x100) press((int)(coin_code & 0x7F), on); else if (int row = coin_times().row; row >= 0) { uint8_t v = (uint8_t)coin_code; if (on) inputs[(size_t)row] |= v; else inputs[(size_t)row] &= ~v; }
}
bool Machine::coin(uint32_t code) {
    if (code >= USUAL_COIN) code = coin_lines((uint8_t)code);
    if (code >= READER_NOTE) return reader_note((int)(code & 0xFF));
    if (code >= SERIAL_COIN) return serial_coin(code >= SERIAL_NOTE, (int)(code & 0xFF));
    if (coin_left || !code) return false;
    CoinTimes t = coin_times(); coin_code = code; coin_waits = t.after; coin_left = t.on + t.after - (code & 0x100 ? 30 : 0); coin_line(true); return true;
}
void Machine::play(int microseconds) {
    while (microseconds > 0) {
        if (!coin_left) { run(microseconds); return; }
        int part = microseconds < 1000 ? microseconds : 1000; run(part); microseconds -= part; coin_left--;
        if (coin_code && coin_left == coin_waits) coin_line(false);
        if (!coin_left && coin_code) { uint32_t next = coin_code >> 12; coin_code = 0; if (next) coin(next); else { coin_left = coin_times().pause; coin_waits = -1; } }
    }
}
uint32_t Game::setting(int tag, uint32_t missing, int place) const { size_t n = (size_t)place * 4; auto i = layout.machine.find(tag); if (i == layout.machine.end() || i->second.size() < n + 4) return missing; const uint8_t *b = &i->second[n]; return b[0] | b[1] << 8 | b[2] << 16 | (uint32_t)b[3] << 24; }

// Barcrest's reels: 1, 3, 2, 6, 4, C, 8, 9 turns one way. Two coils opposite each other pull equally hard, so nothing happens.
void Reel::setup_usual(const ReelSetup &s, int first) {
    static constexpr uint8_t tabs[12][2] = { { 6, 8 }, { 4, 6 }, { 1, 4 }, { 0, 4 }, { 6, 10 }, { 0, 2 }, { 0x76, 2 }, { 2, 4 }, { 2, 14 }, { 4, 8 }, { 0, 7 }, { 0, 2 } };
    const auto &t = tabs[s.tab >= 0 && s.tab < 12 ? s.tab : 0]; setup(s, t[0], t[1], first);
}
bool Reel::drive(uint8_t coils) {
    static constexpr int8_t order[16] = { -1, 0, 2, 1, 4, -1, 3, -1, 6, 7, -1, -1, 5, -1, -1, -1 };
    if (!setting.present || !(coils &= 15) || coils == coils_now) return false;
    coils_now = coils; if (order[coils] < 0) return false;
    int step = ((order[coils] - phase + 12) & 7) - 4; if (step == -4 || !step) return false;
    position = (position + step + setting.steps) % setting.steps; phase = position & 7; return true;
}
bool Reel::drive_bfm(uint8_t coils) {
    coils &= 15; if (!setting.flip) return drive((uint8_t)((coils & 9) | (coils & 2) << 1 | (coils & 4) >> 1));
    if (!setting.present || coils == coils_now) return false;                           // a flip reel turns one card when the current changes direction
    coils_now = coils; if ((coils != 6 && coils != 9) || !((coils ^ position) & 1)) return false;
    position = (position + 1) % setting.steps; return true;
}
bool Reel::tab() const {
    if (setting.flip) return !position;
    bool in = start < end ? position > start && position < end : start != end && (position > start || position < end);
    return in != setting.inverted;
}

void LampRow::finish(uint64_t now, uint8_t *lamps) {
    if (row < 0) return;
    uint64_t whole = now - begin; if (!whole) return;
    for (int i = 0; i < 8; i++) {
        uint64_t t = on[i] + (value >> i & 1 ? now - since : 0); uint8_t level = (uint8_t)std::min<uint64_t>(255, t * 255 / whole), &old = before[row & 15][i];
        lamps[row * 8 + i] = (uint8_t)((level + old + 1) / 2); old = level;             // of the last two turns, because some programs use every other turn to dim a lamp
    }
}
void LampRow::select(int to, uint64_t now, uint8_t *lamps) {
    if (to == row) return;
    finish(now, lamps); row = to; value = 0; begin = since = now; on = {};
}
void LampRow::write(int to, uint8_t v, uint64_t now, uint8_t *lamps) {
    select(to, now, lamps);
    for (int i = 0; i < 8; i++) if (value >> i & 1) on[i] += now - since;
    value = v; since = now;
}
void DigitRow::select(int to, uint64_t now, uint32_t *digits, uint8_t *light) {
    if (to == row) return;
    if (value && now - since > longest) { longest = now - since; best = value; }
    if (row >= 0 && now > begin) { digits[row] = best; light[row] = best ? (uint8_t)std::min<uint64_t>(255, 64 + longest * 255 / (now - begin)) : 0; }
    row = to; value = best = 0; longest = 0; begin = since = now;
}
void DigitRow::write(int to, uint8_t v, uint64_t now, uint32_t *digits, uint8_t *light) {
    select(to, now, digits, light);
    if (value && now - since > longest) { longest = now - since; best = value; }
    if (v != value) since = now;
    value = v;
}

void LetterDisplay::reset_line(bool high) { if (!high && running) { at = 15; digits = 16; bits = count = 0; shown.brightness = 0; } running = high; }
void LetterDisplay::clock(bool now, bool data) {
    if (level && !now && running) { shift = (uint8_t)(shift << 1 | data); if (++count == 8) { count = 0; byte(shift); } }
    level = now;
}
void LetterDisplay::byte(uint8_t v) {
    switch (v >> 5) {
    case 4: return;                                                                     // a test of the display
    case 5: at = v & 15; return;                                                        // the letter before the next one
    case 6: digits = v & 15 ? v & 15 : 16; return;
    case 7: shown.brightness = v & 31; return;
    }
    v &= 63; if (v < 32) v += 64;
    if (v == '.' || v == ',') { shown.text[at & 15] |= (uint32_t)v << 8; return; }
    at = at + 1 >= digits ? 0 : at + 1; shown.text[at] = v;
}
