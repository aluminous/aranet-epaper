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
    int samples = argc > 1 ? atoi(argv[1]) : 576;
    static History h;
    hist_reset(h);
    for (int i = 0; i < samples; i++) {
        float t = i / 288.0f * 2 * M_PI;  // one cycle per day
        Reading r = {};
        float d = sinf(i / 576.0f);  // slow drift, so consecutive days differ
        float co2 = 800 + 250 * sinf(t) + 100 * sinf(7 * t) + rand() % 30 + 150 * d * sinf(5.3f * t);
        r.co2 = co2 > 430 ? co2 : 430;
        r.temp20 = (21.0f + 1.8f * sinf(t - 1) + 0.8f * d) * 20;
        r.humidity = 44 + 6 * cosf(t) + 5 * d;
        bool gap = i > 200 && i < 230;  // simulated loss of signal
        hist_append(h, gap ? nullptr : &r);
    }
    int view_hours = argc > 2 ? atoi(argv[2]) : 48;
    Status st = { samples > 0, 87, samples > 0 ? 0 : 3, 3.9f, (uint16_t)(view_hours * 3600 / BIN_SECONDS),
                  SHADOW_DAY, 10, 4, HUMIDITY_RELATIVE, 14 * 60 + 5, true, 49, 75, 35, 36 };

    for (int i = 4; i < argc; i++) {  // chart options
        if (!strcmp(argv[i], "usual")) st.shadow = SHADOW_USUAL;
        if (!strcmp(argv[i], "off")) st.shadow = SHADOW_OFF;
        if (!strcmp(argv[i], "abs")) st.humidity = HUMIDITY_ABSOLUTE;
        if (!strcmp(argv[i], "dew")) st.humidity = HUMIDITY_DEW_POINT;
        if (!strncmp(argv[i], "w=", 2)) st.line_width2 = (uint8_t)lroundf(atof(argv[i] + 2) * 2);
    }

    static uint8_t fb[EPD_WIDTH * EPD_HEIGHT / 2];
    const char *screen = argc > 3 ? argv[3] : "chart";
    const char *hint = "Hold either button to go back to the chart";
    if (!strcmp(screen, "menu")) {
        MenuScreen m = { "Menu", { "Back to chart", "Shadow: usual range for the time of day", "Shadow lightness: level 10",
                                   "Line thickness: 2 px",
                                   "Humidity: dew point (\xC2\xB0""C)",
                                   "Wi-Fi: HomeNetwork", "Outdoor weather: on", "Weather interval: 30 min",
                                   "Connection info", "Build info" }, 10, 9, hint, BUTTONS_MENU };
        render_menu(fb, m);
    } else if (!strcmp(screen, "light")) {
        const uint8_t levels[] = { 6, 7, 8, 9, 10, 11, 12 };
        render_lightness(fb, levels, 7, 4, 10, st.shadow == SHADOW_USUAL, st.line_width2 / 2.0f, hint);
    } else if (!strcmp(screen, "splash")) {
        const char *lines[] = { "Aranet4 e-paper display", "Firmware built Dec 18 2026 10:12:00, ESP-IDF v4.4.7",
                                "Started by: voltage dip (brownout, reason 9)" };
        render_splash(fb, lines, 3);
    } else if (!strcmp(screen, "info")) {
        MenuScreen m = { "Connection info", { "Wi-Fi: HomeNetwork", "Last connection: ok, 192.168.0.23, -61 dBm",
                                              "Clock: 2026-12-13 14:05, synced 3 h ago", "Weather: updated 12 min ago",
                                              "Location: Songpa-gu, Seoul (Open-Meteo)", "Sensor: aa:bb:cc:dd:ee:ff" },
                         6, -1, hint, BUTTONS_BACK };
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
