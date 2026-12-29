#include "i960.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include "../mame.h"
#define WORD_ALIGNED(a) (!((a) & 1))
#define DWORD_ALIGNED(a) (!((a) & 3))
static float u2f(u32 v) { float f; memcpy(&f, &v, 4); return f; }
static u32 f2u(double d) { const float f = (float)d; u32 v; memcpy(&v, &f, 4); return v; }
static double u2d(u64 v) { double d; memcpy(&d, &v, 8); return d; }
static u64 d2u(double d) { u64 v; memcpy(&v, &d, 8); return v; }
namespace util { static s32 sext(u32 v, unsigned bits) { return (s32)(v << (32 - bits)) >> (32 - bits); } }
static s32 divided(s32 a, s32 b) { return !b ? 0 : b == -1 ? (s32)(0u - (u32)a) : a / b; }
static s32 rest_of(s32 a, s32 b) { return !b || b == -1 ? 0 : a % b; }
static u64 mulu_32x32(u32 a, u32 b) { return (u64)a * b; }
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wreturn-type"
#include "i960_class.h"
#include "i960_ops.h"

I960::I960(I960Bus &bus) : core(std::make_unique<I960Core>(bus)) {}
I960::~I960() = default;
void I960::reset() { std::fill(std::begin(core->m_irq_line_state), std::end(core->m_irq_line_state), int8_t(0)); core->m_broken = false; core->device_reset(); }
int I960::run(int cycles) { core->m_icount = cycles; core->execute_run(); return cycles - core->m_icount; }
void I960::line(int number, bool on) { core->execute_set_input(number, on); }
uint32_t I960::place() const { return core->m_IP; }
bool I960::would_take(int number) const { const int level = (core->m_ICR >> 8 * number & 0xFF) >> 3; return level && level < 31 && !core->m_immediate_irq && (int)(core->m_PC >> 16 & 31) < level; }
bool I960::broken() const { return core->m_broken; }
