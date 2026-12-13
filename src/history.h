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

#define HIST_MAGIC 0x41524E31u  // "ARN1"
#define CO2_MISSING 0           // co2 == 0 marks a bin with no reading

// Ring buffer, one slot per BIN_SECONDS.
struct History {
    uint32_t magic;
    uint16_t count;  // valid slots, up to HIST_BINS
    uint16_t head;   // next slot to write
    uint16_t co2[HIST_BINS];
    int16_t  temp20[HIST_BINS];
    uint8_t  hum[HIST_BINS];
};

static inline void hist_reset(History &h)
{
    h.magic = HIST_MAGIC;
    h.count = 0;
    h.head = 0;
}

// r == nullptr stores a gap.
static inline void hist_append(History &h, const Reading *r)
{
    h.co2[h.head] = r ? r->co2 : CO2_MISSING;
    h.temp20[h.head] = r ? r->temp20 : 0;
    h.hum[h.head] = r ? r->humidity : 0;
    h.head = (h.head + 1) % HIST_BINS;
    if (h.count < HIST_BINS) h.count++;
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
