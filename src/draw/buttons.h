/* Buttons and check boxes. */
#pragma once
#include "bitmap.h"
/* The line of one pixel that Windows draws, without its last pixel. Exactly between two pixels, it takes the left or upper one. */
void shape_line(Bitmap *to, int x1, int y1, int x2, int y2, uint32_t colour);
/* A filled triangle with a line around, the same as Windows draws it. */
void shape_triangle(Bitmap *to, const int x[3], const int y[3], uint32_t line, uint32_t fill);

enum { BUTTON_BOX, BUTTON_UP, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_ROUND };
enum { BUTTON_FRAMES = 8 };                                                  /* not pressed and pressed. Of each: no light, first bulb, second bulb, both */
typedef struct {
    int shape, split; uint32_t first, second, off, shadow;                   /* split: the first bulb is behind the upper half and the second one behind the lower half */
    const Picture *cover[2];                                                 /* drawn over the colours of the bulbs. Can be missing */
    const Picture *first_picture, *second_picture, *off_picture;             /* instead of colours, or all missing */
    Rect place;                                                              /* where those go */
} ButtonLook;
/* Where the middle of the text belongs. */
void button_middle(int shape, int width, int height, int *x, int *y);
/* All frames, below each other. The text comes next, and then button_finish, which makes everything around the button transparent. */
void button_frames(Bitmap *strip, const ButtonLook *b, int width, int height);
void button_finish(Bitmap *strip, int split, int width, int height);

typedef struct { uint32_t shadow, dark, pale, white, face, black; } BoxColours;   /* the ones of windows */
enum { BOX_WIDTH = 14, BOX_TEXT = 20 };                                      /* and where the text starts */
void check_box_draw(Bitmap *to, const BoxColours *c, int ticked, int grey);
