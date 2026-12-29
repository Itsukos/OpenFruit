/* Filled shapes with smooth edges. */
#pragma once
#include "bitmap.h"
typedef struct { int x, y; } Point;                                          /* 65536 per pixel */
Point point_at(double x, double y);                                          /* from pixels */
/* 'shapes' shapes one after another, each with its number of points. Where they go around the same way they add up, otherwise they cut holes. */
void polygon_fill(Bitmap *to, const Point *points, const int *count, int shapes, int mode, uint32_t colour);
void polygon_replace(Bitmap *to, const Point *points, int count, uint32_t colour);     /* sets every pixel the shape touches to this colour */
