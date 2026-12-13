#include "net.h"

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <esp_sntp.h>
#include <esp_wps.h>

#include "config.h"
#include "utilities.h"

static void fill_info(NetInfo &info)
{
    info.ip = (uint32_t)WiFi.localIP();
    info.rssi = (int8_t)WiFi.RSSI();
}

int net_scan(char names[][33], int max)
{
    WiFi.mode(WIFI_STA);
    int n = WiFi.scanNetworks();  // sorted by signal strength
    int out = 0;
    for (int i = 0; i < n && out < max; i++) {
        String s = WiFi.SSID(i);
        if (!s.length()) continue;  // hidden
        bool dup = false;
        for (int k = 0; k < out; k++) dup |= s == names[k];
        if (dup) continue;
        strlcpy(names[out++], s.c_str(), 33);
    }
    WiFi.scanDelete();
    return out;
}

// --- WPS ---------------------------------------------------------------------
static volatile int s_wps;  // 0 waiting, 1 credentials received, 2 failed, 3 timed out
static volatile bool s_got_ip;

static void on_wifi_event(WiFiEvent_t event, WiFiEventInfo_t)
{
    switch (event) {
    case ARDUINO_EVENT_WPS_ER_SUCCESS: s_wps = 1; break;
    case ARDUINO_EVENT_WPS_ER_FAILED:  s_wps = 2; break;
    case ARDUINO_EVENT_WPS_ER_TIMEOUT: s_wps = 3; break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP: s_got_ip = true; break;
    default: break;
    }
}

bool net_wps(char *ssid, char *pass, uint32_t timeout_ms, bool (*cancel)(), NetInfo &info)
{
    static bool hooked = false;
    if (!hooked) { WiFi.onEvent(on_wifi_event); hooked = true; }
    s_wps = 0;
    s_got_ip = false;

    WiFi.mode(WIFI_STA);
    static esp_wps_config_t config;
    memset(&config, 0, sizeof config);
    config.wps_type = WPS_TYPE_PBC;
    strcpy(config.factory_info.manufacturer, "ESPRESSIF");
    strcpy(config.factory_info.model_number, "ESP32S3");
    strcpy(config.factory_info.model_name, "Air quality display");
    strcpy(config.factory_info.device_name, "Aranet display");
    if (esp_wifi_wps_enable(&config) != ESP_OK || esp_wifi_wps_start(0) != ESP_OK) {
        esp_wifi_wps_disable();
        return false;
    }

    uint32_t t0 = millis();
    while (s_wps == 0 && millis() - t0 < timeout_ms && !(cancel && cancel())) delay(50);
    esp_wifi_wps_disable();
    if (s_wps != 1) return false;

    // The router's details are now in the Wi-Fi driver; join with them.
    WiFi.begin();
    t0 = millis();
    while (!s_got_ip && millis() - t0 < 20000) delay(50);
    if (!s_got_ip) return false;

    strlcpy(ssid, WiFi.SSID().c_str(), 33);
    strlcpy(pass, WiFi.psk().c_str(), 65);
    fill_info(info);
    return true;
}

bool net_connect(const char *ssid, const char *pass, uint32_t timeout_ms, NetInfo &info)
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeout_ms) delay(50);
    if (WiFi.status() != WL_CONNECTED) return false;
    fill_info(info);
    return true;
}

void net_off()
{
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

bool net_sync_time(uint32_t timeout_ms)
{
    sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
    configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
    // Reading the status clears it, so look once per pass and remember.
    bool ok = false;
    uint32_t t0 = millis();
    while (!ok && millis() - t0 < timeout_ms) {
        ok = sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED;
        if (!ok) delay(50);
    }
    sntp_stop();
    return ok;
}

// --- Weather -------------------------------------------------------------------
// Open-Meteo answers {"current_units":{...},"current":{"temperature_2m":4.9,...}}.
static bool current_value(const String &body, const char *key, float &out)
{
    int c = body.indexOf("\"current\":{");
    if (c < 0) return false;
    String k = String("\"") + key + "\":";
    int i = body.indexOf(k, c);
    if (i < 0) return false;
    const char *p = body.c_str() + i + k.length();
    char *end;
    out = strtof(p, &end);
    return end != p;  // false for null
}

static bool http_get(const char *url, String &body)
{
    // The certificate is not checked: the data is public and only displayed.
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setConnectTimeout(8000);
    http.setTimeout(8000);
    if (!http.begin(client, url)) return false;
    int code = http.GET();
    if (code == 200) body = http.getString();
    http.end();
    return code == 200;
}

bool net_fetch_weather(Weather &w)
{
    String body;
    float t, h, pm25, pm10;
    if (!http_get("https://api.open-meteo.com/v1/forecast?latitude=" WEATHER_LAT "&longitude=" WEATHER_LON
                  "&current=temperature_2m,relative_humidity_2m", body)) return false;
    if (!current_value(body, "temperature_2m", t) || !current_value(body, "relative_humidity_2m", h)) return false;
    if (!http_get("https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" WEATHER_LAT "&longitude=" WEATHER_LON
                  "&current=pm10,pm2_5", body)) return false;
    if (!current_value(body, "pm2_5", pm25) || !current_value(body, "pm10", pm10)) return false;

    w.valid = true;
    w.temp10 = (int16_t)lroundf(t * 10);
    w.hum = (uint8_t)constrain(lroundf(h), 0, 100);
    w.pm25 = (uint16_t)constrain(lroundf(pm25), 0, 9999);
    w.pm10 = (uint16_t)constrain(lroundf(pm10), 0, 9999);
    return true;
}

// --- PCF8563 -------------------------------------------------------------------
static const uint8_t PCF = 0x51;
static uint8_t bcd(uint8_t v) { return (v / 10) << 4 | (v % 10); }
static uint8_t unbcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

// Days since 1970-01-01 for a civil date (Howard Hinnant's algorithm).
static int64_t days_from_civil(int y, int m, int d)
{
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (int64_t)era * 146097 + doe - 719468;
}

bool rtc_chip_read(int64_t &utc)
{
    Wire.begin(BOARD_SDA, BOARD_SCL);
    Wire.beginTransmission(PCF);
    Wire.write(0x02);
    bool ok = Wire.endTransmission(false) == 0 && Wire.requestFrom(PCF, (uint8_t)7) == 7;
    uint8_t r[7] = {};
    if (ok) for (int i = 0; i < 7; i++) r[i] = Wire.read();
    Wire.end();
    if (!ok || (r[0] & 0x80)) return false;  // bit 7 = clock lost power, time invalid
    int year = 2000 + unbcd(r[6]), mon = unbcd(r[5] & 0x1F), day = unbcd(r[3] & 0x3F);
    if (year < 2025 || mon < 1 || mon > 12 || day < 1 || day > 31) return false;
    utc = days_from_civil(year, mon, day) * 86400 + unbcd(r[2] & 0x3F) * 3600 + unbcd(r[1] & 0x7F) * 60 +
          unbcd(r[0] & 0x7F);
    return true;
}

bool rtc_chip_write(int64_t utc)
{
    time_t t = (time_t)utc;
    struct tm tm;
    gmtime_r(&t, &tm);
    Wire.begin(BOARD_SDA, BOARD_SCL);
    Wire.beginTransmission(PCF);
    Wire.write(0x02);
    Wire.write(bcd(tm.tm_sec));  // also clears the "time invalid" bit
    Wire.write(bcd(tm.tm_min));
    Wire.write(bcd(tm.tm_hour));
    Wire.write(bcd(tm.tm_mday));
    Wire.write(tm.tm_wday);
    Wire.write(bcd(tm.tm_mon + 1));
    Wire.write(bcd(tm.tm_year % 100));
    bool ok = Wire.endTransmission() == 0;
    Wire.end();
    return ok;
}
