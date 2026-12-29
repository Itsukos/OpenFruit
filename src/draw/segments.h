/* Displays with seven or sixteen segments per digit. */
#pragma once
#include "polygon.h"
#include "displays.h"
enum { SEGMENT_PICTURES = 17 };                                              /* pictures next to each other. The dot is number 7 with seven segments, number 16 with sixteen */
enum { ENDS_POINTED, ENDS_MIXED, ENDS_SQUARE };                              /* style. Sixteen segments are never square */
typedef struct {
    int width, height, thickness, space, border_x, border_y, move, slope;             /* space: between segments. slope: degrees */
    double angle; float shift; int dot_apart;                                     /* angle: degrees. shift: to the right, after sloping. dot_apart: some more room before the dot */
    int corner, middle;                                                      /* percent: how much of a corner is cut off, and where the middle of sixteen segments is */
    int style, sixteen, dot_left; uint32_t background, on, off;
    float frame[4], digit[4];                                                /* worked out by segments_measure. frame: the digit's place, smaller when it is turned. digit: without the borders */
} Segments;
void segments_measure(Segments *s);
/* The picture with every segment off, and a strip with the lit segments one by one. */
void segments_pictures(const Segments *s, Bitmap *off, Bitmap *strip);
uint32_t segments_letter(int letter);                                        /* the segments of a sixteen segment letter, ASCII */
/* Draws the lit segments on a picture. With one brightness for all, segments that overlap are not drawn twice. */
void segments_draw(Bitmap *to, const Picture *strip, uint32_t lit, const uint8_t *brightness, int same);

/* Several digits in rows. All sizes are in pixels, or percent for 'narrow' and 'low', which make the digits smaller inside their part. */
typedef struct { Segments look; int across, down, gap_x, gap_y, narrow, low; double digit_width, digit_height; Rect inside; int mode; } SegmentBlock;                        /* mode: how the edges are mixed, MIX_BLEND or MIX_MERGE */
Rect block_middle(const SegmentBlock *b, int *size);                         /* where all digits are, in a square picture that has room to turn them around */
Rect block_place(const SegmentBlock *b, int digit, Rect clip);               /* the part of the picture a digit can change */
void block_background(Bitmap *to, const SegmentBlock *b, const uint8_t *shown);
/* Draws the segments that differ between 'lit' and 'before', and always the dot. */
void block_digit(Bitmap *to, const SegmentBlock *b, int digit, uint32_t lit, uint32_t before, int dot);
