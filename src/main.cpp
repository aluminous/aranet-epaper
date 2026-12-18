// Aranet4 -> LilyGo T5 4.7" e-paper (ESP32-S3)
//
// Every BIN_SECONDS the board wakes from deep sleep, listens passively for
// the Aranet4's Smart Home broadcast, stores one sample, redraws the charts
// and goes back to sleep. On external power it also wakes whenever the sensor
// has a new measurement and refreshes the newest point.
//
// Buttons: the BOOT button (IO0, "STR_IO0") cycles the time range; the user
// button (IO21, "SENSOR_VN") opens the menu. In the menu the user button
// moves to the next line, the BOOT button selects, and holding either one
// goes straight back to the chart.
//
// With a Wi-Fi network set up from the menu, the board also syncs its clock
// and fetches outdoor temperature, humidity and particulates from Open-Meteo.

#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <soc/usb_serial_jtag_struct.h>
#include <sys/time.h>

#include "aranet.h"
#include "chart.h"
#include "config.h"
#include "epd_driver.h"
#include "net.h"
#include "store.h"
#include "ui.h"

static const int64_t SEC = 1000000LL;
static const char *HIST_DIR = "/littlefs/h";  // LittleFS is mounted at /littlefs

// Settings changed from the menu; kept in flash (NVS), cached across sleep.
struct Config {
    uint8_t shadow;        // SHADOW_OFF, SHADOW_DAY, SHADOW_USUAL
    uint8_t shadow_level;  // its grey, 0 black .. 14
    uint8_t line_width2;   // chart lines, in half pixels
    uint8_t humidity;      // HUMIDITY_RELATIVE, HUMIDITY_ABSOLUTE, HUMIDITY_DEW_POINT
    char    ssid[33];
    char    pass[65];
    uint8_t weather_mode;     // WX_OFF, WX_ON, WX_POWERED
    uint8_t weather_minutes;  // 30, 60 or 120
};
static const char *SHADOW_NAMES[] = { "off", "-24h", "usual range for the time of day" };
static const char *HUMIDITY_NAMES[] = { "relative (%)", "absolute (g/m\xC2\xB3)",
                                        USE_FAHRENHEIT ? "dew point (\xC2\xB0""F)" : "dew point (\xC2\xB0""C)" };
// Chart line thickness choices, in half pixels: 1, 1.5, 2, 2.5, 3 and 4 px.
static const uint8_t LINE_WIDTHS2[] = { 2, 3, 4, 5, 6, 8 };
enum { WX_OFF, WX_ON, WX_POWERED };
static const char *WX_NAMES[] = { "off", "on", "only on external power" };

// Survive deep sleep (but not a reset or power loss).
RTC_DATA_ATTR static uint16_t rtc_misses = 0;
RTC_DATA_ATTR static uint8_t rtc_sensor_battery = 0;
RTC_DATA_ATTR static char rtc_sensor_addr[18] = "";
// What is on the panel right now, so it can be erased without a full clear.
RTC_DATA_ATTR static bool rtc_screen_valid = false;
RTC_DATA_ATTR static int64_t rtc_last_full_us = 0;
RTC_DATA_ATTR static Status rtc_shown_status;
// Time range selected with the button, and when things are next due.
RTC_DATA_ATTR static uint8_t rtc_view = 1;  // index into VIEW_HOURS: 24 h after a reset
RTC_DATA_ATTR static int64_t rtc_next_sample_us = 0;
RTC_DATA_ATTR static int64_t rtc_next_refresh_us = 0;
RTC_DATA_ATTR static Config cfg;
RTC_DATA_ATTR static bool rtc_cfg_loaded = false;
// Sample number N belongs to clock interval N + hist_base (each BIN_SECONDS
// long, counted from 1970). -1 = not known yet. Also kept in flash.
RTC_DATA_ATTR static int32_t rtc_hist_base = -1;
// Wi-Fi extras
RTC_DATA_ATTR static bool rtc_time_valid = false;     // the clock shows real time
RTC_DATA_ATTR static int64_t rtc_time_synced_us = 0;  // last network sync, 0 = never
RTC_DATA_ATTR static int64_t rtc_next_net_us = 0;     // next weather fetch
RTC_DATA_ATTR static int64_t rtc_next_sync_us = 0;    // next clock sync
RTC_DATA_ATTR static Weather rtc_weather;
RTC_DATA_ATTR static int64_t rtc_weather_us = 0;      // when it was fetched
RTC_DATA_ATTR static NetInfo rtc_net;
RTC_DATA_ATTR static uint8_t rtc_net_result = 0;      // 0 never tried, 1 ok, 2 could not join, 3 no weather

static const uint16_t VIEW_HOURS[] = { 48, 24, 12, 6 };
static const int VIEW_COUNT = sizeof VIEW_HOURS / sizeof VIEW_HOURS[0];
static const gpio_num_t BTN_NEXT = (gpio_num_t)BUTTON_1;  // user button: menu / next
static const gpio_num_t BTN_SELECT = GPIO_NUM_0;          // BOOT button: zoom / select
// What the buttons do is shown next to them at the top edge; this goes at the bottom.
static const char *HINT = "Hold either button to go back to the chart";
static const char *HINT_PAGE = HINT;
static const uint32_t LONG_PRESS_MS = 700;

// Wall-clock microseconds; keeps counting through deep sleep.
static int64_t now_us()
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000000LL + tv.tv_usec;
}

static int64_t woke_us;

// When the clock is set it jumps; move every stored time by the same amount
// so that the schedule is unaffected.
static void shift_times(int64_t delta)
{
    for (int64_t *t : { &woke_us, &rtc_last_full_us, &rtc_next_sample_us, &rtc_next_refresh_us,
                        &rtc_time_synced_us, &rtc_next_net_us, &rtc_next_sync_us, &rtc_weather_us })
        if (*t) *t += delta;
}

static void set_clock(int64_t new_us)
{
    int64_t delta = new_us - now_us();
    struct timeval tv = { (time_t)(new_us / SEC), (suseconds_t)(new_us % SEC) };
    settimeofday(&tv, NULL);
    shift_times(delta);
}

// --- Settings ------------------------------------------------------------------
static void config_load()
{
    if (rtc_cfg_loaded) return;
    memset(&cfg, 0, sizeof cfg);
    cfg.shadow = SHADOW_DAY;
    cfg.shadow_level = 10;
    cfg.line_width2 = 4;
    cfg.weather_mode = WX_ON;
    cfg.weather_minutes = WEATHER_MINUTES;
    Preferences p;
    if (p.begin("aranet", true)) {
        cfg.shadow = p.getUChar("trace_on", SHADOW_DAY) % 3;  // key from when this was on/off
        cfg.shadow_level = p.getUChar("trace_lvl", 10);
        cfg.line_width2 = p.getUChar("line_w2", 4);
        cfg.humidity = p.getUChar("abs_hum", HUMIDITY_RELATIVE) % 3;  // key from when this was on/off
        p.getString("ssid", cfg.ssid, sizeof cfg.ssid);
        p.getString("pass", cfg.pass, sizeof cfg.pass);
        rtc_hist_base = p.getInt("hist_base", -1);
        cfg.weather_mode = p.getUChar("wx_mode", WX_ON) % 3;
        cfg.weather_minutes = p.getUChar("wx_min", WEATHER_MINUTES);
        p.end();
    }
    rtc_cfg_loaded = true;
}

static void config_save()
{
    Preferences p;
    if (!p.begin("aranet", false)) return;
    p.putUChar("trace_on", cfg.shadow);
    p.putUChar("abs_hum", cfg.humidity);
    p.putUChar("line_w2", cfg.line_width2);
    p.putUChar("trace_lvl", cfg.shadow_level);
    p.putString("ssid", cfg.ssid);
    p.putString("pass", cfg.pass);
    p.putUChar("wx_mode", cfg.weather_mode);
    p.putUChar("wx_min", cfg.weather_minutes);
    p.end();
}

// --- History -------------------------------------------------------------------
static History hist;

static void history_load()
{
    hist_reset(hist);
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS mount failed");
        return;
    }
    if (!store_load(HIST_DIR, hist)) Serial.println("History folder unusable");
}

// The clock interval this wake-up belongs to: the one starting nearest to it,
// as the sleep timer may fire a little early or late.
static int32_t clock_bin() { return (int32_t)((woke_us / SEC + BIN_SECONDS / 2) / BIN_SECONDS); }

// Store a sample (nullptr = nothing heard) in the slot for the current time,
// so that samples a day apart really are: time spent switched off becomes a
// gap, and a restart within an interval does not add an extra sample.
static bool record_sample(const Reading *r)
{
    if (!rtc_time_valid) return store_append(hist, r);
    const int64_t total = store_total(), slot = (int64_t)clock_bin() - rtc_hist_base;
    if (rtc_hist_base < 0 || slot < total - 1 || slot - total > HIST_BINS) {
        // First time with a real clock, or the clock was changed: carry on from here.
        rtc_hist_base = clock_bin() - (int32_t)total;
        Preferences p;
        if (p.begin("aranet", false)) { p.putInt("hist_base", rtc_hist_base); p.end(); }
        Serial.println("History lined up with the clock");
    } else if (slot == total - 1 && total > 0) {
        return !r || store_replace_last(hist, *r);
    } else if (slot > total) {
        Serial.printf("%d samples missed\n", (int)(slot - total));
        store_skip(hist, slot - total);
    }
    return store_append(hist, r);
}

// When the next sample is due: at the start of the next clock interval, or
// BIN_SECONDS after this wake-up if the time is not known. When the sensor's
// interval divides BIN_SECONDS evenly, it is nudged so wake-ups land a few
// seconds after a fresh measurement; otherwise that is impossible without
// stretching the bins, so a reading may be up to one interval old.
static int64_t next_sample_time(const Reading *r)
{
    int64_t next = rtc_time_valid ? (int64_t)(clock_bin() + 1) * BIN_SECONDS * SEC : woke_us + BIN_SECONDS * SEC;
    if (r && r->interval > 0 && BIN_SECONDS % r->interval == 0) {
        // Age of the sensor's newest measurement at the planned wake-up.
        // (r->ago was true when the scan finished; close enough.)
        int32_t age = (r->ago + (next - woke_us) / SEC) % r->interval;
        int32_t shift = age - 5;
        if (shift > r->interval / 2) shift -= r->interval;
        const int32_t most = BIN_SECONDS * 2 / 5;  // stay clearly nearest to the same interval
        next -= (shift > most ? most : shift) * SEC;
    }
    return next;
}

// True when a USB host is sending start-of-frame packets (one per millisecond).
static bool usb_host_connected()
{
    uint32_t a = USB_SERIAL_JTAG.fram_num.sof_frame_index;
    delay(3);
    return USB_SERIAL_JTAG.fram_num.sof_frame_index != a;
}

// --- Display -------------------------------------------------------------------
static const size_t FB_BYTES = EPD_WIDTH * EPD_HEIGHT / 2;
static const int ROW_BYTES = EPD_WIDTH / 2;

static uint8_t *panel;        // copy of what the panel shows; valid when panel_known
static bool panel_known = false;
static uint8_t *scratch_a, *scratch_b;
static bool epd_ready = false;

static bool display_alloc()
{
    if (!panel) {
        panel = (uint8_t *)ps_malloc(FB_BYTES);
        scratch_a = (uint8_t *)ps_malloc(FB_BYTES);
        scratch_b = (uint8_t *)ps_malloc(FB_BYTES);
    }
    return panel && scratch_a && scratch_b;
}

// IO0 is both the BOOT button and the display's control strobe: it is an
// input while waiting for presses and an output while drawing.
static void strobe_pin_for_display() { gpio_set_direction(BTN_SELECT, GPIO_MODE_OUTPUT); }
static void strobe_pin_for_button() { pinMode(BTN_SELECT, INPUT_PULLUP); }

static void panel_power(bool on)
{
    if (on) {
        if (!epd_ready) { epd_init(); epd_ready = true; }
        strobe_pin_for_display();
        epd_poweron();
    } else {
        epd_poweroff_all();
        strobe_pin_for_button();
    }
}

// Take the time from the battery-backed clock chip. The processor's own clock
// is over 1 % off during sleep, so this runs with every screen update: the
// chip's bus only has power while the panel does.
static void read_clock_chip()
{
    int64_t utc, again;
    // Read twice: a garbled time would put samples in the wrong place.
    if (!rtc_chip_read(again) || !rtc_chip_read(utc) || utc - again < 0 || utc - again > 1) { Serial.println("Clock chip has no time"); return; }
    int64_t off_ms = utc * 1000 - now_us() / 1000;
    if (!rtc_time_valid) {
        set_clock(utc * SEC);
        rtc_time_valid = true;
    } else if (off_ms > 600000 || off_ms < -600000) {
        Serial.printf("Clock chip is %lld s off, ignored\n", off_ms / 1000);
    } else if (off_ms > 1500 || off_ms < -1500) {
        // Same clock, corrected: the schedule stays at its times of day.
        struct timeval tv = { (time_t)utc, 0 };
        settimeofday(&tv, NULL);
        Serial.printf("Clock corrected by %.1f s\n", off_ms / 1000.0f);
    }
}

// Put `next` on the panel. With full = false and a known panel image, only
// the pixels that changed are driven, without flashing: the old value is
// pushed back to white ("white ink"), then the new value is drawn, and only
// in the band of rows that changed. Returns false if nothing needed drawing.
static bool display(const uint8_t *next, bool full)
{
    if (!display_alloc()) {
        Serial.println("Framebuffer allocation failed (PSRAM?)");
        return false;
    }
    int y0 = EPD_HEIGHT, y1 = -1;
    if (panel_known && !full) {
        for (int y = 0; y < EPD_HEIGHT; y++)
            if (memcmp(panel + y * ROW_BYTES, next + y * ROW_BYTES, ROW_BYTES)) {
                if (y < y0) y0 = y;
                y1 = y;
            }
        if (y1 < 0) return false;
    }

    panel_power(true);
    read_clock_chip();
    if (y1 >= 0) {
        for (size_t i = (size_t)y0 * ROW_BYTES; i < (size_t)(y1 + 1) * ROW_BYTES; i++) {
            uint8_t o = panel[i], n = next[i];
            uint8_t keep = 0;  // nibbles that are identical need no drive: make them white
            if ((o & 0x0F) == (n & 0x0F)) keep |= 0x0F;
            if ((o & 0xF0) == (n & 0xF0)) keep |= 0xF0;
            scratch_a[i] = o | keep;
            scratch_b[i] = n | keep;
        }
        Rect_t band = { 0, y0, EPD_WIDTH, y1 - y0 + 1 };
        epd_draw_image(band, scratch_a + (size_t)y0 * ROW_BYTES, WHITE_ON_WHITE);
        epd_draw_image(band, scratch_b + (size_t)y0 * ROW_BYTES, BLACK_ON_WHITE);
    } else {
        memcpy(scratch_a, next, FB_BYTES);
        epd_clear();
        epd_draw_grayscale_image(epd_full_screen(), scratch_a);
        rtc_last_full_us = now_us();
    }
    panel_power(false);
    memcpy(panel, next, FB_BYTES);
    panel_known = true;
    return true;
}

// --- Buttons (while awake) -------------------------------------------------------
enum { BTN_NONE, PRESS_NEXT, PRESS_SELECT };

static bool any_button_down() { return digitalRead(BTN_NEXT) == LOW || digitalRead(BTN_SELECT) == LOW; }

static void wait_buttons_released(uint32_t timeout_ms)
{
    uint32_t t0 = millis(), high_since = millis();
    while (millis() - t0 < timeout_ms) {
        if (any_button_down()) high_since = millis();
        if (millis() - high_since > 40) return;
        delay(5);
    }
}

// Set when the menu should close: a long press, or nothing pressed for a while.
static bool menu_exit = false;

// Waits for a press and its release. Returns BTN_NONE, with menu_exit set, on
// a long press or when the timeout passes.
static int wait_button(uint32_t timeout_ms)
{
    pinMode(BTN_NEXT, INPUT_PULLUP);
    strobe_pin_for_button();
    wait_buttons_released(3000);
    uint32_t t0 = millis();
    while (millis() - t0 < timeout_ms) {
        int which = digitalRead(BTN_NEXT) == LOW ? PRESS_NEXT : digitalRead(BTN_SELECT) == LOW ? PRESS_SELECT : BTN_NONE;
        if (which) {
            gpio_num_t pin = which == PRESS_NEXT ? BTN_NEXT : BTN_SELECT;
            uint32_t down = millis();
            while (digitalRead(pin) == LOW && millis() - down < LONG_PRESS_MS) delay(5);
            uint32_t held = millis() - down;
            if (held >= LONG_PRESS_MS) {
                // Long press: act now. Only the BOOT button has to be let go
                // first, because its pin is needed to drive the display.
                if (pin == BTN_SELECT) wait_buttons_released(5000);
                break;
            }
            wait_buttons_released(5000);
            if (held >= 30) return which;  // shorter than that is contact bounce
        }
        delay(10);
    }
    menu_exit = true;
    return BTN_NONE;
}

// --- Menu ------------------------------------------------------------------------
static uint8_t *menu_fb;
static char lines[10][72];

static void ago(char *out, size_t n, int64_t then_us)
{
    int64_t s = (now_us() - then_us) / SEC;
    if (s < 90) snprintf(out, n, "just now");
    else if (s < 5400) snprintf(out, n, "%d min ago", (int)(s / 60));
    else if (s < 48 * 3600) snprintf(out, n, "%d h ago", (int)(s / 3600));
    else snprintf(out, n, "%d days ago", (int)(s / 86400));
}

static void show_page(const char *title, int count, const char *hint)
{
    MenuScreen m = { title, {}, count, -1, hint, (uint8_t)(hint ? BUTTONS_BACK : BUTTONS_NONE) };
    for (int i = 0; i < count; i++) m.items[i] = lines[i];
    render_menu(menu_fb, m);
    display(menu_fb, false);
}

static void message(const char *title, const char *l0, const char *l1 = nullptr, const char *l2 = nullptr,
                    const char *hint = nullptr)
{
    int n = 0;
    for (const char *l : { l0, l1, l2 })
        if (l) strlcpy(lines[n++], l, sizeof lines[0]);
    show_page(title, n, hint);
}

static void lightness_screen()
{
    static const uint8_t levels[] = { 6, 7, 8, 9, 10, 11, 12 };
    const int n = sizeof levels;
    int sel = 0;
    for (int i = 0; i < n; i++)
        if (levels[i] == cfg.shadow_level) sel = i;
    for (;;) {
        render_lightness(menu_fb, levels, n, sel, cfg.shadow_level, cfg.shadow == SHADOW_USUAL, cfg.line_width2 / 2.0f, HINT);
        display(menu_fb, false);
        int b = wait_button(30000);
        if (b == PRESS_NEXT) { sel = (sel + 1) % n; continue; }
        if (b == PRESS_SELECT) { cfg.shadow_level = levels[sel]; config_save(); }
        return;
    }
}

// WPS push-button has no way to name a network: the board joins whichever
// router has its WPS button pressed. So there is nothing to pick here.
static void wifi_connect_wps()
{
    message("Wi-Fi: connect with WPS", "Press the WPS button on your router now.", "Waiting up to 2 minutes.",
            "Press a button here to cancel.");
    char ssid[33] = "", pass[65] = "", l1[72];
    wait_buttons_released(3000);
    bool ok = net_wps(ssid, pass, 120000, any_button_down, rtc_net);
    if (ok) {
        strlcpy(cfg.ssid, ssid, sizeof cfg.ssid);
        strlcpy(cfg.pass, pass, sizeof cfg.pass);
        config_save();
        rtc_net_result = 1;
        rtc_next_net_us = rtc_next_sync_us = 0;  // fetch time and weather right after the menu
        snprintf(l1, sizeof l1, "Connected to \"%s\".", ssid);
        message("Wi-Fi", l1, nullptr, nullptr, HINT_PAGE);
    } else {
        message("Wi-Fi", "Could not connect with WPS.", "Check that the router has WPS switched on, then try again.",
                nullptr, HINT_PAGE);
    }
    net_off();
    wait_button(20000);
}

static void wifi_screen()
{
    if (!cfg.ssid[0]) { wifi_connect_wps(); return; }

    int sel = 0;
    for (;;) {
        snprintf(lines[0], sizeof lines[0], "Forget \"%s\"", cfg.ssid);
        MenuScreen m = { "Wi-Fi", { "Back", "Connect to another network (WPS)", lines[0] }, 3, sel, HINT, BUTTONS_MENU };
        render_menu(menu_fb, m);
        display(menu_fb, false);

        int b = wait_button(30000);
        if (b == BTN_NONE) return;
        if (b == PRESS_NEXT) { sel = (sel + 1) % m.count; continue; }
        if (sel == 1) wifi_connect_wps();
        if (sel == 2) {
            cfg.ssid[0] = cfg.pass[0] = 0;
            config_save();
            rtc_weather.valid = false;
            rtc_net_result = 0;
        }
        return;
    }
}

static void connection_info()
{
    int n = 0;
    char t[24];
    snprintf(lines[n++], sizeof lines[0], "Wi-Fi: %s", cfg.ssid[0] ? cfg.ssid : "not set up");
    if (rtc_net_result == 0) snprintf(lines[n++], sizeof lines[0], "Last connection: none yet");
    else if (rtc_net_result == 2) snprintf(lines[n++], sizeof lines[0], "Last connection: could not join");
    else snprintf(lines[n++], sizeof lines[0], "Last connection: ok, %s, %d dBm",
                  IPAddress(rtc_net.ip).toString().c_str(), rtc_net.rssi);
    if (rtc_time_valid) {
        time_t now = (time_t)(now_us() / SEC);
        struct tm tm;
        localtime_r(&now, &tm);
        char when[24] = "clock chip";
        if (rtc_time_synced_us) ago(when, sizeof when, rtc_time_synced_us);
        snprintf(lines[n++], sizeof lines[0], "Clock: %04d-%02d-%02d %02d:%02d, synced %s", tm.tm_year + 1900,
                 tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, rtc_time_synced_us ? when : "from clock chip");
    } else {
        snprintf(lines[n++], sizeof lines[0], "Clock: not set");
    }
    if (rtc_weather_us) {
        ago(t, sizeof t, rtc_weather_us);
        snprintf(lines[n++], sizeof lines[0], "Weather: updated %s%s", t, rtc_net_result == 3 ? " (last try failed)" : "");
    } else {
        snprintf(lines[n++], sizeof lines[0], "Weather: %s", rtc_net_result == 3 ? "fetch failed" : "none yet");
    }
    snprintf(lines[n++], sizeof lines[0], "Location: %s (Open-Meteo)", WEATHER_PLACE);
    snprintf(lines[n++], sizeof lines[0], "Sensor: %s", rtc_sensor_addr[0] ? rtc_sensor_addr : "not heard yet");
    show_page("Connection info", n, HINT_PAGE);
    wait_button(60000);
}

static void build_info(float volts)
{
    int n = 0;
    snprintf(lines[n++], sizeof lines[0], "Firmware built: %s %s", __DATE__, __TIME__);
    snprintf(lines[n++], sizeof lines[0], "Board: LilyGo T5 4.7\" (ESP32-S3)");
    snprintf(lines[n++], sizeof lines[0], "ESP-IDF: %s", ESP.getSdkVersion());
    snprintf(lines[n++], sizeof lines[0], "Samples stored: %u of %u (%d days, one per %d min)", hist.count, HIST_BINS,
             HIST_DAYS, BIN_SECONDS / 60);
    snprintf(lines[n++], sizeof lines[0], "Board battery: %.2f V", volts);
    snprintf(lines[n++], sizeof lines[0], "Sensor battery: %u%%", rtc_sensor_battery);
    snprintf(lines[n++], sizeof lines[0], "Wi-Fi address: %s", WiFi.macAddress().c_str());
    show_page("Build info", n, HINT_PAGE);
    wait_button(60000);
}

static void run_menu(float volts)
{
    if (!display_alloc()) return;
    if (!menu_fb) menu_fb = (uint8_t *)ps_malloc(FB_BYTES);
    if (!menu_fb) return;

    int sel = 0;
    for (;;) {
        static char item[7][72];
        snprintf(item[0], sizeof item[0], "Shadow: %s", SHADOW_NAMES[cfg.shadow]);
        snprintf(item[1], sizeof item[1], "Shadow lightness: level %u", cfg.shadow_level);
        snprintf(item[2], sizeof item[2], "Humidity: %s", HUMIDITY_NAMES[cfg.humidity]);
        snprintf(item[6], sizeof item[6], "Line thickness: %g px", cfg.line_width2 / 2.0);
        snprintf(item[3], sizeof item[3], "Wi-Fi: %s", cfg.ssid[0] ? cfg.ssid : "not set up");
        snprintf(item[4], sizeof item[4], "Outdoor weather: %s", WX_NAMES[cfg.weather_mode]);
        if (cfg.weather_minutes < 60) snprintf(item[5], sizeof item[5], "Weather interval: %u min", cfg.weather_minutes);
        else snprintf(item[5], sizeof item[5], "Weather interval: %u h", cfg.weather_minutes / 60);
        MenuScreen m = { "Menu", { "Back to chart", item[0], item[1], item[6], item[2], item[3], item[4],
                                   item[5], "Connection info", "Build info" }, 10, sel, HINT, BUTTONS_MENU };
        render_menu(menu_fb, m);
        display(menu_fb, false);

        int b = wait_button(30000);
        if (b == BTN_NONE) return;  // long press or left alone: back to the chart
        if (b == PRESS_NEXT) { sel = (sel + 1) % m.count; continue; }
        switch (sel) {
        case 1: cfg.shadow = (cfg.shadow + 1) % 3; config_save(); break;
        case 2: lightness_screen(); break;
        case 3: {
            const int n = sizeof LINE_WIDTHS2;
            int k = 0;
            while (k < n && LINE_WIDTHS2[k] != cfg.line_width2) k++;
            cfg.line_width2 = LINE_WIDTHS2[(k + 1) % n];  // an unknown value starts over at the thinnest
            config_save();
            break;
        }
        case 4: cfg.humidity = (cfg.humidity + 1) % 3; config_save(); break;
        case 5: wifi_screen(); break;
        case 6:
            cfg.weather_mode = (cfg.weather_mode + 1) % 3;
            config_save();
            rtc_next_net_us = 0;  // apply right away
            break;
        case 7:
            cfg.weather_minutes = cfg.weather_minutes < 60 ? 60 : cfg.weather_minutes < 120 ? 120 : 30;
            config_save();
            break;
        case 8: connection_info(); break;
        case 9: build_info(volts); break;
        default: return;
        }
        if (menu_exit) return;
    }
}

// --- Network jobs ------------------------------------------------------------------
static void network_update(bool powered)
{
    // Clock: once to get going, then daily while on external power.
    bool sync = now_us() >= rtc_next_sync_us && (!rtc_time_synced_us || powered);
    bool weather = now_us() >= rtc_next_net_us &&
                   (cfg.weather_mode == WX_ON || (cfg.weather_mode == WX_POWERED && powered));
    if (!sync && !weather) return;

    NetInfo info;
    if (!net_connect(cfg.ssid, cfg.pass, 12000, info)) {
        Serial.println("Wi-Fi: could not join");
        rtc_net_result = 2;
        rtc_next_net_us = now_us() + 10 * 60 * SEC;
        rtc_next_sync_us = now_us() + 10 * 60 * SEC;
        net_off();
        return;
    }
    rtc_net = info;
    rtc_net_result = 1;

    if (sync) {
        // The first sync makes the clock jump; measure the jump against the
        // uptime counter and move the stored times along with it.
        int64_t offset_before = now_us() - esp_timer_get_time();
        if (net_sync_time(8000)) {
            if (!rtc_time_valid) shift_times((now_us() - esp_timer_get_time()) - offset_before);
            rtc_time_valid = true;
            rtc_time_synced_us = now_us();
            panel_power(true);
            if (!rtc_chip_write(now_us() / SEC)) Serial.println("Clock chip not answering");
            panel_power(false);
            rtc_next_sync_us = now_us() + (int64_t)TIME_SYNC_HOURS * 3600 * SEC;
            Serial.println("Clock synced");
        } else {
            Serial.println("Clock sync failed");
            rtc_next_sync_us = now_us() + 10 * 60 * SEC;
        }
    }
    if (!weather) { net_off(); return; }

    Weather w;
    if (net_fetch_weather(w)) {
        rtc_weather = w;
        rtc_weather_us = now_us();
        rtc_net_result = 1;
        rtc_next_net_us = now_us() + (int64_t)cfg.weather_minutes * 60 * SEC;
        Serial.printf("Outside %.1f C, %u %%, PM2.5 %u, PM10 %u\n", w.temp10 / 10.0f, w.hum, w.pm25, w.pm10);
    } else {
        Serial.println("Weather fetch failed");
        rtc_net_result = 3;
        rtc_next_net_us = now_us() + 10 * 60 * SEC;
    }
    net_off();
}

static const char *reset_name(esp_reset_reason_t r)
{
    switch (r) {
    case ESP_RST_POWERON:   return "power-on or reset button";
    case ESP_RST_EXT:       return "external reset";
    case ESP_RST_SW:        return "software restart";
    case ESP_RST_PANIC:     return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "watchdog";
    case ESP_RST_BROWNOUT:  return "voltage dip (brownout)";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "unknown";
    }
}

// Full-screen sunrise with build details, drawn before anything else after
// a reset, so that resets can be told apart from ordinary wake-ups.
static void show_splash(esp_reset_reason_t reset)
{
    if (!display_alloc()) return;
    char l1[80], l2[80];
    snprintf(l1, sizeof l1, "Firmware built %s %s, ESP-IDF %s", __DATE__, __TIME__, ESP.getSdkVersion());
    snprintf(l2, sizeof l2, "Started by: %s, reason %d", reset_name(reset), (int)reset);
    const char *lines[] = { "Aranet4 e-paper display", l1, l2 };
    render_splash(scratch_b, lines, 3);
    display(scratch_b, true);
}

void setup()
{
    Serial.begin(115200);
    // Hand the button pins back from the sleep (RTC) domain. IO0 doubles as
    // the display's control strobe, which does not work while it is parked there.
    rtc_gpio_hold_dis(BTN_NEXT);
    rtc_gpio_hold_dis(BTN_SELECT);
    rtc_gpio_deinit(BTN_NEXT);
    rtc_gpio_deinit(BTN_SELECT);
    pinMode(BTN_NEXT, INPUT_PULLUP);
    strobe_pin_for_button();
    setenv("TZ", TIMEZONE, 1);
    tzset();

    const esp_reset_reason_t reset = esp_reset_reason();
    const bool splash = reset != ESP_RST_DEEPSLEEP;
    if (splash) show_splash(reset);  // first, so that a reset can be seen on the screen

    config_load();
    if (!rtc_time_valid) {  // after a reset: take the time from the clock chip, if it has it
        panel_power(true);
        read_clock_chip();
        panel_power(false);
    }
    if (splash) Serial.printf("Started by a reset, reason %d\n", (int)reset);
    woke_us = now_us() - (int64_t)millis() * 1000;

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    // Average a few readings: the external-power test hangs on a few hundredths of a volt.
    uint32_t mv = 0;
    for (int i = 0; i < 16; i++) mv += analogReadMilliVolts(BATT_PIN);
    float volts = mv / 16 * 2 / 1000.0f;
    history_load();

    // The panel still shows what was drawn before sleeping; re-create that
    // image from the history as it was, unless a full refresh is due anyway.
    if (rtc_screen_valid && now_us() - rtc_last_full_us < FULL_REFRESH_MINUTES * 60 * SEC && display_alloc()) {
        render_dashboard(panel, hist, rtc_shown_status);
        panel_known = true;
    }

    // Buttons
    int zoom = 0;
    bool from_menu = false;
    if (cause == ESP_SLEEP_WAKEUP_EXT0 && rtc_screen_valid) {
        wait_buttons_released(5000);
        run_menu(volts);
        from_menu = true;
    } else if (cause == ESP_SLEEP_WAKEUP_EXT1) {
        wait_buttons_released(5000);  // never drive the strobe while BOOT is held down
        zoom = 1;
    }
    rtc_view = (rtc_view + zoom) % VIEW_COUNT;

    // Three kinds of wake-up:
    //   SAMPLE  - a sample is due (or the screen is blank): listen, store, draw
    //   VIEW    - a button was used between samples: just redraw
    //   REFRESH - external power, between samples: listen, update newest point
    bool due = !rtc_screen_valid || rtc_next_sample_us - now_us() <= 10 * SEC;
    enum { SAMPLE, VIEW, REFRESH } mode = due ? SAMPLE : (zoom || from_menu) ? VIEW : REFRESH;

    Status st = rtc_shown_status;
    st.view_bins = VIEW_HOURS[rtc_view] * 3600 / BIN_SECONDS;
    st.display_volts = volts;

    if (mode == VIEW) {
        Serial.printf("Button: view %u h\n", VIEW_HOURS[rtc_view]);
    } else {
        Reading r;
        bool ok = aranet_scan(r, SCAN_TIMEOUT_MS);
        if (ok) {
            rtc_sensor_battery = r.battery;
            strlcpy(rtc_sensor_addr, aranet_last_address(), sizeof rtc_sensor_addr);
            Serial.printf("CO2 %u ppm, %.1f C, %u %%, batt %u %%, interval %u s, age %u s\n",
                          r.co2, r.temp20 / 20.0f, r.humidity, r.battery, r.interval, r.ago);
            // The sensor's next measurement, plus a few seconds.
            uint32_t wait = r.interval ? r.interval - r.ago % r.interval : 60;
            rtc_next_refresh_us = now_us() + (wait + 5) * SEC;
        } else {
            Serial.println("No Aranet4 broadcast heard");
            rtc_next_refresh_us = now_us() + 60 * SEC;
        }

        if (mode == SAMPLE) {
            rtc_misses = ok ? 0 : rtc_misses + 1;
            rtc_next_sample_us = next_sample_time(ok ? &r : nullptr);
            if (!record_sample(ok ? &r : nullptr)) Serial.println("History write failed");
            st.have_reading = ok;
            st.misses = rtc_misses;
        } else if (ok) {
            store_replace_last(hist, r);
            if (!st.have_reading) { st.have_reading = true; rtc_misses = 0; }
        }
        st.sensor_battery = rtc_sensor_battery;
    }

    bool powered = POWERED_REFRESH && (usb_host_connected() || volts >= POWERED_VOLTS);

    // Wi-Fi jobs, when a network is set up and they are due. A zoom press
    // skips them so that it stays quick.
    if (cfg.ssid[0] && !zoom) network_update(powered);

    st.shadow = cfg.shadow;
    st.humidity = cfg.humidity;
    st.shadow_level = cfg.shadow_level;
    st.line_width2 = cfg.line_width2;
    st.clock_min = -1;
    if (rtc_time_valid) {
        time_t now = (time_t)(now_us() / SEC);
        struct tm tm;
        localtime_r(&now, &tm);
        st.clock_min = tm.tm_hour * 60 + tm.tm_min;
    }
    // Shown until two fetches in a row have been missed.
    st.out_valid = cfg.ssid[0] && cfg.weather_mode != WX_OFF && rtc_weather.valid &&
                   now_us() - rtc_weather_us < (int64_t)(2 * cfg.weather_minutes + 15) * 60 * SEC;
    st.out_temp10 = rtc_weather.temp10;
    st.out_hum = rtc_weather.hum;
    st.out_pm25 = rtc_weather.pm25;
    st.out_pm10 = rtc_weather.pm10;

    uint8_t *framebuffer = (uint8_t *)ps_malloc(FB_BYTES);
    if (!framebuffer) {
        Serial.println("Framebuffer allocation failed (PSRAM?)");
    } else {
        render_dashboard(framebuffer, hist, st);
        // Coming back from the menu or the splash screen, start from a clean full refresh.
        if (!display(framebuffer, from_menu || splash)) Serial.println("Nothing changed, screen left alone");
        rtc_shown_status = st;
        rtc_screen_valid = true;
    }

    // Sleep until the next sample, or sooner for a refresh on external power.
    int64_t now = now_us();
    int64_t wake_us = rtc_next_sample_us;
    if (powered) {
        if (rtc_next_refresh_us < now + 10 * SEC) rtc_next_refresh_us = now + 60 * SEC;
        if (rtc_next_refresh_us < wake_us - 20 * SEC) wake_us = rtc_next_refresh_us;
    }
    int64_t sleep_us = wake_us - now;
    if (sleep_us < SEC) sleep_us = SEC;
    Serial.printf("Samples %u, board %.2f V, %s, sleeping %d s\n", hist.count, volts,
                  powered ? "external power" : "battery", (int)(sleep_us / SEC));
    Serial.flush();
    delay(20);

    // Both buttons pull their pin low. Keep the pull-ups alive during sleep.
    wait_buttons_released(3000);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    for (gpio_num_t pin : { BTN_NEXT, BTN_SELECT }) {
        rtc_gpio_init(pin);
        rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
        rtc_gpio_pullup_en(pin);
        rtc_gpio_pulldown_dis(pin);
    }
    esp_sleep_enable_ext0_wakeup(BTN_NEXT, 0);
    esp_sleep_enable_ext1_wakeup(1ULL << BTN_SELECT, ESP_EXT1_WAKEUP_ALL_LOW);
    esp_sleep_enable_timer_wakeup(sleep_us);
    esp_deep_sleep_start();
}

void loop() {}
