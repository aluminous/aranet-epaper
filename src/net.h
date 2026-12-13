#pragma once
// Wi-Fi: joining with WPS, clock sync, and outdoor weather from Open-Meteo.
#include <stdint.h>

struct Weather {
    bool     valid;
    int16_t  temp10;      // degrees C x 10
    uint8_t  hum;         // %
    uint16_t pm25, pm10;  // ug/m3
};

struct NetInfo {
    uint32_t ip;    // as IPAddress packs it
    int8_t   rssi;  // dBm
};

// Strongest networks first; returns how many names were filled in.
int net_scan(char names[][33], int max);

// WPS push-button. Waits for the router's WPS button, then for an address.
// On success fills ssid (33 bytes) and pass (65 bytes). cancel() is polled.
bool net_wps(char *ssid, char *pass, uint32_t timeout_ms, bool (*cancel)(), NetInfo &info);

bool net_connect(const char *ssid, const char *pass, uint32_t timeout_ms, NetInfo &info);
void net_off();

// Needs a connection. net_sync_time sets the system clock (UTC).
bool net_sync_time(uint32_t timeout_ms);
bool net_fetch_weather(Weather &w);

// PCF8563 clock chip on the board (kept in UTC).
bool rtc_chip_read(int64_t &utc_seconds);
bool rtc_chip_write(int64_t utc_seconds);
