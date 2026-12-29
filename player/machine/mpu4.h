// What a second board on an MPU4 is joined to.
#pragma once
#include "machine.h"
#include "acia6850.h"
#include <functional>
struct Mpu4Card {
    Acia6850 *line = nullptr;                                                           // a serial chip in the MPU4, for a card with a screen
    std::function<int(bool clock, bool data)> display;                                  // the lines for the display changed. Gives the level of the line back, or -1 to leave it
    std::function<void(bool ready, bool reset)> reset_line;
};
std::unique_ptr<Machine> make_mpu4_with_card(const Game &game, Mpu4Card &card);          // the card must stay as long as the machine
