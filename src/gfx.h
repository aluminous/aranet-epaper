#pragma once
// Drawing helpers shared by the chart and the menu. All draw into the 4-bit
// framebuffer chosen with gfx_target(); greys run 0x00 black .. 0xF0 white.
#include <stdint.h>
#include "epd_driver.h"

static const uint8_t BLACK = 0x00;
static const uint8_t WHITE = 0xF0;

void gfx_target(uint8_t *framebuffer);
void px(int x, int y, uint8_t c);
void hline(int x0, int x1, int y, uint8_t c, int dot_every);
void vline(int x, int y0, int y1, uint8_t c, int dot_every);
uint8_t pget(int x, int y);
// Antialiased lines: mark any number with aa_line(), then draw them all in
// one colour with aa_flush(). Overlaps are not darkened twice.
void aa_line(float x0, float y0, float x1, float y1, float width);
void aa_flush(uint8_t c);
void fill_rect(int x, int y, int w, int h, uint8_t c);
int  text_width(const GFXfont *font, const char *s);
// align: 0 = left, 1 = centre, 2 = right. y is the text baseline.
void text(const GFXfont *font, const char *s, int x, int y, int align);
