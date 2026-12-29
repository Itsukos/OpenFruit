// The DES cipher (FIPS 46), one block of eight bytes at a time. Coin devices of about 2010 and later use it.
#pragma once
#include <array>
#include <cstdint>
class Des {
public:
    using Block = std::array<uint8_t, 8>;
    explicit Des(const Block &key);
    void encode(uint8_t *block) const { turn(block, false); }
    void decode(uint8_t *block) const { turn(block, true); }
private:
    void turn(uint8_t *block, bool back) const; std::array<uint64_t, 16> round{};       // 48 bits of the key for each round
};
