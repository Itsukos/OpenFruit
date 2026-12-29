// Philips SAA1099, from its data sheet, with a clock of 8 MHz.
#include "chips.h"
#include <algorithm>
void Saa1099::envelope(size_t n) {
    Envelope &e = envelopes[n]; int left = 16, right = 16;
    if (e.on) {
        e.step = ((e.step + 1) & 0x3F) | (e.step & 0x20); const int s = e.step, down = 15 - (s & 15), up = s & 15; int v = 0;
        switch (e.shape) { case 1: v = 15; break; case 2: v = s < 16 ? down : 0; break; case 3: v = down; break; case 4: v = s < 16 ? up : s < 32 ? down : 0; break; case 5: v = s & 16 ? down : up; break; case 6: v = s < 16 ? up : 0; break; case 7: v = up; break; }
        const int mask = e.coarse ? 14 : 15; left = v & mask; right = (e.mirrored ? 15 - v : v) & mask;
    }
    for (size_t i = n * 3; i < n * 3 + 3; i++) { voice[i].envelope_left = left; voice[i].envelope_right = right; }
}
void Saa1099::select(uint8_t r) { chosen = r & 31; if (chosen == 0x18 || chosen == 0x19) for (size_t i = 0; i < 2; i++) if (envelopes[i].outside) envelope(i); }
void Saa1099::write(uint8_t v) {
    if (chosen < 6) { voice[chosen].left = v & 15; voice[chosen].right = v >> 4; }
    else if (chosen >= 8 && chosen < 14) voice[chosen - 8u].pitch = v;
    else if (chosen >= 0x10 && chosen < 0x13) { const size_t i = (chosen - 0x10u) * 2; voice[i].octave = v & 7; voice[i + 1].octave = v >> 4 & 7; }
    else if (chosen == 0x14) for (size_t i = 0; i < 6; i++) voice[i].tone = v >> i & 1;
    else if (chosen == 0x15) for (size_t i = 0; i < 6; i++) voice[i].noise = v >> i & 1;
    else if (chosen == 0x16) { noises[0].rate = v & 3; noises[1].rate = v >> 4 & 3; }
    else if (chosen == 0x18 || chosen == 0x19) { Envelope &e = envelopes[chosen - 0x18u]; e.mirrored = v & 1; e.shape = v >> 1 & 7; e.coarse = v & 0x10; e.outside = v & 0x20; e.on = v & 0x80; e.step = 0; }
    else if (chosen == 0x1C) { on = v & 1; if (v & 2) for (Voice &c : voice) { c.high = false; c.wait = 0; } }
}
float Saa1099::next(double seconds) {
    if (!on) return 0;
    int level = 0;
    for (size_t i = 0; i < 6; i++) {
        Voice &c = voice[i];
        for (c.wait += seconds * speed(c); c.wait >= 1; c.wait -= 1) { c.high = !c.high; if (i % 3 == 1 && !envelopes[i / 3].outside) envelope(i / 3); }
        const int loud = c.left * c.envelope_left + c.right * c.envelope_right;
        if (c.noise && noises[i / 3].bits & 1) level -= loud / 2;
        if (c.tone && c.high) level += loud;
    }
    for (size_t i = 0; i < 2; i++) {
        Noise &n = noises[i]; for (n.wait += seconds * (n.rate == 3 ? speed(voice[i * 3]) : 62500 >> n.rate); n.wait >= 1; n.wait -= 1) n.bits = n.bits << 1 | (!(n.bits & 0x4000) == !(n.bits & 0x40));
    }
    return std::clamp((float)level / 1920, -1.0f, 1.0f);
}
