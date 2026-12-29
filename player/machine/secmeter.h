// SEC, the electronic counter that replaced clockwork meters. A message: command, number, length, data, sum of everything before.
#pragma once
#include <array>
#include <cstdint>
#include <initializer_list>
class SecMeter {
public:
    void on(bool v) { if (v && !power) answer = false; else if (!v) { if (power) answer = true; restart(level); } power = v; }
    void clock(bool data, bool v, uint64_t now) {
        if (got && now - last > 2000000) restart(true);
        if (level && !v) {
            count++; if (left) { answer = reply[at] >> 7; reply[at] <<= 1; }
            shift = (uint8_t)(shift << 1 | data);
            if (count == 8) { count = 0; if (left) { at++; left--; } else { byte(shift); } }
        }
        level = v; last = now;
    }
    bool answer = true;
private:
    void restart(bool l) { level = l; count = shift = 0; got = length = 0; left = at = 0; answer = true; }
    void byte(uint8_t v) {
        if (got > 0x3B) { got = length = 0; return; }
        message[got] = v; if (!length) { if (++got == 3) length = v + 1; return; }
        if (--length) { got++; return; }
        act(); got = 0;
    }
    void send(uint8_t kind, std::initializer_list<uint8_t> data) {
        size_t n = 0; reply[n++] = kind; reply[n++] = message[1]; reply[n++] = (uint8_t)data.size(); for (uint8_t v : data) reply[n++] = v;
        uint8_t sum = 0; for (size_t i = 0; i < n; i++) sum += reply[i];
        reply[n++] = sum; left = (int)n; at = 0;
    }
    void act() {
        const uint8_t a = message[3], b = message[4];
        switch (message[0]) {
        case 0x20: send(0x60, { 0x20 }); return;
        case 0x21: send(0x60, { market }); return;
        case 0x22: send(0x60, { 0 }); return;
        case 0x23: send(0x60, { '0', '2', 'E' }); return;
        case 0x24: { uint32_t v = counter[chosen]; uint8_t d[4]; for (int i = 4; i--; v /= 100) d[i] = (uint8_t)(v / 10 % 10 << 4 | v % 10); send(0x60, { d[0], d[1], d[2], d[3] }); return; }
        case 0x25: send(0x60, { message[1], 0x20, market, 0 }); return;
        case 0x26: send(0x60, { 0, 0, 1, 0x11 }); return;                               // its own number. The programs remember it and notice another counter
        case 0x31: market = a; break;
        case 0x32: chosen = a; break;
        case 0x50: chosen = a; counter[a] += b & 15; break;
        case 0x51: chosen = a; counter[a] += b; break;
        case 0x52: chosen = a; counter[a] += b | message[5] << 8; break;
        case 0x30: case 0x40: case 0x41: case 0x42: case 0x43: case 0x54: case 0x55: case 0x5C: break;
        default: return;
        }
        send(0x61, {});
    }
    bool power = false, level = true; int count = 0, left = 0, length = 0; size_t got = 0, at = 0; uint8_t shift = 0, market = 0, chosen = 0; uint64_t last = 0; std::array<uint8_t, 0x44> message{}, reply{}; std::array<uint32_t, 256> counter{};
};
