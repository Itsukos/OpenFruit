#include "controls.h"
#include <algorithm>
namespace {
enum { HAS_KEY = 0x15, KEY, HAS_INPUT, INPUT, IS_COIN, OLD_COIN, NEEDS_LIGHT = 0x29, HAS_SECOND_KEY, SECOND_KEY, INVERTED = 0x3C, COIN = 0x49 };
constexpr int ANY_INPUT = 71;                                                           // a coin that is a short signal on the input with the item's number
// What goes over the lines for each kind of coin, note and token a layout can have. 0: these talk to the machine in another way.
constexpr uint32_t codes[] = { 0x8, 0x1C, 0xB, 0xE, 0xD, 0x1A, 0x1F, 0x10, 0x38, 0xD0, 0xB0, 0x58, 0xF8, 0x58, 0xF8, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x20, 0x32, 0x2C, 0x38, 0x26, 0x2A, 0x3E, 0, 0, 0, 0x10, 0x32, 0xD0, 0x92, 0x52, 0xF2,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x11711F, 0x81, 2, 4, 1, 0x104100, 0x109108, 0x123122, 0, 0, 0, 0x106105, 0x11C113, 0x105104, 0x11A127, 0x106102, 0x11911A, 0x34, 0x11B12E };
uint32_t coin_code(const Settings &s) {
    int kind = (int)s.number(OLD_COIN); if (kind >= 70 && kind <= 72) kind -= 3; else if (kind >= 67 && kind <= 74) kind = ANY_INPUT;
    kind = (int)s.number(COIN, (uint32_t)kind);
    if (kind >= 39 && kind <= 46) return Machine::SERIAL_COIN | (uint32_t)(kind - 38); if (kind >= 30 && kind <= 32) return Machine::SERIAL_NOTE | (uint32_t)(kind - 29); if (kind == 50) return Machine::SERIAL_NOTE | 4; if (kind >= 47 && kind <= 49) return Machine::READER_NOTE | (uint32_t)(kind - 46); if (kind >= 59 && kind <= 61) return Machine::READER_NOTE | (uint32_t)(kind - 58);
    return kind == ANY_INPUT ? 0x100 | (s.number(INPUT) & 0x7F) : kind >= 0 && kind < (int)std::size(codes) ? codes[kind] | (kind < 7 ? Machine::USUAL_COIN : 0) : 0;
}
}
Controls::Controls(Scene &s, Machine &m) : scene(s), machine(m) {
    for (auto &i : s.items) {
        const Settings &c = i->item.common; bool inverted = c.number(INVERTED);
        if (i->item.kind == Kind::check_box) { input((int)c.number(INPUT), i->pressed != inverted); }        // often hidden: layouts use them for settings such as the stake. Some have two for one input, then the last one counts
        else if (c.number(HAS_INPUT) && inverted && !c.number(IS_COIN)) input((int)c.number(INPUT), true);
    }
    for (auto part : { Machine::BACK_DOOR, Machine::CASH_DOOR, Machine::REFILL_KEY }) m.turn(part, false);     // a layout's check boxes may have these too, but a game starts with everything shut
}
void Controls::input(int number, bool down) { if (number < 0) { number = -number; down = !down; } if (number != 255) machine.press(number, down); }
void Controls::press(SceneItem &item, bool down) {
    const Settings &s = item.item.common; if (item.item.kind == Kind::check_box) { if (down) { scene.press(item, !item.pressed); input((int)s.number(INPUT), item.pressed != (s.number(INVERTED) != 0)); } return; }
    if ((!s.number(HAS_INPUT) && !s.number(IS_COIN)) || item.pressed == down) return;
    scene.press(item, down); if (!s.number(IS_COIN)) {
        if (const int n = (int)s.number(INPUT); machine.coin_input(n) && !s.number(INVERTED)) { if (down) machine.coin(0x100u | (uint32_t)n); return; }
        input((int)s.number(INPUT), down != (s.number(INVERTED) != 0)); return; }
    if (down && (!s.number(NEEDS_LIGHT) || item.lit(machine.out))) machine.coin(coin_code(s));       // the lamp says that the machine takes this coin now
}
bool Controls::key(int code, bool down) {
    bool any = false; for (auto &i : scene.items) { const Settings &s = i->item.common; if (((int)s.number(KEY) == code && s.number(HAS_KEY)) || ((int)s.number(SECOND_KEY) == code && s.number(HAS_SECOND_KEY))) { any = true; press(*i, down); } }
    return any;
}
void Controls::release_all() { for (auto &i : scene.items) if (i->pressed && i->item.kind != Kind::check_box) press(*i, false); }
