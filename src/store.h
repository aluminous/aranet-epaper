#pragma once
#include "history.h"

// History on flash, as one small file per day of samples. A new sample is
// appended to the newest file, so each write costs one flash block however
// much history is kept. Files older than HIST_DAYS are deleted.
//
// Files are named d000000, d000001, ... and hold fixed 5-byte records (CO2,
// temperature, humidity); record number N lives in file N / (samples per day).
// Uses plain C file calls, so the same code runs in the host test.

// Read the newest HIST_BINS samples from `dir` into h. False if the folder
// cannot be used; h is then empty.
bool store_load(const char *dir, History &h);

// Add a sample (nullptr = gap) to h and to flash.
bool store_append(History &h, const Reading *r);

// Leave n gaps, for time that passed without samples. They reach flash with
// the next store_append.
void store_skip(History &h, uint32_t n);

// Overwrite the newest sample in h and on flash.
bool store_replace_last(History &h, const Reading &r);

// Samples ever written, including those already deleted.
uint32_t store_total();
