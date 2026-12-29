/* Shapes drawn by Windows on a picture in memory. */
#include "paper.h"
#include "../draw/shapes.h"
void draw_shape(Bitmap *to, int kind, const int *p, int count, int pen, uint32_t line, uint32_t fill) {
    Paper paper; if (!paper_open(&paper, to)) return;
    Handle dc = paper.dc, pens = CreatePen(0, pen, swap_colour(line)), brush = CreateSolidBrush(swap_colour(fill)), old_pen = SelectObject(dc, pens), old_brush = SelectObject(dc, brush);
    switch (kind) {
    case SHAPE_OUTLINED: Rectangle(dc, p[0], p[1], p[2], p[3]); break;
    case SHAPE_ROUND_BOX: RoundRect(dc, p[0], p[1], p[2], p[3], p[4], p[5]); break;
    case SHAPE_ELLIPSE: Ellipse(dc, p[0], p[1], p[2], p[3]); break;
    case SHAPE_ARC: Arc(dc, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
    case SHAPE_CHORD: Chord(dc, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
    case SHAPE_PIE: Pie(dc, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]); break;
    case SHAPE_POLYGON: Polygon(dc, p, count / 2); break;
    case SHAPE_LINE: Polyline(dc, p, count / 2); break;
    }
    SelectObject(dc, old_pen); SelectObject(dc, old_brush); DeleteObject(pens); DeleteObject(brush); paper_close(&paper, to);
}
