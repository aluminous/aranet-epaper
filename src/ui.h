#pragma once
// Menu screens, drawn into the same kind of framebuffer as the chart.
#include <stdint.h>

// What the buttons do on a screen, shown at the top edge next to each button.
enum { BUTTONS_NONE, BUTTONS_MENU /* next, select */, BUTTONS_BACK /* back, back */ };

struct MenuScreen {
    const char *title;
    const char *items[10];
    int         count;
    int         selected;  // -1 = plain page of text, nothing highlighted
    const char *hint;      // bottom line
    uint8_t     buttons;   // BUTTONS_...
};
void render_menu(uint8_t *framebuffer, const MenuScreen &m);

// One row per grey level, each with a sample of the shadow: the usual-range
// band if `band`, else the previous-day line, drawn line_width pixels wide.
void render_lightness(uint8_t *framebuffer, const uint8_t *levels, int count, int selected,
                      int current_level, bool band, float line_width, const char *hint);

// Shown first after a reset or power-up: a sunrise and some build details.
void render_splash(uint8_t *framebuffer, const char *const *lines, int count);
