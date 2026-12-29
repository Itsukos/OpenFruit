// A layout: everything that can be seen of a machine, and which lamp, reel, button or display each item is.
#pragma once
#include "unpack.h"
#include <map>
struct Image { int width = 0, height = 0; std::vector<uint32_t> pixels; explicit operator bool() const { return !pixels.empty(); } };     // 0xAARRGGBB, from the top
struct Font { std::string name; int size = 0; int charset = 0; uint32_t colour = 0; int style = 0; };                                 // colour is 0xBBGGRR, or 0xFF0000nn for a colour of Windows. style: 1 bold, 2 italic, 4 underlined, 8 struck out
enum class Kind { background = 1, reel = 3, lamp = 4, button = 5, disc_reel = 6, letters = 7, band_reel = 8, frame = 9, label = 0xA, bitmap = 0xB, bfm_letters = 0xC, matrix = 0xD, seven_segment = 0xE, video = 0xF, ace_video = 0x10,
    proconn = 0x11, light = 0x12, dot_letters = 0x13, check_box = 0x14, bfm_leds = 0x15, epoch_letters = 0x16, new_letters = 0x19, matrix_letters = 0x1A, border = 0x1B, segment_block = 0x1C, bfm_video = 0x1F, igt = 0x20, ace_matrix = 0x21,
    epoch_matrix = 0x22, plasma = 0x23, bfm_led_columns = 0x24, lcd = 0x25, colour_light = 0x26, bonus_reel = 0x27, maygay_video = 0x28, prism_lamp = 0x29, screen = 0x2A, light_source = 0x2B, astra_matrix = 0x2C, flip_reel = 0x2D, maygay_matrix = 0x2E, coinmaster_video = 0x2F };
// The settings of an item have numbers. The first ones mean the same in every kind of item (common), the others depend on the kind (own).
struct Settings {
    std::map<int, uint32_t> numbers; std::map<int, Bytes> blocks; std::map<int, std::string> texts; std::map<int, Image> images; std::map<int, Font> fonts;     // texts are UTF-8
    uint32_t number(int tag, uint32_t missing = 0) const { auto i = numbers.find(tag); return i == numbers.end() ? missing : i->second; }
    const Image *image(int tag) const { auto i = images.find(tag); return i == images.end() || !i->second ? nullptr : &i->second; }
};
struct Item { Kind kind = Kind::background; int left = 0, top = 0, width = 0, height = 0, screen = 0, number = 0; Settings common, own; };
struct Layout { std::map<int, Bytes> machine; std::vector<Item> items; };          // machine: the settings of the whole machine, by number
bool read_layout(std::span<const uint8_t> file, Layout &layout, std::string &why);
Bytes write_layout(const Layout &layout);                                               // read_layout gets the same back from it
char setting_type(Kind kind, bool own, int tag);                                        // 1 and 4: a number of so many bytes, B a picture, F a font, s and w a text, another letter a block, 0 not known
