#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "chart.h"
#include "epd_driver.h"
#include "firasans.h"
#include "gfx.h"
#include "roboto12.h"

static const int LEFT = 40, RIGHT = 920;
static const int ROW0 = 118, ROW_PITCH = 46;  // first item baseline, spacing

static void frame(uint8_t *framebuffer, const char *title, const char *hint)
{
    gfx_target(framebuffer);
    memset(framebuffer, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);
    text(&FiraSans, title, LEFT, 58, 0);
    fill_rect(LEFT, 74, RIGHT - LEFT, 2, BLACK);
    if (hint) text(&Roboto12, hint, LEFT, 526, 0);
}

// Box around the selected row, with a pointer at its left end.
static void highlight(int baseline)
{
    const int y0 = baseline - 35, y1 = baseline + 11;
    fill_rect(LEFT - 10, y0, RIGHT - LEFT + 20, 2, BLACK);
    fill_rect(LEFT - 10, y1, RIGHT - LEFT + 20, 2, BLACK);
    fill_rect(LEFT - 10, y0, 2, y1 - y0, BLACK);
    fill_rect(RIGHT + 8, y0, 2, y1 - y0 + 2, BLACK);
    for (int k = 0; k <= 10; k++) vline(LEFT + 4 + k, baseline - 21 + k, baseline + 1 - k, BLACK, 1);
}

void render_menu(uint8_t *framebuffer, const MenuScreen &m)
{
    frame(framebuffer, m.title, m.hint);
    for (int i = 0; i < m.count; i++) {
        const int base = ROW0 + i * ROW_PITCH;
        text(&FiraSans, m.items[i], m.selected < 0 ? LEFT : LEFT + 30, base, 0);
    }
    // Last, as the rows are close enough for text to cut into the box.
    if (m.selected >= 0) highlight(ROW0 + m.selected * ROW_PITCH);
}

void render_lightness(uint8_t *framebuffer, const uint8_t *levels, int count, int selected,
                      int current_level, bool band, const char *hint)
{
    frame(framebuffer, "Shadow lightness", hint);
    for (int i = 0; i < count; i++) {
        const int base = ROW0 + i * ROW_PITCH;
        char buf[32];
        snprintf(buf, sizeof buf, "Level %d%s", levels[i], levels[i] == current_level ? "  (now)" : "");
        text(&FiraSans, buf, LEFT + 30, base, 0);
        // Sample: the grey shadow with a black line crossing it, as on the chart.
        int px0 = 0, py0 = 0, qx0 = 0, qy0 = 0;
        for (int x = 420; x <= 880; x += 4) {
            float t = (x - 420) / 460.0f * 6.2832f;
            int gy = base - 11 + (int)lroundf(13 * sinf(2 * t));
            int by = base - 11 + (int)lroundf(13 * sinf(2 * t + 1.3f) * cosf(0.5f * t));
            if (x > 420) {
                if (band) fill_rect(x - 4, gy - 8 < base - 30 ? base - 30 : gy - 8, 4, 14, band_grey(levels[i]));
                else thick_line(px0, py0, x, gy, (uint8_t)(levels[i] << 4));
                thick_line(qx0, qy0, x, by, BLACK);
            }
            px0 = x; py0 = gy; qx0 = x; qy0 = by;
        }
    }
    highlight(ROW0 + selected * ROW_PITCH);
}
