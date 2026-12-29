// The board with two video screens for Scorpion 5. Bell-Fruit called machines that have it Adder 5. It copies and fills rectangles by itself.
#pragma once
#include "machine.h"
#include <cstring>
class VideoUnit {
public:
    VideoUnit(int w, int h) : width(w), height(h) {}
    void reset() { r = {}; page = over = 0; busy = redraw = busy_left = 0; frame = enabled = dirty = false; frame_left = 0; if (!memory.empty()) std::memset(memory.data(), 0, memory.size()); }
    // Its own memory: lines of 1024 pixels with 16 bits each. The first bytes are also registers that say which picture to show.
    uint32_t read(uint32_t a, int size) { need(); uint32_t v = 0; for (int i = 0; i < size; i++) v = v << 8 | memory[(a + (uint32_t)i) & END]; return v; }
    void write(uint32_t a, int size, uint32_t v);
    uint32_t status(uint32_t a) const { return a == 0x5A ? frame ? 2 : 0 : a == 0x5E ? busy ? 8 : 0 : 0; }
    void command(uint32_t a, uint8_t v); void setup(uint32_t a, uint16_t v); void order(uint32_t a, uint32_t v);
    void run(int cycles);
    bool ready() const { return frame; }
    bool draw(Video &to);                                                                // true if there is a new picture
private:
    static constexpr uint32_t END = 0xFFFFFF, LINE = 0x800;
    void need() { if (memory.empty()) memory.resize(END + 9); }
    void fill(); void copy(); void letter(uint32_t bits); void drawn();
    void dot(uint32_t a, uint16_t v) { std::memcpy(&memory[a & END & ~1u], &v, 2); } uint16_t dot(uint32_t a) const { uint16_t v; std::memcpy(&v, &memory[a & END & ~1u], 2); return v; }
    int width, height; std::vector<uint8_t> memory;                                      // 16 MB, but only once a program uses it
    struct { int16_t y = 0, x = 0, from_y = 0, from_x = 0; uint16_t height = 0, width = 0, clear = 0, ink = 0, paper = 0, mode = 0; uint32_t from = 0, to = 0, at = 0, words = 0; } r;      // ink and so on: as they are in memory
    uint32_t page = 0, over = 0; int busy_left = 0, busy = 0, redraw = 0, frame_left = 0; bool frame = false, enabled = false, dirty = false;
};
