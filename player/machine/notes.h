// A note reader on a serial line of its own, in the language of Innovative Technology. A message: 7F, turn and address, length, data, checksum. 7F inside a message is sent twice.
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <vector>
class NoteReader {
public:
    std::function<void(const std::vector<uint8_t> &)> reply;
    void reset() { auto r = std::move(reply); *this = {}; reply = std::move(r); }
    bool insert(int number) { if (step != NOTHING || arrived) return false; note = (uint8_t)number; arrived = true; return true; }      // 1 to 7
    uint16_t accepted() const { return allowed; } bool enabled() const { return on; }
    void receive(uint8_t v) {
        if (v == 0x7F && !in.empty()) { if (!twice) { twice = true; return; } twice = false; } else if (twice) { twice = false; in = { 0x7F }; }
        if (in.empty()) { if (v == 0x7F) in = { v }; return; }
        in.push_back(v); if (in.size() < 3 || in.size() < in[2] + 5u) return;
        const std::vector<uint8_t> m = std::move(in); in.clear(); if (sum(m, m.size() - 2) == (m[m.size() - 2] | m.back() << 8) && !(m[1] & 0x7F) && m[2]) message(m);
    }
private:
    enum { NOTHING, ASKED, STACKED, REFUSED, RETURNED }; enum { OK = 0xF0, STARTED = 0xF1, UNKNOWN = 0xF2, OFF = 0xE8, STACKED_NOTE = 0xEB, RETURNED_NOTE = 0xEC, RETURNING = 0xED, CREDIT = 0xEE, READ = 0xEF, STACKING = 0xCC };
    static uint16_t sum(const std::vector<uint8_t> &m, size_t n) { uint16_t c = 0xFFFF; for (size_t i = 1; i < n; i++) { c ^= (uint16_t)(m[i] << 8); for (int k = 0; k < 8; k++) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x8005 : c << 1); } return c; }
    void message(const std::vector<uint8_t> &m) {
        const bool now = m[1] & 0x80; if (now == turn && m[3] != 0x11) { if (reply && !last.empty()) reply(last); return; }       // it did not hear our answer
        turn = now; std::vector<uint8_t> r{ OK };
        switch (m[3]) {
        case 1: started = true; break;
        case 2: allowed = (uint16_t)(m.size() > 6 ? m[4] | m[5] << 8 : m[4]); break;
        case 5: { static constexpr uint8_t about[0x2E] = { 0, '0', '1', '1', '0', 'G', 'B', 'P', 0, 0, 1, 3, 5, 10, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2 }; r.insert(r.end(), std::begin(about), std::end(about)); break; }
        case 7:
            if (started) r.push_back(STARTED); started = false; if (!on) r.push_back(OFF);
            if (step == ASKED) { r.insert(r.end(), { CREDIT, note, STACKING }); step = STACKED; } else if (step == STACKED) { r.push_back(STACKED_NOTE); step = NOTHING; }
            else if (step == REFUSED) { r.push_back(RETURNING); step = RETURNED; } else if (step == RETURNED) { r.push_back(RETURNED_NOTE); step = NOTHING; }
            if (arrived) { r.insert(r.end(), { READ, note }); step = allowed >> (note - 1) & 1 ? ASKED : REFUSED; arrived = false; }
            break;
        case 8: if (step == ASKED) step = REFUSED; break;
        case 9: on = false; break; case 10: on = true; break;
        case 0xC: r.insert(r.end(), { 0x12, 0x34, 0x56, 0x78 }); break;
        case 0x11: turn = true; break;
        case 0x17: r.push_back(0); break;
        case 3: case 4: case 6: break;
        default: r[0] = UNKNOWN;
        }
        std::vector<uint8_t> a{ 0x7F, m[1], (uint8_t)r.size() }; a.insert(a.end(), r.begin(), r.end()); const uint16_t c = sum(a, a.size()); a.push_back((uint8_t)c); a.push_back((uint8_t)(c >> 8));
        last = { 0x7F }; for (size_t i = 1; i < a.size(); i++) { last.push_back(a[i]); if (a[i] == 0x7F) last.push_back(0x7F); }
        if (reply) reply(last);
    }
    std::vector<uint8_t> in, last; bool twice = false, turn = true, started = true, on = false, arrived = false; int step = NOTHING; uint8_t note = 0; uint16_t allowed = 0;
};
