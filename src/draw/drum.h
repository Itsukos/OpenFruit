/* The normal reel: a round drum with a strip of symbols around it and lamps inside. The symbols bend away at the top and bottom of the window.
   'along' is the direction the drum turns: down, or to the right when 'sideways'. */
#pragma once
#include "bitmap.h"
enum { DRUM_PLACES = 5, DRUM_LAMPS = 15 };                                   /* three lamps behind each of five symbols: 0 to 4 the first ones, 5 to 9 the second, 10 to 14 the third */
typedef struct {
    int sideways, width, height, edge;                                       /* of the window. edge: how far the strip stays away from the sides of the drum. Negative: it is wider than the window */
    int stops, steps, lamps_moved;                                           /* symbols and motor steps for one turn. The lamps can sit a number of steps from the middle */
    int band, inside, view; float radius;                                    /* found by drum_measure: length of the strip as we use it, length of the picture of the lamps, the part of the drum in sight in hundredths of a symbol, and how round it looks */
    int row[DRUM_PLACES + 1];                                                /* where the symbols start in the picture of the lamps */
} Drum;

void drum_strip(Bitmap *to, const Bitmap *strip, int sideways, int stops);   /* turns a strip the way the drum needs it. 'to' has the size from drum_strip_size */
void drum_strip_size(const Bitmap *strip, int sideways, int stops, int *width, int *height);
/* The strip four times as long, for smooth bending. With 'cut', the background of the symbols lets light through: it becomes 'no_light' in the colour of the background. Returns that colour, or 255. */
uint32_t drum_band(const Drum *r, Bitmap *band, const Picture *strip, int cut, uint32_t beside, uint32_t no_light);

void drum_measure(Drum *r, int strip_length, int size);                      /* size: of the drum on the screen. 0 keeps 'view' */
void drum_rows(Drum *r);
Rect drum_lamps_window(const Drum *r);                                       /* the part of the window with lamps */
Rect drum_lamps_part(const Drum *r);                                         /* and of the picture of the lamps, that is in sight */
Rect drum_lamp(const Drum *r, int place);                                    /* in the picture of the lamps */
Rect drum_symbol(const Drum *r, int place);                                  /* in the window. The last one, number 5, is only there for its position */

/* What can be seen of the strip. The positions in between are only used while the drum turns. */
void drum_show(const Drum *r, Bitmap *to, const Bitmap *band, float position);
void drum_show_all(const Drum *r, const Bitmap *band, int frames, Bitmap *to, void (*shown)(void *context, int frame), void *context);
void drum_lights(const Drum *r, Bitmap *to, const Picture *const lamp[DRUM_LAMPS], uint32_t lit, uint32_t no_light);
void drum_glow(void *context, uint32_t from, uint32_t *to, uint32_t opacity);        /* adds light to a pixel */

/* The win lines on the glass, and a border. Returns 0 if there is nothing to draw. */
typedef struct { int lines, pen, reel, border; uint32_t line, frame; } DrumLines;   /* lines: 1, 2, 3 or 5. reel: its number from the left, for the slanted lines */
int drum_lines(const Drum *r, Bitmap *to, const DrumLines *l);
