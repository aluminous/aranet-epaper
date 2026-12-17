#pragma once
// Menu screens, drawn into the same kind of framebuffer as the chart.
#include <stdint.h>

struct MenuScreen {
    const char *title;
    const char *items[10];
    int         count;
    int         selected;  // -1 = plain page of text, nothing highlighted
    const char *hint;      // bottom line: what the buttons do
};
void render_menu(uint8_t *framebuffer, const MenuScreen &m);

// One row per grey level, each with a sample of the shadow: the usual-range
// band if `band`, else the previous-day line.
void render_lightness(uint8_t *framebuffer, const uint8_t *levels, int count, int selected,
                      int current_level, bool band, const char *hint);
