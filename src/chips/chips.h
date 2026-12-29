/* Shared by all chips. Everything in this folder is plain C that behaves the same as 32-bit and 64-bit code:
   fixed-size types, no pointer kept in an integer, no Windows calls. */
#ifndef CHIPS_H
#define CHIPS_H
#include <stddef.h>
#include <stdint.h>

/* Shows a line of debugging text. Provided by whatever program the chips are part of. */
void chip_message(const char *format, ...);

/* A function a chip calls with a byte, such as "this character was sent", and the object to pass to it. fn may be NULL. */
typedef struct { void (*fn)(void *to, uint8_t value); void *to; } ByteCallback;
#endif
