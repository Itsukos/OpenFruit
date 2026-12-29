// A motor that pushes out coins, and a light that a coin blocks for a moment.
#pragma once
struct Hopper {
    int coin = 40, pause = 80;                                                          // milliseconds
    bool motor = false, light = false, blocked = false; int left = 0;
    void drive(bool on, bool l = true) { light = l; if (!on) { if (!blocked) left = 0; } else if (!motor) left = pause; motor = on; }
    void tick() { if (!left || --left) return; blocked = !blocked; left = blocked ? coin : motor ? pause : 0; }      // each millisecond
    bool sees(bool inverted) const { return light || motor ? blocked != inverted : true; }
};
