#pragma once
#include <stddef.h>
#include <stdint.h>
#include "history.h"

// Decode Aranet4 manufacturer data (the bytes after the 0x0702 company id).
// Returns false if it is not an Aranet4 broadcast carrying measurements.
bool aranet_decode(const uint8_t *p, size_t len, Reading &out);

// Passive BLE scan until an Aranet4 measurement broadcast is heard or the
// timeout expires. Bluetooth is shut down again before returning.
bool aranet_scan(Reading &out, uint32_t timeout_ms);

// Address of the sensor last heard ("" before the first one).
const char *aranet_last_address();
