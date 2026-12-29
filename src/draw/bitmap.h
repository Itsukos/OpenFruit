/* Drawing on pictures in memory. Pixels are described in pixels.h. */
#pragma once
#include "pixels.h"
typedef struct { int left, top, right, bottom; } Rect;                       /* right and bottom are just outside */
typedef struct { uint32_t *pixels; int width, height; Rect clip; } Bitmap;
enum { DRAW_COPY, DRAW_MIX, DRAW_CUSTOM };
enum { SCALE_NEAREST, SCALE_FAST, SCALE_LINEAR, SCALE_COSINE, SCALE_SPLINE, SCALE_LANCZOS, SCALE_MITCHELL };
/* How to put a picture on another one. 'custom' is called for every pixel when how is DRAW_CUSTOM. */
typedef struct {
    int how, mix; uint32_t opacity; int scale;                               /* DRAW_, MIX_, 0 to 255, SCALE_ */
    void (*custom)(void *context, uint32_t from, uint32_t *to, uint32_t opacity); void *context;
} DrawStyle;

/* Supplied by the program. */
void *draw_memory(uint32_t bytes);
void draw_free(void *memory);

int rect_empty(const Rect *r);
Rect rect_overlap(Rect a, Rect b);                                           /* all zero if they do not touch */

void bitmap_set_alpha(Bitmap *b, uint8_t alpha);
void bitmap_fill(Bitmap *b, Rect r, uint32_t colour);                        /* does not look at the edges */
int bitmap_fill_clipped(Bitmap *b, Rect r, uint32_t colour);                 /* these return 0 if the shape is completely outside */
int bitmap_frame(Bitmap *b, Rect r, uint32_t colour);
void bitmap_horizontal(Bitmap *b, int x1, int y, int x2, uint32_t colour);   /* x2 is part of the line. Clipped */
void bitmap_vertical(Bitmap *b, int x, int y1, int y2, uint32_t colour);
int bitmap_line(Bitmap *b, int x1, int y1, int x2, int y2, uint32_t colour, int last_pixel);
int bitmap_roll(Bitmap *b, int dx, int dy, int fill, uint32_t colour);

/* Draws part of a picture at a position, or stretched to a rectangle. 'clip' limits what is touched. */
void bitmap_put(Bitmap *to, int x, int y, Rect clip, const Bitmap *from, Rect part, const DrawStyle *style);
void bitmap_stretch(Bitmap *to, Rect place, Rect clip, const Bitmap *from, Rect part, const DrawStyle *style);

/* A picture together with the way it is put on others. */
typedef struct { Bitmap bitmap; DrawStyle style; } Picture;
Rect bitmap_all(const Bitmap *b);
void picture_put(Bitmap *to, int x, int y, const Picture *p);
void picture_put_part(Bitmap *to, int x, int y, const Picture *p, Rect part);
void picture_stretch(Bitmap *to, Rect place, const Picture *p, Rect part);
void picture_stretch_faded(Bitmap *to, Rect place, const Picture *p, uint8_t brightness);     /* the whole picture */

void bitmap_border(Bitmap *b, int width, uint32_t colour);                   /* the rest becomes empty */
void bitmap_cut_out(Bitmap *b, uint32_t colour);                         /* makes everything with this colour transparent */
void bitmap_cut_background(Bitmap *b);                                       /* the same with the colour of the lower left corner. All the rest becomes solid */
int bitmap_content(const Bitmap *b, Rect *r);                                 /* the smallest rectangle with everything that is not transparent. 0 if there is nothing */
double draw_sine(double x);
double draw_cosine(double x);
long double draw_long_sine(long double x);                                  /* with 80 bits, as MFME does before it cuts off to whole pixels */
long double draw_long_cosine(long double x);
long double draw_long_arc_cosine(long double x);

/* Turning, moving and scaling. The matrix says where a point of the picture ends up: x' = x * m[0][0] + y * m[1][0] + m[2][0], and y' the same with the second numbers. */
typedef struct {
    float m[3][3], left, top, right, bottom;                                /* the part of the picture to use, right and bottom are just outside */
    int perspective; float x[4], y[4];                                      /* with perspective, these say where the corners end up instead: top left, top right, bottom right, bottom left. The matrix is then not used */
} Transform;
void transform_clear(Transform *t);
void transform_move(Transform *t, float dx, float dy);
void transform_turn(Transform *t, float degrees, float x, float y);          /* around a point */
/* 'outside' is blended in at the edges, if the picture has a scale filter. Returns 0 if the picture ends up completely outside. */
int bitmap_transform(Bitmap *to, const Picture *from, const Transform *t, uint32_t outside);
