// The few of MAME's basic types that its 8 and 16-bit processors use. All machines this runs on store the low byte first.
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef u32 offs_t;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
union PAIR { struct { u8 l, h, h2, h3; } b; struct { u16 l, h; } w; u32 d; };
union PAIR16 { struct { u8 l, h; } b; u16 w; };
template <typename T, typename U> constexpr T BIT(T x, U n) { return (x >> n) & 1; }
template <typename T, typename U, typename V> constexpr T BIT(T x, U n, V w) { return (x >> n) & ((T(1) << w) - 1); }
#define ATTR_FORCE_INLINE __attribute__((always_inline))
template <typename T> inline void swap(T &a, T &b) { T t = a; a = b; b = t; }
