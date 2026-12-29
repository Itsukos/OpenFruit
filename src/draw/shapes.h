/* Shapes with hard edges, for lights and frames. */
#pragma once
#include "bitmap.h"
void shape_box(Bitmap *to, Rect r, uint32_t fill);                           /* the corners can be in any order */
/* Supplied by the program: these come from Windows itself, see src/window/shapes.c. As always there, pixels that are drawn have no alpha afterwards.
   The places are the corners of the rectangle, and then: the size of the ellipse in the corners of a round box, or for part of an ellipse the points in the direction
   of its start and end, against the clock. A polygon has only its points, a line its two ends, of which the last pixel is not drawn. */
enum { SHAPE_OUTLINED, SHAPE_ROUND_BOX, SHAPE_ELLIPSE, SHAPE_ARC, SHAPE_CHORD, SHAPE_PIE, SHAPE_POLYGON, SHAPE_LINE };
void draw_shape(Bitmap *to, int kind, const int *places, int count, int pen, uint32_t line, uint32_t fill);
#define SHAPE(to, kind, pen, line, fill, ...) draw_shape(to, kind, (const int[]){ __VA_ARGS__ }, sizeof((const int[]){ __VA_ARGS__ }) / sizeof(int), pen, line, fill)

/* A light with a bevel, in the colour 'fill'. What is transparent has another colour, 'empty' or the lines, and is cut out afterwards. */
enum { LIGHT_ROUND, LIGHT_KEY, LIGHT_FRAME };
typedef struct { int shape, no_line, no_shine; } LightLook;
int light_unit(int width);                                                   /* everything is a multiple of this */
void light_draw(Bitmap *to, const LightLook *look, int pen, uint32_t empty, uint32_t fill);
/* Two lines next to each other that look like an edge: a box, a groove around, or a line along one side. 'first' is above or left of 'second'. The rest is 'empty'. */
enum { FRAME_BOX, FRAME_GROOVE, FRAME_TOP, FRAME_BOTTOM, FRAME_LEFT, FRAME_RIGHT };
void frame_draw(Bitmap *to, int kind, uint32_t empty, uint32_t first, uint32_t second);
