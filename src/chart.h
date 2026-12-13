#pragma once
#include <stdint.h>
#include "history.h"

struct Status {
    bool    have_reading;   // this wake-up heard the sensor
    uint8_t sensor_battery; // % from the last broadcast heard
    int     misses;         // consecutive wake-ups without a broadcast
    float   display_volts;  // the display's own battery
    uint16_t view_bins;     // how many of the newest samples to plot
    bool    trace_on;       // draw the previous day in grey (views up to 24 h)
    uint8_t trace_level;    // its grey, 0 black .. 14 lightest
    int16_t clock_min;      // local time, minutes after midnight; -1 = unknown
    bool    out_valid;      // outdoor values from the weather service
    int16_t out_temp10;     // degrees C x 10
    uint8_t out_hum;        // %
    uint16_t out_pm25, out_pm10;  // ug/m3
};

// Draw the whole 960x540 screen into a 4-bit-per-pixel framebuffer.
void render_dashboard(uint8_t *framebuffer, const History &h, const Status &st);
