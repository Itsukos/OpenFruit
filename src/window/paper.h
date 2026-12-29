/* The parts of Windows used for drawing, and a picture in memory that it can draw on. */
#pragma once
#include "../draw/bitmap.h"
#define WIN __declspec(dllimport) __attribute__((stdcall))
typedef void *Handle;
typedef struct { uint32_t size; int width, height; uint16_t planes, bits; uint32_t rest[6], colours; } Header;
WIN Handle CreateCompatibleDC(Handle like); WIN int DeleteDC(Handle dc); WIN Handle SelectObject(Handle dc, Handle o); WIN int DeleteObject(Handle o); WIN int GdiFlush(void);
WIN Handle CreateDIBSection(Handle dc, const Header *header, uint32_t colours, void **pixels, Handle file, uint32_t offset);
WIN Handle CreatePen(int style, int width, uint32_t colour); WIN Handle CreateSolidBrush(uint32_t colour); WIN int GetObjectW(Handle o, int size, void *to); WIN Handle CreateFontIndirectW(const void *font);
WIN int Rectangle(Handle dc, int, int, int, int); WIN int RoundRect(Handle dc, int, int, int, int, int, int); WIN int Ellipse(Handle dc, int, int, int, int); WIN int Polygon(Handle dc, const int *points, int count);
WIN int Polyline(Handle dc, const int *points, int count); WIN int Arc(Handle dc, int, int, int, int, int, int, int, int); WIN int Chord(Handle dc, int, int, int, int, int, int, int, int); WIN int Pie(Handle dc, int, int, int, int, int, int, int, int);
WIN int SetBkMode(Handle dc, int mode); WIN uint32_t SetTextColor(Handle dc, uint32_t colour); WIN uint32_t GetSysColor(int which); WIN int DrawTextW(Handle dc, const uint16_t *text, int length, Rect *place, uint32_t how);
enum { TRANSPARENT = 1 };
static inline uint32_t swap_colour(uint32_t c) { return (c & 0xFF00) | (c >> 16 & 0xFF) | (c & 0xFF) << 16; }        /* Windows has red in the lowest byte */

typedef struct { Handle dc, bitmap, old; uint32_t *pixels; } Paper;
static inline int paper_open(Paper *p, const Bitmap *b) {
    Header header = { 40, b->width, -b->height, 1, 32, { 0 }, 0 }; void *memory = 0; p->dc = CreateCompatibleDC(0); p->bitmap = CreateDIBSection(p->dc, &header, 0, &memory, 0, 0);
    if (!p->bitmap) { DeleteDC(p->dc); return 0; }
    p->old = SelectObject(p->dc, p->bitmap); p->pixels = memory; for (int i = 0; i < b->width * b->height; i++) p->pixels[i] = b->pixels[i]; return 1;
}
static inline void paper_close(Paper *p, Bitmap *b) { GdiFlush(); for (int i = 0; i < b->width * b->height; i++) b->pixels[i] = p->pixels[i]; SelectObject(p->dc, p->old); DeleteObject(p->bitmap); DeleteDC(p->dc); }
