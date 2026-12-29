/* Lamps behind a picture. */
#pragma once
#include "bitmap.h"

/* How strongly to draw a picture over what is there already, to get from one brightness to another in one step. Towards darker, the picture is the one without light. */
uint8_t lamp_fade(uint8_t shown, uint8_t wanted);
/* Brings a place that shows one brightness to another. 'off' and 'lit' are the parts of the picture without and with light. */
typedef struct { const Picture *picture; Rect place, off, lit; } LampPlace;
void lamp_off(Bitmap *to, const LampPlace *l);
void lamp_change(Bitmap *to, const LampPlace *l, uint8_t shown, uint8_t wanted);

/* A lamp or button with one or two bulbs. parts: without light, first bulb, second bulb. 'lit' has a bit per bulb. 'shown' is what is on the screen, and is kept up to date. */
void button_draw(Bitmap *screen, const Picture *states, const Rect parts[3], unsigned lit, const uint8_t brightness[2], uint8_t shown[2], int from_nothing);

/* A prism: glass that shows one picture or another, depending on which of two bulbs is lit. With both, each shows its own half brightly and the other half faintly.
   edge: how much smaller the pictures are than the prism. narrow: percent that the far side of a picture is smaller. halves: which half each part is. */
typedef struct { int width, height, upright, swapped, line, edge_x, edge_y, narrow; } Prism;
enum { PRISM_OFF, PRISM_FIRST, PRISM_SECOND, PRISM_FIRST_FAR, PRISM_SECOND_NEAR, PRISM_FIRST_NEAR, PRISM_SECOND_FAR, PRISM_NEAR, PRISM_FAR, PRISM_PARTS };                /* near: the left or upper half */
/* The three pictures below each other. Pictures can be missing. 'outside' is mixed in at the edges of a picture. */
void prism_pictures(Bitmap *strip, const Prism *p, const Picture *off, const Picture *const picture[2], const uint32_t outside[2], Rect parts[PRISM_PARTS]);
/* near_cover and far_cover are drawn over the half that is lit. */
void prism_draw(Bitmap *screen, const Prism *p, const Picture *strip, const Picture *near_cover, const Picture *far_cover, const Rect parts[PRISM_PARTS], int lit, const uint8_t brightness[2], uint8_t shown[2]);
