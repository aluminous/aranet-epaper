#pragma once
#include <stdint.h>
#include "history.h"

// What is drawn in grey behind the data. The values are stored in flash.
enum { SHADOW_OFF, SHADOW_DAY, SHADOW_USUAL };

enum { HUMIDITY_RELATIVE, HUMIDITY_ABSOLUTE, HUMIDITY_DEW_POINT };

// The usual-range band is a filled area, so it needs a lighter grey than a line.
static inline uint8_t band_grey(uint8_t level) { return (uint8_t)((level + 2 > 14 ? 14 : level + 2) << 4); }

struct Status {
    bool    have_reading;   // this wake-up heard the sensor
    uint8_t sensor_battery; // % from the last broadcast heard
    int     misses;         // consecutive wake-ups without a broadcast
    float   display_volts;  // the display's own battery
    uint16_t view_bins;     // how many of the newest samples to plot
    uint8_t shadow;         // SHADOW_...; the previous day only in views up to 24 h
    uint8_t shadow_level;   // its grey, 0 black .. 14 lightest
    uint8_t line_width2;    // chart line thickness in half pixels
    uint8_t humidity;       // HUMIDITY_..., how to show it, indoor and outdoor
    int16_t clock_min;      // local time, minutes after midnight; -1 = unknown
    bool    out_valid;      // outdoor values from the weather service
    int16_t out_temp10;     // degrees C x 10
    uint8_t out_hum;        // %
    uint16_t out_pm25, out_pm10;  // ug/m3
};

// Draw the whole 960x540 screen into a 4-bit-per-pixel framebuffer.
void render_dashboard(uint8_t *framebuffer, const History &h, const Status &st);
