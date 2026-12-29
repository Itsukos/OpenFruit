/* Mixing of single pixels and rows of pixels. A pixel is 32 bits: alpha, red, green, blue from high to low. */
#pragma once
#include <stdint.h>
enum { MIX_BLEND, MIX_MERGE, MIX_MULTIPLY, MIX_MULTIPLY_EXCEPT, MIX_MULTIPLY_CUT, MIX_STAMP, MIX_MODES };
#define CUT_COLOUR 0xFFC9B1D3u                               /* MIX_MULTIPLY_CUT clears the picture where the source has this colour */

uint32_t pixel_combine(uint32_t front, uint32_t back, uint32_t weight);        /* weight 0 to 255 */
uint32_t pixel_blend(uint32_t front, uint32_t back);                           /* uses the alpha of the front */
uint32_t pixel_blend_faded(uint32_t front, uint32_t back, uint32_t opacity);   /* alpha times opacity */
uint32_t pixel_merge(uint32_t front, uint32_t back);                           /* like blend, but the result has a proper alpha */
uint32_t pixel_merge_faded(uint32_t front, uint32_t back, uint32_t opacity);
uint32_t pixel_multiply(uint32_t a, uint32_t b);
uint32_t pixel_add(uint32_t a, uint32_t b);
uint32_t pixel_subtract(uint32_t a, uint32_t b);
uint32_t pixel_divide(uint32_t a, uint32_t b);                                 /* b divided by a */
uint32_t pixel_max(uint32_t a, uint32_t b);
uint32_t pixel_min(uint32_t a, uint32_t b);
uint32_t pixel_difference(uint32_t a, uint32_t b);
uint32_t pixel_exclusion(uint32_t a, uint32_t b);

/* Rows. 'mode' is one of the MIX values. In row_mix_faded, MIX_MULTIPLY_EXCEPT uses 'opacity' as the colour in the picture to leave alone. */
void row_fill(uint32_t *to, int count, uint32_t colour);
void row_mix(int mode, const uint32_t *from, uint32_t *to, int count);
void row_mix_faded(int mode, const uint32_t *from, uint32_t *to, int count, uint32_t opacity);
/* One pixel the way a mode does it when scaling. Not every mode has the same rule here as in the rows. */
void pixel_mix_faded(int mode, uint32_t from, uint32_t *to, uint32_t opacity);
