/* The most common thing on a layout: a lamp with a shape, pictures and text. Its pictures are made once, below each other: without light, and with each of its bulbs. */
#pragma once
#include "shapes.h"
enum { LAMP_BULBS = 12, LAMP_FRAMES = LAMP_BULBS + 1 };
enum { LAMP_BOX, LAMP_SQUARE, LAMP_ROUND_BOX, LAMP_ROUND_SQUARE, LAMP_ELLIPSE, LAMP_CIRCLE, LAMP_DIAMOND, LAMP_STAR, LAMP_STAR_SQUARE, LAMP_LEFT, LAMP_RIGHT, LAMP_UP, LAMP_DOWN, LAMP_HALF_LEFT, LAMP_HALF_RIGHT, LAMP_HALF_TOP, LAMP_HALF_BOTTOM, LAMP_PIE };
enum { LAMP_NOTHING = (int)0xFFC9B1D3, LAMP_STAR_POINTS = 1000 };          /* the colour of everything outside of the shape, until the end */
typedef struct {
    int kind, corner, points, start, inner, wide, turn;                      /* corner: of a round box. points, start (degrees) and inner (percent less) of a star. wide and turn: of a pie, in degrees */
    uint32_t line, fill;
} LampShape;
/* Fills the paper with LAMP_NOTHING and draws the shape. x and y: where the middle of the text belongs. */
void lamp_shape(Bitmap *paper, const LampShape *l, int *x, int *y);
Rect lamp_fit(Rect place, int width, int height);                            /* keeps the proportions of a picture */
/* The picture of a lamp on the paper. One twice as wide has a second half for when the lamp is a button that is pressed. */
void lamp_picture(Bitmap *paper, const Picture *p, Rect place, int pressed, int clear);
void lamp_finish(Bitmap *strip);                                             /* everything outside becomes empty */
/* Ways to combine pixels, for a DrawStyle. */
void lamp_brightness(void *context, uint32_t from, uint32_t *to, uint32_t opacity);      /* the picture says how transparent */
