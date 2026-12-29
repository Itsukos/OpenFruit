#include "chips.h"
#include "../../third_party/ymfm/ymfm_opl.h"
struct Ym2413::Chip : ymfm::ymfm_interface { ymfm::ym2413 it{ *this }; };
static constexpr double RATE = 3579545.0 / 72;
Ym2413::Ym2413() : chip(std::make_unique<Chip>()) { reset(); }
Ym2413::~Ym2413() = default;
void Ym2413::reset() { chip->it.reset(); left = 0; last = 0; }
void Ym2413::select(uint8_t number) { chip->it.write_address(number); }
void Ym2413::write(uint8_t value) { chip->it.write_data(value); }
float Ym2413::next(double seconds) {
    left += seconds * RATE; float sum = 0; int n = 0; for (; left >= 1; left--, n++) { ymfm::ym2413::output_data o; chip->it.generate(&o, 1); sum += (float)(o.data[0] + o.data[1]); }
    if (n) last = sum / (float)n / 32768;
    return last;
}
