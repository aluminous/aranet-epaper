// Renders the dashboard on a computer with made-up data, so the layout can be
// checked without flashing. Run tools/preview.sh; it writes preview.png.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

#include "chart.h"
#include "ui.h"
#include "epd_driver.h"

// font.c links against these but never calls them when given a framebuffer.
extern "C" void epd_draw_hline(int32_t, int32_t, int32_t, uint8_t, uint8_t *) {}
extern "C" void epd_draw_image(Rect_t, uint8_t *, DrawMode_t) {}

int main(int argc, char **argv)
{
    int samples = argc > 1 ? atoi(argv[1]) : HIST_BINS;
    static History h;
    hist_reset(h);
    for (int i = 0; i < samples; i++) {
        float t = i / 288.0f * 2 * M_PI;  // one cycle per day
        Reading r = {};
        float d = i / 576.0f;  // slow drift, so consecutive days differ
        r.co2 = 650 + 350 * sinf(t) + 150 * sinf(7 * t) + rand() % 30 + 250 * d * sinf(5.3f * t);
        r.temp20 = (21.0f + 1.8f * sinf(t - 1) + 0.8f * d) * 20;
        r.humidity = 44 + 6 * cosf(t) + 5 * d;
        bool gap = i > 200 && i < 230;  // simulated loss of signal
        hist_append(h, gap ? nullptr : &r);
    }
    int view_hours = argc > 2 ? atoi(argv[2]) : 48;
    Status st = { samples > 0, 87, samples > 0 ? 0 : 3, 3.9f, (uint16_t)(view_hours * 3600 / BIN_SECONDS),
                  true, 10, 14 * 60 + 5, true, 49, 75, 35, 36 };

    static uint8_t fb[EPD_WIDTH * EPD_HEIGHT / 2];
    const char *screen = argc > 3 ? argv[3] : "chart";
    const char *hint = "SENSOR_VN: next       STR_IO0: select       hold either: back to chart";
    if (!strcmp(screen, "menu")) {
        MenuScreen m = { "Menu", { "Back to chart", "Previous-day trace: on", "Trace lightness: level 10",
                                   "Wi-Fi: HomeNetwork", "Outdoor weather: on", "Weather interval: 30 min",
                                   "Connection info", "Build info" }, 8, 0, hint };
        render_menu(fb, m);
    } else if (!strcmp(screen, "light")) {
        const uint8_t levels[] = { 6, 7, 8, 9, 10, 11, 12 };
        render_lightness(fb, levels, 7, 4, 10, hint);
    } else if (!strcmp(screen, "info")) {
        MenuScreen m = { "Connection info", { "Wi-Fi: HomeNetwork", "Last connection: ok, 192.168.0.23, -61 dBm",
                                              "Clock: 2026-12-13 14:05, synced 3 h ago", "Weather: updated 12 min ago",
                                              "Location: Songpa-gu, Seoul (Open-Meteo)", "Sensor: aa:bb:cc:dd:ee:ff" },
                         6, -1, "Press a button to go back" };
        render_menu(fb, m);
    } else {
        render_dashboard(fb, h, st);
    }

    printf("P5\n%d %d\n255\n", EPD_WIDTH, EPD_HEIGHT);
    for (int y = 0; y < EPD_HEIGHT; y++)
        for (int x = 0; x < EPD_WIDTH; x++) {
            uint8_t b = fb[y * (EPD_WIDTH / 2) + x / 2];
            putchar(((x & 1) ? b >> 4 : b & 0x0F) * 17);
        }
    return 0;
}
