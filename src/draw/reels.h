/* The reels: how their pictures are made. Positions are counted in motor steps. */
#pragma once
#include "bitmap.h"

/* A reel with a band of symbols around it, seen from the front. 'along' is the direction it turns: down, or sideways when 'horizontal'. */
typedef struct {
    int horizontal, stops, steps, visible, margin;                           /* stops: symbols on the band. visible: how many can be seen. margin: extra pixels on both sides */
    int symbol, across, window, band; Rect view;                             /* found by band_measure: size of a symbol along and across the reel, length of the lamp picture and of the band, part of the lamp picture in sight */
} BandReel;
enum { BAND_LAMPS = 60 };
void band_measure(BandReel *r, int width, int height);                       /* size of the picture of the band */
int band_strip_length(const BandReel *r);
Rect band_symbol(const BandReel *r, int number);                             /* place in the strip or the lamp picture. The first one in sight is 0, the one before it -1 */
/* The strip holds the band with enough repeated at both ends to draw any position in one go. 'cut' replaces the background of the band by a colour. */
void band_build(const BandReel *r, Bitmap *strip, const Picture *band, int cut, uint32_t background);
Rect band_part(const BandReel *r, const Bitmap *strip, int position);        /* the part of the strip to show */
/* Lamps 0 to 23: four behind each of six symbols. 24 to 39: four each behind symbols 6 to 9. 40 to 59: one behind each of twenty symbols. */
void band_lamps(const BandReel *r, Bitmap *lamps, const Picture picture[3], uint64_t lit, const uint8_t *brightness, uint32_t background);
void band_lamps_changed(const BandReel *r, Bitmap *lamps, const Picture picture[3], int lamp, uint64_t lit, const uint8_t *brightness, uint32_t background);

/* A reel of cards that flip over. */
typedef struct { int cards, steps, border; } FlipReel;
enum { FLIP_FRAMES = 8 };
int flip_frames(const FlipReel *r, int drop[FLIP_FRAMES]);                   /* number of steps per card, and how far the card has dropped in each */
void flip_build(const FlipReel *r, Bitmap *strip, const Picture *band);      /* all cards next to each other */
Rect flip_place(const FlipReel *r, int width, int height, int drop);
void flip_position(const FlipReel *r, int strip_width, int position, int *frame, int *left, int *right);   /* left and right: the card in the strip */
void flip_lamps(Bitmap *lamps, const Picture picture[3], uint32_t lit, const uint8_t *brightness, uint32_t background);
void flip_draw(const FlipReel *r, Bitmap *screen, const Picture *strip, Rect card, Rect place, int drop, const Picture *lamps, Rect lamps_place, const Picture *border);

/* A bonus reel: four small pictures going round a circle, over a background. */
float bonus_angle(int position, int steps);
void bonus_draw(Bitmap *screen, const Picture *background, const Picture ball[4], int radius, float angle);
Rect bonus_place(int width, int height, int radius, int ball_width, int ball_height, int number);          /* the four places where the balls stop */

/* A disc that turns, with a ring or two of lamps around it. */
typedef struct {
    int width, height, steps, turned, lamps, twist;                          /* turned: degrees the picture of the disc is turned at position 0. lamps: in one ring. twist: degrees the lamps are turned */
    struct { int outside, inside, picture; } ring[2];                        /* distance of the edges from the middle, and half the size of the lamp pictures. A ring with 'outside' 0 does not exist */
    int no_edge;                                                             /* lamps without a line of light around them */
} DiscReel;
enum { DISC_LAMPS = 32, DISC_OFF = 0, DISC_LIT = 1, DISC_SECOND = 2, DISC_BRIGHTNESS = 64 };
void disc_turn(const DiscReel *r, Bitmap *turned, const Picture *disc, float position, uint32_t outside);   /* outside: see bitmap_transform */
int disc_ring_exists(const DiscReel *r, int ring);
/* The picture of one lamp, on an empty picture as large as the disc. 'colour' is what counts as no light. Returns 0 if nothing is left. 'place' is where it is. */
int disc_lamp_picture(const DiscReel *r, Bitmap *paper, int ring, int lamp, const Picture *light, uint32_t colour, Rect *place);
/* The lamps on the layer above the disc. Each can have two pictures: the lamp numbers after all first ones (2 * lamps) are the second ones. 'part' has the pictures: off, lit, second. */
typedef struct { Picture picture; Rect place, part[3]; uint32_t lit; } DiscLamp; /* lit: bit 0 first, bit 1 second. picture without pixels: not used */
void disc_lamps(const DiscReel *r, Bitmap *layer, const DiscLamp lamp[DISC_LAMPS], const uint8_t brightness[DISC_BRIGHTNESS]);
int disc_lamp_changed(const DiscReel *r, Bitmap *layer, DiscLamp lamp[DISC_LAMPS], uint8_t brightness[DISC_BRIGHTNESS], int number, int on, uint8_t level);   /* the place to show again, or -1 */
Rect disc_cover(const Picture *cover, Rect place);                           /* the part of a place where the cover has something to show */
