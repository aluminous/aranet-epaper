#include "chart.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

#include "epd_driver.h"
#include "gfx.h"
#include "firasans.h"
#include "roboto12.h"
#include "roboto32.h"

// Layout (pixels). Three stacked panels: label + current value on the left,
// 48 hour plot on the right.
static const int PLOT_X0 = 300;
static const int PLOT_X1 = 945;
static const int PLOT_W = PLOT_X1 - PLOT_X0;
static const int PANEL_TOP = 8;
static const int PANEL_PITCH = 170;
static const int PLOT_H = 138;
static const int FOOTER_BASELINE = 522;

// Framebuffer grey values: 0x00 black .. 0xF0 white.
static const uint8_t GRID = 0x70;
static uint8_t shadow_grey;  // from the settings

static uint8_t *fb;

void gfx_target(uint8_t *framebuffer) { fb = framebuffer; }

void px(int x, int y, uint8_t c)
{
    if (x < 0 || x >= EPD_WIDTH || y < 0 || y >= EPD_HEIGHT) return;
    uint8_t *b = &fb[y * (EPD_WIDTH / 2) + x / 2];
    if (x & 1) *b = (*b & 0x0F) | (c & 0xF0);
    else       *b = (*b & 0xF0) | (c >> 4);
}

void hline(int x0, int x1, int y, uint8_t c, int dot_every)
{
    for (int x = x0; x <= x1; x++)
        if (dot_every <= 1 || (x - x0) % dot_every == 0) px(x, y, c);
}

void vline(int x, int y0, int y1, uint8_t c, int dot_every)
{
    for (int y = y0; y <= y1; y++)
        if (dot_every <= 1 || (y - y0) % dot_every == 0) px(x, y, c);
}

uint8_t pget(int x, int y)
{
    if (x < 0 || x >= EPD_WIDTH || y < 0 || y >= EPD_HEIGHT) return WHITE;
    uint8_t b = fb[y * (EPD_WIDTH / 2) + x / 2];
    return (x & 1) ? (b & 0xF0) : (uint8_t)(b << 4);
}

// Antialiased lines. aa_line() marks how much of each pixel a line covers,
// keeping the largest cover where lines overlap, so the joints of a polyline
// are not darker than its middle. aa_flush() then blends the colour in.
static uint8_t *cover;  // one byte per screen pixel, 0..255
static int cx0 = EPD_WIDTH, cy0 = EPD_HEIGHT, cx1 = -1, cy1 = -1;  // area marked so far

void aa_line(float x0, float y0, float x1, float y1, float width)
{
    if (!cover) {
#ifdef ESP_PLATFORM
        cover = (uint8_t *)heap_caps_calloc(EPD_WIDTH * EPD_HEIGHT, 1, MALLOC_CAP_SPIRAM);
#else
        cover = (uint8_t *)calloc(EPD_WIDTH * EPD_HEIGHT, 1);
#endif
        if (!cover) return;
    }
    const float r = width / 2;
    int xa = (int)floorf(fminf(x0, x1) - r - 1), xb = (int)ceilf(fmaxf(x0, x1) + r + 1);
    int ya = (int)floorf(fminf(y0, y1) - r - 1), yb = (int)ceilf(fmaxf(y0, y1) + r + 1);
    if (xa < 0) xa = 0;
    if (ya < 0) ya = 0;
    if (xb >= EPD_WIDTH) xb = EPD_WIDTH - 1;
    if (yb >= EPD_HEIGHT) yb = EPD_HEIGHT - 1;
    if (xa > xb || ya > yb) return;
    if (xa < cx0) cx0 = xa;
    if (ya < cy0) cy0 = ya;
    if (xb > cx1) cx1 = xb;
    if (yb > cy1) cy1 = yb;
    const float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
    for (int y = ya; y <= yb; y++)
        for (int x = xa; x <= xb; x++) {
            // Distance from the pixel's centre to the nearest point of the segment.
            float t = len2 > 0 ? ((x - x0) * dx + (y - y0) * dy) / len2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const float ex = x - (x0 + t * dx), ey = y - (y0 + t * dy);
            float c = r + 0.5f - sqrtf(ex * ex + ey * ey);
            if (c <= 0) continue;
            const uint8_t v = c >= 1 ? 255 : (uint8_t)(c * 255);
            uint8_t &dst = cover[y * EPD_WIDTH + x];
            if (v > dst) dst = v;
        }
}

void aa_flush(uint8_t c)
{
    if (!cover) return;
    for (int y = cy0; y <= cy1; y++)
        for (int x = cx0; x <= cx1; x++) {
            uint8_t &k = cover[y * EPD_WIDTH + x];
            if (!k) continue;
            const int cur = pget(x, y) >> 4, want = c >> 4;
            px(x, y, (uint8_t)(((cur * 255 + (want - cur) * k + 127) / 255) << 4));
            k = 0;
        }
    cx0 = EPD_WIDTH; cy0 = EPD_HEIGHT; cx1 = -1; cy1 = -1;
}

int text_width(const GFXfont *font, const char *s)
{
    int32_t x = 0, y = 0, x1, y1, w, h;
    get_text_bounds(font, s, &x, &y, &x1, &y1, &w, &h, NULL);
    return w;
}

// align: 0 = left, 1 = centre, 2 = right. y is the text baseline.
void text(const GFXfont *font, const char *s, int x, int y, int align)
{
    if (align) x -= text_width(font, s) * align / 2;
    int32_t cx = x, cy = y;
    writeln(font, s, &cx, &cy, fb);
}

void fill_rect(int x, int y, int w, int h, uint8_t c)
{
    for (int j = 0; j < h; j++) hline(x, x + w - 1, y + j, c, 1);
}

// Min/max marker: a small triangle pointing at (x, y) from above (dir = -1)
// or below (dir = +1), with the value beside it on a white patch.
static void draw_marker(int x, int y, int dir, const char *label, int y0, int y1)
{
    const int tip = y + (dir < 0 ? -4 : 5);
    for (int k = 0; k <= 8; k++) hline(x - k * 6 / 8, x + 1 + k * 6 / 8, tip + dir * k, BLACK, 1);
    const int w = text_width(&Roboto12, label);
    const int tx = x + 12 + w <= PLOT_X1 ? x + 12 : x - 10 - w;
    // Text sits on the far side of the triangle from the line, so its white
    // patch does not cut into the curve; kept inside the panel's own space.
    int base = dir < 0 ? tip - 2 : tip + 16;
    if (base < y0 + 2) base = y0 + 2;
    if (base > y1 + 13) base = y1 + 13;
    fill_rect(tx - 2, base - 14, w + 4, 15, 0xF0);
    text(&Roboto12, label, tx, base, 0);
}

// --- Icons -----------------------------------------------------------------
// Each icon is a yes/no shape function over a 36x36 box, drawn with 4x4
// supersampling so the edges come out in smooth greys.
typedef bool (*ShapeFn)(float x, float y);
static const int ICON = 36;

static void draw_icon(int x0, int y0, ShapeFn inside)
{
    for (int iy = 0; iy < ICON; iy++)
        for (int ix = 0; ix < ICON; ix++) {
            int n = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++)
                    if (inside(ix + (sx + 0.5f) / 4, iy + (sy + 0.5f) / 4)) n++;
            if (n) px(x0 + ix, y0 + iy, (uint8_t)((15 - n * 15 / 16) << 4));
        }
}

static bool in_circle(float x, float y, float cx, float cy, float r)
{
    return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r;
}

// s shrinks the shape inwards, to cut an outline out of a solid.
static bool cloud_body(float x, float y, float s)
{
    return in_circle(x, y, 10.5f, 23, 7.5f - s) || in_circle(x, y, 19, 15.5f, 10 - s) ||
           in_circle(x, y, 27, 22.5f, 8 - s) || (x >= 10.5f && x <= 27 && y >= 20 && y <= 30.5f - s);
}
static bool icon_cloud(float x, float y) { return cloud_body(x, y, 0) && !cloud_body(x, y, 3.0f); }

static bool thermo_body(float x, float y, float s)
{
    return (fabsf(x - 18) <= 4.5f - s && y >= 7.5f && y <= 26) || in_circle(x, y, 18, 7.5f, 4.5f - s) ||
           in_circle(x, y, 18, 27, 8 - s);
}
static bool icon_thermometer(float x, float y)
{
    return (thermo_body(x, y, 0) && !thermo_body(x, y, 2.4f)) || in_circle(x, y, 18, 27, 3.6f) ||
           (fabsf(x - 18) <= 1.4f && y >= 14 && y <= 27);
}

static bool drop_body(float x, float y)
{
    if (in_circle(x, y, 18, 23, 11)) return true;
    if (y < 2 || y > 23) return false;
    return fabsf(x - 18) <= 11 * powf((y - 2) / 21, 1.25f);
}
static bool icon_drop(float x, float y)
{
    return drop_body(x, y) && !drop_body(18 + (x - 18) / 0.66f, 22 + (y - 22) / 0.66f);
}

// Small battery outline, filled to pct (negative = unknown, left empty).
static void draw_battery(int x, int y, int pct)
{
    const int w = 26, h = 14;
    fill_rect(x, y, w, h, BLACK);
    fill_rect(x + 2, y + 2, w - 4, h - 4, 0xF0);
    fill_rect(x + w, y + 4, 3, h - 8, BLACK);
    if (pct > 100) pct = 100;
    if (pct > 0) fill_rect(x + 4, y + 4, 1 + (w - 9) * pct / 100, h - 8, BLACK);
}

enum Series { CO2, TEMP, HUM, ABS_HUM, DEW };

static float shown_temp(float c) { return USE_FAHRENHEIT ? c * 9 / 5 + 32 : c; }

// Water vapour in g/m3 from temperature (C) and relative humidity (%):
// Magnus formula for the saturation pressure, then the ideal gas law.
static float absolute_humidity(float c, float rh)
{
    return 2.1674f * rh * 6.112f * expf(17.62f * c / (243.12f + c)) / (273.15f + c);
}

// Dew point in C: the Magnus formula the other way round.
static float dew_point(float c, float rh)
{
    float g = logf((rh < 1 ? 1 : rh) / 100) + 17.62f * c / (243.12f + c);
    return 243.12f * g / (17.62f - g);
}

static float value_at(const History &h, int i, Series s)
{
    int k = hist_slot(h, i);
    if (h.co2[k] == CO2_MISSING) return NAN;
    switch (s) {
    case CO2: return h.co2[k];
    case HUM: return h.hum[k];
    case ABS_HUM: return absolute_humidity(h.temp20[k] / 20.0f, h.hum[k]);
    case DEW: return shown_temp(dew_point(h.temp20[k] / 20.0f, h.hum[k]));
    default: return shown_temp(h.temp20[k] / 20.0f);
    }
}

// The usual range at each sample's time of day, from the USUAL_DAYS before it.
// Samples sit on a clock-aligned grid, so "a day earlier" is a fixed distance.
static const int DAY_BINS = 24 * 3600 / BIN_SECONDS;
static const int BAND_MAX = 2 * DAY_BINS;  // the widest view
static float band_lo[BAND_MAX], band_hi[BAND_MAX];  // NAN where there are too few days

static void usual_range(const History &h, Series s, int first)
{
    const int around = USUAL_AROUND_MINUTES * 60 / BIN_SECONDS;
    int n[USUAL_DAYS + 1] = {};  // per earlier day, so that days with data can be counted
    double sum = 0, sum2 = 0;
    auto add = [&](int d, int i, int sign) {
        if (i < 0) return;
        float v = value_at(h, i, s);
        if (isnan(v)) return;
        n[d] += sign;
        sum += sign * (double)v;
        sum2 += sign * (double)v * v;
    };
    for (int i = first; i < h.count; i++) {
        int total = 0, days = 0;
        for (int d = 1; d <= USUAL_DAYS; d++) {
            const int c = i - d * DAY_BINS;
            if (i == first) {
                for (int k = c - around; k <= c + around; k++) add(d, k, 1);
            } else {  // slide the window along by one
                add(d, c + around, 1);
                add(d, c - around - 1, -1);
            }
            total += n[d];
            days += n[d] > 0;
        }
        float &lo = band_lo[i - first], &hi = band_hi[i - first];
        lo = hi = NAN;
        if (days < USUAL_MIN_DAYS) continue;
        double mean = sum / total, var = sum2 / total - mean * mean;
        double dev = USUAL_SDS * sqrt(var > 0 ? var : 0);
        lo = mean - dev;
        hi = mean + dev;
    }
}

// Round the range out to 1/2/5 x 10^n steps, aiming for about three intervals.
static void nice_scale(float mn, float mx, float min_span, float &lo, float &hi, float &step)
{
    if (mx - mn < min_span) {
        float c = (mx + mn) / 2;
        mn = c - min_span / 2;
        mx = c + min_span / 2;
    }
    float raw = (mx - mn) / 3;
    float mag = powf(10, floorf(log10f(raw)));
    float n = raw / mag;
    step = (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * mag;
    lo = floorf(mn / step) * step;
    hi = ceilf(mx / step) * step;
}

struct PanelSpec {
    Series      series;
    ShapeFn     icon;
    const char *title;
    const char *value_fmt;
    float       min_span;   // smallest y range to show
    float       floor, ceil; // hard limits for the axis
    float       empty_lo, empty_hi; // range before any data exists
};

static void draw_panel(const History &h, const PanelSpec &p, int top, int view, const Status &st)
{
    const int first = h.count > view ? h.count - view : 0;
    const int y0 = top + 8, y1 = y0 + PLOT_H;

    // In views of 24 h or less, the same hours of the day before are drawn
    // behind in grey.
    const int day = 24 * 3600 / BIN_SECONDS;
    const bool shadow = st.shadow == SHADOW_DAY && view <= day && view + day <= HIST_BINS && h.count > day;
    const bool band = st.shadow == SHADOW_USUAL && view <= BAND_MAX;
    const int shadow_end = h.count - day;
    const int shadow_first = shadow_end > view ? shadow_end - view : 0;

    float mn = INFINITY, mx = -INFINITY, latest = NAN;
    int i_min = -1, i_max = -1;
    for (int i = first; i < h.count; i++) {
        float v = value_at(h, i, p.series);
        if (isnan(v)) continue;
        if (v < mn) { mn = v; i_min = i; }
        if (v > mx) { mx = v; i_max = i; }
        latest = v;
    }
    const float cur_min = mn, cur_max = mx;
    if (shadow)  // keep the grey trace on the scale too
        for (int i = shadow_first; i < shadow_end; i++) {
            float v = value_at(h, i, p.series);
            if (isnan(v)) continue;
            if (v < mn) mn = v;
            if (v > mx) mx = v;
        }
    if (band) {
        usual_range(h, p.series, first);
        for (int i = 0; i < h.count - first; i++) {
            if (isnan(band_lo[i])) continue;
            if (band_lo[i] < mn) mn = band_lo[i];
            if (band_hi[i] > mx) mx = band_hi[i];
        }
    }
    if (isnan(latest)) { mn = p.empty_lo; mx = p.empty_hi; }

    float lo, hi, step;
    nice_scale(mn, mx, p.min_span, lo, hi, step);
    if (lo < p.floor) lo = p.floor;
    if (hi > p.ceil) hi = p.ceil;

    // Label and current value
    draw_icon(12, top + 9, p.icon);
    text(&FiraSans, p.title, 12 + ICON + 8, top + 40, 0);
    char buf[24];
    if (isnan(latest)) snprintf(buf, sizeof buf, "--");
    else snprintf(buf, sizeof buf, p.value_fmt, latest);
    text(&Roboto32, buf, 12, top + 100, 0);

    // Outdoor value from the weather service, under the indoor one
    if (st.out_valid) {
        const int by = top + 128;
        if (p.series == CO2) {
            snprintf(buf, sizeof buf, "PM2.5 %u   PM10 %u", st.out_pm25, st.out_pm10);
            text(&Roboto12, buf, 12, by, 0);
        } else if (p.series == TEMP || p.series == DEW) {
            float t = st.out_temp10 / 10.0f;
            if (p.series == DEW) t = dew_point(t, st.out_hum);
            snprintf(buf, sizeof buf, "Outside %.1f", shown_temp(t));
            int x = 12 + text_width(&Roboto12, buf) + 6;
            text(&Roboto12, buf, 12, by, 0);
            for (int a = 0; a < 32; a++) {  // degree ring; this font has no such glyph
                float r = a * 6.2832f / 32;
                px(x + (int)lroundf(3 * cosf(r)), by - 14 + (int)lroundf(3 * sinf(r)), BLACK);
                px(x + (int)lroundf(2.2f * cosf(r)), by - 14 + (int)lroundf(2.2f * sinf(r)), BLACK);
            }
            text(&Roboto12, USE_FAHRENHEIT ? "F" : "C", x + 6, by, 0);
        } else {
            if (p.series == ABS_HUM) snprintf(buf, sizeof buf, "Outside %.1f", absolute_humidity(st.out_temp10 / 10.0f, st.out_hum));
            else snprintf(buf, sizeof buf, "Outside %u%%", st.out_hum);
            text(&Roboto12, buf, 12, by, 0);
        }
    }

    // Usual range, shaded, under everything else. Each sample fills the
    // columns from the previous one's up to its own.
    if (band) {
        int prev_x = -1;
        for (int i = 0; i < h.count - first; i++) {
            if (isnan(band_lo[i])) { prev_x = -1; continue; }
            const int x = PLOT_X0 + (view - h.count + first + i) * PLOT_W / (view - 1);
            const float a = band_lo[i] < lo ? lo : band_lo[i], b = band_hi[i] > hi ? hi : band_hi[i];
            const int ya = y1 - (int)lroundf((a - lo) / (hi - lo) * PLOT_H);
            const int yb = y1 - (int)lroundf((b - lo) / (hi - lo) * PLOT_H);
            for (int c = prev_x < 0 ? x : prev_x + 1; c <= x; c++) vline(c, yb, ya, band_grey(st.shadow_level), 1);
            prev_x = x;
        }
    }

    // Horizontal grid and y labels
    for (float t = lo; t <= hi + step / 100; t += step) {
        int y = y1 - (int)lroundf((t - lo) / (hi - lo) * PLOT_H);
        hline(PLOT_X0, PLOT_X1, y, GRID, t == lo ? 1 : 3);
        snprintf(buf, sizeof buf, step < 1 ? "%.1f" : "%.0f", t);
        text(&Roboto12, buf, PLOT_X0 - 10, y + 8, 2);
    }
    // Vertical grid at quarters of the time range
    for (int k = 0; k <= 4; k++) {
        int x = PLOT_X0 + PLOT_W * k / 4;
        vline(x, y0, y1, GRID, (k == 0 || k == 4) ? 1 : 3);
    }

    // Data, newest sample at the right edge. Pass 0 is the grey previous day
    // (shifted 24 h to the right), pass 1 the current range.
    int min_x = 0, min_y = 0, max_x = 0, max_y = 0;
    for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
        const int from = pass ? first : shadow_first, to = pass ? h.count : shadow_end;
        const int shift = pass ? 0 : day;
        const float width = st.line_width2 / 2.0f;
        bool have_prev = false;
        float prev_x = 0, prev_y = 0;
        for (int i = from; i < to; i++) {
            float v = value_at(h, i, p.series);
            if (isnan(v)) { have_prev = false; continue; }
            if (v < lo) v = lo;
            if (v > hi) v = hi;
            const float x = PLOT_X0 + (view - h.count + i + shift) * (float)PLOT_W / (view - 1);
            const float y = y1 - (v - lo) / (hi - lo) * PLOT_H;
            aa_line(have_prev ? prev_x : x, have_prev ? prev_y : y, x, y, width);
            prev_x = x; prev_y = y; have_prev = true;
            if (pass && i == i_min) { min_x = (int)lroundf(x); min_y = (int)lroundf(y); }
            if (pass && i == i_max) { max_x = (int)lroundf(x); max_y = (int)lroundf(y); }
        }
        aa_flush(pass ? BLACK : shadow_grey);
    }

    // Highest and lowest value in the range shown
    if (i_max >= 0 && cur_max > cur_min) {
        snprintf(buf, sizeof buf, p.value_fmt, cur_max);
        draw_marker(max_x, max_y, -1, buf, y0, y1);
        snprintf(buf, sizeof buf, p.value_fmt, cur_min);
        draw_marker(min_x, min_y, +1, buf, y0, y1);
    }
}

// Rough state of charge from the resting voltage of a single LiPo cell.
// Returns -1 when no plausible battery voltage is present.
static int lipo_percent(float v)
{
    static const struct { float v; int pct; } curve[] = {
        { 4.20f, 100 }, { 4.06f, 90 }, { 3.98f, 80 }, { 3.92f, 70 }, { 3.87f, 60 }, { 3.82f, 50 },
        { 3.79f, 40 },  { 3.77f, 30 }, { 3.74f, 20 }, { 3.68f, 10 }, { 3.45f, 5 },  { 3.30f, 0 },
    };
    const int n = sizeof curve / sizeof curve[0];
    if (v < 2.5f) return -1;
    if (v >= curve[0].v) return 100;
    for (int i = 1; i < n; i++)
        if (v >= curve[i].v)
            return curve[i].pct + (int)lroundf((v - curve[i].v) / (curve[i - 1].v - curve[i].v) *
                                               (curve[i - 1].pct - curve[i].pct));
    return 0;
}

void render_dashboard(uint8_t *framebuffer, const History &h, const Status &st)
{
    fb = framebuffer;
    shadow_grey = (uint8_t)((st.shadow_level > 14 ? 14 : st.shadow_level) << 4);
    int view = st.view_bins;
    if (view < 2 || view > HIST_BINS) view = HIST_BINS;
    memset(fb, 0xFF, EPD_WIDTH * EPD_HEIGHT / 2);

    static const PanelSpec panels[] = {
        { CO2, icon_cloud, "CO2 ppm", "%.0f", 200, 0, 10000, 400, 1000 },
#if USE_FAHRENHEIT
        { TEMP, icon_thermometer, "Temp \xC2\xB0""F", "%.1f", 4, -40, 212, 64, 76 },
#else
        { TEMP, icon_thermometer, "Temp \xC2\xB0""C", "%.1f", 2, -40, 100, 18, 24 },
#endif
        { HUM, icon_drop, "Humidity", "%.0f%%", 10, 0, 100, 30, 60 },
        { ABS_HUM, icon_drop, "AH g/m\xC2\xB3", "%.1f", 2, 0, 100, 5, 15 },
#if USE_FAHRENHEIT
        { DEW, icon_drop, "Dew pt \xC2\xB0""F", "%.1f", 4, -112, 212, 40, 60 },
#else
        { DEW, icon_drop, "Dew pt \xC2\xB0""C", "%.1f", 2, -80, 100, 5, 15 },
#endif
    };
    for (int i = 0; i < 3; i++)
        draw_panel(h, panels[i == 2 ? 2 + st.humidity % 3 : i], PANEL_TOP + i * PANEL_PITCH, view, st);

    // Time axis under the last panel
    const float hours = view * BIN_SECONDS / 3600.0f;
    for (int k = 0; k <= 4; k++) {
        char buf[12];
        if (st.clock_min >= 0) {  // clock times when the time is known
            const int m = ((st.clock_min - (int)lroundf(hours * 60 * (4 - k) / 4)) % 1440 + 1440) % 1440;
            snprintf(buf, sizeof buf, "%02d:%02d", m / 60, m % 60);
        } else if (k == 4) snprintf(buf, sizeof buf, "now");
        else snprintf(buf, sizeof buf, "-%gh", hours * (4 - k) / 4);
        text(&Roboto12, buf, PLOT_X0 + PLOT_W * k / 4, FOOTER_BASELINE, k == 0 ? 0 : k == 4 ? 2 : 1);
    }

    // Batteries, bottom left
    char buf[40];
    if (st.have_reading) snprintf(buf, sizeof buf, "Sensor %d%%", st.sensor_battery);
    else snprintf(buf, sizeof buf, "Sensor: no signal x%d", st.misses);
    draw_battery(12, FOOTER_BASELINE - 22 - 15, st.have_reading ? st.sensor_battery : -1);
    text(&Roboto12, buf, 50, FOOTER_BASELINE - 22, 0);

    int pct = lipo_percent(st.display_volts);
    if (pct < 0) snprintf(buf, sizeof buf, "Board --");
    else snprintf(buf, sizeof buf, "Board %d%%", pct);
    draw_battery(12, FOOTER_BASELINE - 15, pct);
    text(&Roboto12, buf, 50, FOOTER_BASELINE, 0);
}
