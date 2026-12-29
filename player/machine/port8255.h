// Intel 8255: three ports of eight lines. Mode 0, the only one that fruit machines use.
#pragma once
#include <array>
#include <cstdint>
struct Port8255 {
    std::array<uint8_t, 3> in{ 0xFF, 0xFF, 0xFF }, lines{}, changed{}; std::array<bool, 3> written{};        // lines: what comes out, 0 where a port is an input. changed and written: by the last write
    void reset() { *this = {}; }
    uint8_t read(int r) const { r &= 3; return r == 3 ? 0xFF : (uint8_t)((latch[(size_t)r] & ~inputs[(size_t)r]) | (in[(size_t)r] & inputs[(size_t)r])); }
    void write(int r, uint8_t v) {
        changed = {}; written = {}; r &= 3;
        if (r < 3) { latch[(size_t)r] = v; drive((size_t)r); return; }
        if (!(v & 0x80)) { const uint8_t bit = (uint8_t)(1 << (v >> 1 & 7)); latch[2] = v & 1 ? latch[2] | bit : latch[2] & ~bit; drive(2); return; }
        const std::array<uint8_t, 3> now{ (uint8_t)(v & 0x10 ? 0xFF : 0), (uint8_t)(v & 2 ? 0xFF : 0), (uint8_t)((v & 8 ? 0xF0 : 0) | (v & 1 ? 0x0F : 0)) };
        for (size_t i = 0; i < 3; i++) { const uint8_t turned = now[i] ^ inputs[i]; inputs[i] = now[i]; drive(i); changed[i] |= turned; }
    }
private:
    void drive(size_t i) { const uint8_t v = latch[i] & ~inputs[i]; changed[i] = lines[i] ^ v; lines[i] = v; written[i] = true; }
    std::array<uint8_t, 3> latch{}, inputs{ 0xFF, 0xFF, 0xFF };
};
