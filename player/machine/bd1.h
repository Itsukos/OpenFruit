// Bell-Fruit's BD1: a display of sixteen letters with a controller that has windows, scrolling, blinking and letters that the program makes itself.
#pragma once
#include "machine.h"
#include <bitset>
#include <functional>
class Bd1 {
public:
    explicit Bd1(int blink_unit) : unit(blink_unit) { reset(); }                        // blink_unit: cycles for each step of the blinking speed
    void reset(); void byte(uint8_t v); void run(int cycles);
    // Lines of the board: reset, clock and data, eight bits for each byte, the highest first.
    void reset_line(bool high) { if (!high) { bits = count = 0; reset(); } running = high; }
    void clock(bool level, bool data) { if (line && !level && running) { bits = (uint8_t)(bits << 1 | data); if (++count == 8) { count = 0; if (instead) instead(bits); else byte(bits); } } line = level; }
    Letters shown; bool changed = false; std::function<void(uint8_t)> instead;           // another display on the same lines
private:
    struct Cell { uint32_t text = ' '; std::array<uint8_t, 6> dots{}; bool blank = false, blinks = false; };
    void command(uint8_t v); void letter(uint8_t v); void put(const Cell &c); void show(); bool inside(size_t i) const { return i >= from && i <= to; }
    Cell cell_of(uint8_t c) const;
    int unit, speed = 0, left = 0, wants = 0, own_left = 0, raw_left = 0; bool off_now = false, edge = false, running = true, line = false; uint8_t bits = 0, count = 0, mode = 0, own_letter = 0; uint64_t own_bits = 0; uint32_t raw = 0;
    size_t at = 0, last = 0, from = 0, to = 15; std::array<Cell, 16> cell; std::array<std::array<uint8_t, 6>, 128> own{}; std::bitset<128> own_made;
};
// Some games drive digits with a second one of these.
void show_as_digits(const Letters &letters, Outputs &out);
