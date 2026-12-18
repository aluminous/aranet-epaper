#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "chart.h"
#include "config.h"
#include "epd_driver.h"
#include "firasans.h"
#include "gfx.h"
#include "roboto12.h"

static const int LEFT = 40, RIGHT = 920;
static const int ROW0 = 115, ROW_PITCH = 41;  // first item baseline, spacing

// A pointer up at a button just beyond the top edge, with what it does.
static void button_label(int x, const char *label)
{
    for (int k = 0; k <= 12; k++) hline(x - k, x + k, k, BLACK, 1);
    text(&Roboto12, label, x, 40, 1);
}

static void frame(uint8_t *framebuffer, const char *title, const char *hint, int buttons)
{
    gfx_target(framebuffer);
    memset(framebuffer, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);
    text(&FiraSans, title, LEFT, 58, 0);
    fill_rect(LEFT, 74, RIGHT - LEFT, 2, BLACK);
    if (buttons != BUTTONS_NONE) {
        button_label(BUTTON_NEXT_X, buttons == BUTTONS_MENU ? "next" : "back");
        button_label(BUTTON_SELECT_X, buttons == BUTTONS_MENU ? "select" : "back");
    }
    if (hint) text(&Roboto12, hint, LEFT, 526, 0);
}

// Box around the selected row, with a pointer at its left end.
static void highlight(int baseline)
{
    const int y0 = baseline - 33, y1 = baseline + 9;
    fill_rect(LEFT - 10, y0, RIGHT - LEFT + 20, 2, BLACK);
    fill_rect(LEFT - 10, y1, RIGHT - LEFT + 20, 2, BLACK);
    fill_rect(LEFT - 10, y0, 2, y1 - y0, BLACK);
    fill_rect(RIGHT + 8, y0, 2, y1 - y0 + 2, BLACK);
    for (int k = 0; k <= 10; k++) vline(LEFT + 4 + k, baseline - 21 + k, baseline + 1 - k, BLACK, 1);
}

void render_menu(uint8_t *framebuffer, const MenuScreen &m)
{
    frame(framebuffer, m.title, m.hint, m.buttons);
    for (int i = 0; i < m.count; i++) {
        const int base = ROW0 + i * ROW_PITCH;
        text(&FiraSans, m.items[i], m.selected < 0 ? LEFT : LEFT + 30, base, 0);
    }
    // Last, as the rows are close enough for text to cut into the box.
    if (m.selected >= 0) highlight(ROW0 + m.selected * ROW_PITCH);
}

void render_lightness(uint8_t *framebuffer, const uint8_t *levels, int count, int selected,
                      int current_level, bool band, float line_width, const char *hint)
{
    frame(framebuffer, "Shadow lightness", hint, BUTTONS_MENU);
    for (int i = 0; i < count; i++) {
        const int base = ROW0 + i * ROW_PITCH;
        char buf[32];
        snprintf(buf, sizeof buf, "Level %d%s", levels[i], levels[i] == current_level ? "  (now)" : "");
        text(&FiraSans, buf, LEFT + 30, base, 0);
        // Sample: the grey shadow with a black line crossing it, as on the chart.
        // The grey goes down first so the black line lies on top of it.
        for (int pass = 0; pass < 2; pass++) {
            float px0 = 0, py0 = 0;
            for (int x = 420; x <= 880; x += 4) {
                float t = (x - 420) / 460.0f * 6.2832f;
                float y = base - 11 + (pass ? 13 * sinf(2 * t + 1.3f) * cosf(0.5f * t) : 13 * sinf(2 * t));
                if (x > 420) {
                    if (pass) aa_line(px0, py0, x, y, line_width);
                    else if (band) fill_rect(x - 4, y - 8 < base - 30 ? base - 30 : (int)lroundf(y) - 8, 4, 14,
                                             band_grey(levels[i]));
                    else aa_line(px0, py0, x, y, line_width);
                }
                px0 = x; py0 = y;
            }
            aa_flush(pass ? BLACK : (uint8_t)(levels[i] << 4));
        }
    }
    highlight(ROW0 + selected * ROW_PITCH);
}

void render_splash(uint8_t *framebuffer, const char *const *lines, int count)
{
    gfx_target(framebuffer);
    memset(framebuffer, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);
    // Sunrise: half a sun on the horizon, rays, and an arrow pointing up.
    const float cx = EPD_WIDTH / 2, cy = 260, r = 70;
    for (int y = (int)(cy - r); y <= (int)cy; y++)
        for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
            const float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
            const float c = r + 0.5f - d;  // antialiased rim
            if (c > 0) px(x, y, (uint8_t)(((int)(15 - 15 * (c > 1 ? 1 : c))) << 4));
        }
    for (int i = 1; i <= 7; i++) {  // rays above the horizon
        const float a = 3.14159f * i / 8;
        aa_line(cx + (r + 22) * cosf(a), cy - (r + 22) * sinf(a), cx + (r + 52) * cosf(a), cy - (r + 52) * sinf(a), 6);
    }
    aa_line(cx - 260, cy + 2, cx + 260, cy + 2, 6);  // horizon
    aa_line(cx - 160, cy + 30, cx - 40, cy + 30, 4);   // ground lines
    aa_line(cx + 40, cy + 30, cx + 160, cy + 30, 4);
    aa_line(cx - 90, cy + 54, cx + 90, cy + 54, 4);
    aa_flush(BLACK);
    for (int i = 0; i < count; i++) text(&Roboto12, lines[i], EPD_WIDTH / 2, 410 + i * 26, 1);
}
