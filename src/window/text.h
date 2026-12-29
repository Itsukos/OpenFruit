/* Writing with the fonts of Windows on a picture in memory. */
#pragma once
#include "../draw/bitmap.h"
enum { TEXT_CENTRE = 0x801, TEXT_LEFT = 0x800, TEXT_WRAP = 0x10, TEXT_OUTSIDE = 0x100, TEXT_MEASURE = 0x400 };                  /* & is an ordinary character. Outside: letters may stick out of the rectangle */
/* Returns the height. TEXT_MEASURE only changes the rectangle to the size of the text. 'font' is a HFONT, and 'colour' a COLORREF or, when negative, one of the colours of windows. */
int window_text(Bitmap *to, void *font, int colour, const uint16_t *text, Rect *place, unsigned how);
/* The same font in another size. Negative: the height of the letters, positive: of a whole line. */
void *window_font(void *font, int height);
void window_font_done(void *font);
typedef struct { int height, width, angle, turn, weight; uint8_t italic, underline, strike, charset, precision[4]; uint16_t name[32]; } WindowFont;               /* what Windows calls LOGFONTW */
void *window_font_new(const WindowFont *font);
