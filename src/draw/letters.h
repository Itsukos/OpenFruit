/* Displays that show letters. Most have a strip: a picture with all letters, or all parts of a letter, next to each other. */
#pragma once
#include "bitmap.h"
enum { STRIP_LETTERS = 64, LETTER_PARTS = 16 };
/* A line of letters. reversed: the first letter is on the right. */
typedef struct { int width, columns, reversed; } LetterLine;
/* The machine sends a character, with a comma or dot (as a character) in the second byte. */
enum { LETTER_COMMA = 0x2C00, LETTER_DOT = 0x2E00 };

/* A strip in the order of ASCII, beginning with '!', where the picture has white letters on black. */
void alpha_prepare(Bitmap *strip, const Picture *drawn, Bitmap *dark, const LetterLine *l, uint32_t colour);       /* gives the strip its colour, and makes the unlit display. 'drawn' is the strip as it is put on others */
void alpha_draw(Bitmap *to, const Picture *strip, const LetterLine *l, const uint32_t *text, uint32_t *shown);

/* BFM: the picture has the sixteen parts of a letter. The strip begins with '@', and has space to '?' after that. */
void bfm_prepare(Bitmap *strip, Picture *parts, Bitmap *dark, const LetterLine *l, uint32_t colour, uint32_t off_brightness);
void bfm_draw(Bitmap *to, const Picture *strip, const Picture *parts, const LetterLine *l, const uint32_t *text);

/* Letters of 5 by 7 dots, with a dot and a comma. between: more room between letters */
typedef struct { int width, height, between, space; uint32_t on, off; } DotLetters;
enum { DOT_LETTERS = 0x102, DOT_LETTER_COMMA = 0x100, DOT_LETTER_DOT, DOT_COLUMNS = 16 };                           /* the last two of the font are only a comma and a dot */
void dot_letter(Bitmap *strip, const DotLetters *d, int n, const uint8_t font[6]);                                 /* five columns, the lowest bit on top. Then 0x40: dot, 0x80: comma */
void dot_letter_dots(Bitmap *strip, const DotLetters *d, int n, const uint8_t font[5]);                            /* only the 5 by 7 dots */
void dot_letters_draw(Bitmap *to, const Picture *strip, const DotLetters *d, uint32_t shown[DOT_COLUMNS], const uint32_t *now);
void dot_letters_dark(Bitmap *to, const Picture *strip, const DotLetters *d);

/* A row of columns of eight dots. */
typedef struct { int width, height, space; uint32_t on, off; } DotColumns;
enum { MATRIX_COLUMNS = 96 };
void columns_strip(Bitmap *strip, const DotColumns *d);                                                             /* a picture of all 256 columns, the highest bit on top */
void columns_draw(Bitmap *to, const Picture *strip, const DotColumns *d, uint8_t *shown, int first, int last, const uint8_t *now);

/* IGT: 192 by 16 dots. Two bytes for each column, the lowest bit on top. */
enum { IGT_COLUMNS = 192, IGT_BYTES = 2 * IGT_COLUMNS };
typedef struct { int size, pitch; uint32_t on, off; } IgtDots;
void igt_strip(Bitmap *strip, const IgtDots *d);
void igt_draw(Bitmap *to, const Picture *strip, const IgtDots *d, uint8_t shown[IGT_BYTES], const uint8_t *now, Rect *changed);

/* Letters of fourteen or sixteen segments, drawn by ourselves instead of taken from a picture. */
typedef struct {
    int width, height, sixteen, letters;                                     /* of one letter. letters: which of the three sets of letters */
    float space, border_x, border_y, thickness, corner, middle, slope;       /* corner, middle: percent. slope: degrees */
    uint32_t background, on, off;
} SegmentLetters;
enum { SEGMENT_LETTER_SETS = 3 };
void segment_letters(const SegmentLetters *s, Bitmap *dark, Bitmap *strip, Bitmap *parts);                         /* one unlit letter, a strip of all letters, and one of the parts */
typedef struct { int width, columns, reversed, left; } SegmentLine;                                              /* left: where the first letter is */
int segment_letters_draw(Bitmap *to, const Bitmap *strip, const Bitmap *parts, const SegmentLine *l, uint32_t *shown, const uint32_t *now);        /* 1 if something changed */

/* An LCD with two lines of sixteen letters. Letters are kept on a layer of their own, so that they can blink. */
typedef struct { int width, height, between, space, lines; uint32_t on, off; } TextLcd;                                /* of a dot, then between letters, dots and lines */
enum { TEXT_LCD_LETTERS = 0x90, TEXT_LCD_PLACES = 32, TEXT_LCD_ADD = 0x40000, TEXT_LCD_HIDDEN = 0x50000 };           /* the last two are flags of a letter: do not remove the old one first, and only on the layer */
void text_lcd_letter(Bitmap *strip, const TextLcd *l, int n, const uint8_t font[6]);                               /* six columns, the lowest bit on top. The last is the dot or comma */
void text_lcd_own_letter(Bitmap *strip, const TextLcd *l, int n, const uint8_t bits[5]);                           /* five dots for each row, after three unused bits */
void text_lcd_put(Bitmap *to, const Picture *strip, const TextLcd *l, int n, int place);
void text_lcd_draw(Bitmap *to, Bitmap *layer, const Picture *layer_picture, const Picture *strip, const TextLcd *l, uint32_t *shown, const uint32_t *now);
