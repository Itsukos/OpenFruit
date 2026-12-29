/* Screens of machines with a video display. */
#pragma once
#include "bitmap.h"
/* Maygay: 640 by 300, or upright 300 by 640. Sixteen strips of picture per line, later ones on top, each with 4 or 2 bits per pixel. All in the machine's memory, in words with the low byte first.
   The registers: 0 bit 3: screen on. 6: where a line ends. 0xE: the strips. 0x10: which strips are switched on or off at each line. 0x12: the colours. */
enum { MAYGAY_ACROSS = 640, MAYGAY_DOWN = 300, MAYGAY_STRIPS = 16 };
/* Also moves the strips' addresses along in 'memory', as the video chip does. 'colours' gets the colours used. blink: strips that blink are visible now. */
void maygay_video_draw(Bitmap *to, const uint8_t *registers, uint8_t *memory, uint32_t colours[16], int blink, int upright);
/* Coinmaster: 46 by 32 characters of 8 by 8 pixels in four of eight colours. 'screen' has the letters, then two parts with colours, 0x800 apart. 'characters' has two parts with one bit per pixel, 0x2000 apart. */
enum { COINMASTER_ACROSS = 46, COINMASTER_DOWN = 32 };
void coinmaster_video_draw(Bitmap *to, const uint8_t *screen, const uint8_t *characters);
