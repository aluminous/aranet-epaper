#pragma once
#include <stdint.h>
#include "config.h"

// One decoded Aranet4 broadcast.
struct Reading {
    uint16_t co2;       // ppm
    int16_t  temp20;    // degrees C x 20
    uint8_t  humidity;  // %
    uint8_t  battery;   // %
    uint16_t interval;  // sensor measurement interval, seconds
    uint16_t ago;       // seconds since the sensor's last measurement
};

#define CO2_MISSING 0           // co2 == 0 marks a bin with no reading

// The newest HIST_BINS samples, one slot per BIN_SECONDS, as a ring. This is
// the in-memory copy; store.h keeps it on flash.
struct History {
    uint16_t count;  // valid slots, up to HIST_BINS
    uint16_t head;   // next slot to write
    uint16_t co2[HIST_BINS];
    int16_t  temp20[HIST_BINS];
    uint8_t  hum[HIST_BINS];
};

static inline void hist_reset(History &h)
{
    h.count = 0;
    h.head = 0;
}

static inline void hist_put(History &h, uint16_t co2, int16_t temp20, uint8_t hum)
{
    h.co2[h.head] = co2;
    h.temp20[h.head] = temp20;
    h.hum[h.head] = hum;
    h.head = (h.head + 1) % HIST_BINS;
    if (h.count < HIST_BINS) h.count++;
}

// r == nullptr stores a gap.
static inline void hist_append(History &h, const Reading *r)
{
    if (r) hist_put(h, r->co2, r->temp20, r->humidity);
    else hist_put(h, CO2_MISSING, 0, 0);
}

// Overwrite the newest sample with a fresher reading.
static inline void hist_replace_last(History &h, const Reading &r)
{
    if (!h.count) return;
    int k = (h.head + HIST_BINS - 1) % HIST_BINS;
    h.co2[k] = r.co2;
    h.temp20[k] = r.temp20;
    h.hum[k] = r.humidity;
}

// i = 0 is the oldest stored sample, count-1 the newest.
static inline int hist_slot(const History &h, int i)
{
    return (h.head + HIST_BINS - h.count + i) % HIST_BINS;
}
