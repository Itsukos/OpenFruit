// The two outputs of eight lines that a YM2149 has beside its sound.
#pragma once
#include <array>
#include <cstdint>
struct SoundPorts {
    std::array<uint8_t, 2> data{}, lines{}; uint8_t chosen = 0, directions = 0;
    uint8_t write(uint8_t v) {                                                          // which of the two changed
        const uint8_t r = chosen & 15; uint8_t turned = 0; if (r == 7) directions = v; else if (r >= 14) data[r - 14u] = v; else return 0;
        for (size_t i = 0; i < 2; i++) if (directions >> (6 + i) & 1 && lines[i] != data[i]) { lines[i] = data[i]; turned |= 1 << i; } return turned;
    }
};
