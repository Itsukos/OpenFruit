/* Displays made of dots. */
#pragma once
#include "bitmap.h"

/* Square dots. pitch: from one dot to the next. gap: the empty part of that. */
typedef struct { int pitch, gap; uint32_t on, off; } Dots;
int dots_gap(int pitch);                                                     /* what most displays use */
void dots_byte(Bitmap *to, int x, int y, const Dots *d, uint8_t bits);       /* eight dots next to each other, the highest bit first */
/* A round dot with a soft edge. 'soft' is the width of the edge, around the radius. */
void soft_dot(Bitmap *to, uint32_t colour, float soft, float radius, float x, float y);

/* Each display function draws what changed between 'shown' and 'now', and updates 'shown'. With now = 0 it draws everything. They return 1 if something changed. */
enum { PLASMA_BYTES = 0x200, MATRIX_BYTES = 0xBD, MAYGAY_BYTES = 0xF5, EPOCH_ACROSS = 42, EPOCH_DOWN = 35, PROCONN_LETTERS = 80, LCD_COLUMNS = 96 };
int plasma_draw(Bitmap *to, const Dots *d, uint8_t shown[PLASMA_BYTES], const uint8_t *now);         /* 128 by 32 dots */
int matrix_draw(Bitmap *to, const Dots *d, uint8_t shown[MATRIX_BYTES], const uint8_t *now);         /* 65 by 21 dots */
void maygay_draw(Bitmap *to, const Picture *on, const Picture *off, int pitch, uint8_t shown[MAYGAY_BYTES], const uint8_t *now);   /* 70 by 21 dots, drawn as pictures */
/* 42 by 35 dots with three brightnesses, turned a quarter. Two layers of bits, 0x200 bytes apart. 'changed' grows around the dots that are drawn. */
void epoch_draw(Bitmap *to, const Rect place[EPOCH_ACROSS * EPOCH_DOWN], const uint32_t colour[4], uint8_t shown[EPOCH_ACROSS * EPOCH_DOWN], const uint8_t *now, Rect *changed);
/* Four lines of twenty letters of 5 by 7 dots. The font has six bytes per letter, five of them used: columns, the lowest bit on top. */
void proconn_draw(Bitmap *to, const Dots *d, uint32_t background, const uint8_t (*font)[6], uint8_t shown[PROCONN_LETTERS], const uint8_t *now);
/* A line of sixteen letters of 5 by 7 dots, each with a dot or comma as sixth column. Columns first to last. */
typedef struct { int width, height, space, between; uint32_t on, off; } Lcd;
void lcd_draw(Bitmap *to, const Lcd *l, uint8_t shown[LCD_COLUMNS], int first, int last, const uint8_t *now);
/* BFM: 24 by 8 round lights in four brightnesses, two bits for each. In the last row only every sixth is used. Each group of four has its own brightness, 'again' says which ones changed. */
enum { BFM_LEDS_ACROSS = 24, BFM_LEDS_DOWN = 8, BFM_LED_GROUPS = 6, BFM_LED_BYTES = BFM_LED_GROUPS * BFM_LEDS_DOWN };
void bfm_leds_draw(Bitmap *to, const Picture light[4], int pitch, uint32_t background, uint8_t shown[BFM_LED_BYTES], const uint8_t *now, const uint32_t brightness[BFM_LED_GROUPS], const uint32_t again[BFM_LED_GROUPS]);
/* A digit of seven lights above each other. Some have an eighth, to the right of the last one. Changes the lights in 'change'. */
void led_column_draw(Bitmap *to, const Picture *on, const Picture *off, int x, int y, int lights, uint8_t *shown, uint8_t change);
/* Two displays that use a strip: a picture of eight dots for each of the 256 bytes.
   Astra: 40 by 8 dots, six bytes for each row, the last one not used. The strip goes down. The highest bit is first. */
enum { ASTRA_ROW = 6, ASTRA_BYTES = 48 };
void astra_strip(Bitmap *strip, const Dots *d);
void astra_draw(Bitmap *to, const Picture *strip, int pitch, uint8_t shown[ASTRA_BYTES], const uint8_t *now);
/* Ace: 60 by 21 dots. Every row has its own brightness, and the machine says where each row is in its memory. 'upright' turns it a quarter, 'backwards' half. */
typedef struct { Dots dots; int backwards, upright; uint32_t background; } AceMatrix;
enum { ACE_ROWS = 21, ACE_BYTES = 8 * ACE_ROWS, ACE_MEMORY_ROW = 0xD4, ACE_MEMORY_LIGHT = 0xE0 };                      /* the places of the rows go backwards from ACE_MEMORY_ROW */
void ace_strip(Bitmap *strip, const AceMatrix *m);
uint32_t ace_draw(Bitmap *to, const Picture *strip, const AceMatrix *m, uint8_t shown[ACE_BYTES], uint8_t light[ACE_ROWS], const uint8_t *memory);       /* the brightness used last, which is used to draw everything with memory = 0 */
