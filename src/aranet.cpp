#include "aranet.h"

// Layout of an Aranet4 "Smart Home integration" broadcast, after the company
// id (0x0702). Matches the decoder in Anrijs/Aranet4-Python:
//   0      flags (bit 5 = integrations enabled)
//   1..7   firmware version and reserved bytes
//   8..9   CO2 ppm            10..11 temperature x20 C
//   12..13 pressure x10 hPa   14 humidity %   15 battery %   16 status colour
//   17..18 interval s         19..20 seconds since measurement   21 counter
bool aranet_decode(const uint8_t *p, size_t len, Reading &out)
{
    if (len < 21) return false;          // 7 bytes = integrations switched off
    if (!(p[0] & (1 << 5))) return false;

    uint16_t co2 = p[8] | (p[9] << 8);
    uint16_t temp = p[10] | (p[11] << 8);
    uint8_t hum = p[14];
    // The sensor flags invalid values with high bits; reject anything absurd.
    if (co2 == 0 || co2 > 10000 || temp > 100 * 20 || hum > 100) return false;

    out.co2 = co2;
    out.temp20 = (int16_t)temp;
    out.humidity = hum;
    out.battery = p[15];
    out.interval = p[17] | (p[18] << 8);
    out.ago = p[19] | (p[20] << 8);
    return true;
}

#ifdef ARDUINO
#include <Arduino.h>
#include <NimBLEDevice.h>

static volatile bool s_found;
static Reading s_reading;
static char s_address[18];

const char *aranet_last_address() { return s_address; }

class ScanCallbacks : public NimBLEAdvertisedDeviceCallbacks {
    void onResult(NimBLEAdvertisedDevice *dev) override
    {
        if (s_found || !dev->haveManufacturerData()) return;
        std::string m = dev->getManufacturerData();
        if (m.size() < 2 || (uint8_t)m[0] != 0x02 || (uint8_t)m[1] != 0x07) return;
        if (ARANET_ADDRESS[0] && dev->getAddress().toString() != ARANET_ADDRESS) return;

        Reading r;
        if (aranet_decode((const uint8_t *)m.data() + 2, m.size() - 2, r)) {
            s_reading = r;
            strlcpy(s_address, dev->getAddress().toString().c_str(), sizeof s_address);
            s_found = true;
            // Stop listening from here (the Bluetooth task). Stopping from the
            // main task can free a result this task is still using.
            ble_gap_disc_cancel();
            Serial.printf("Aranet %s rssi %d\n", dev->getAddress().toString().c_str(), dev->getRSSI());
        } else {
            Serial.printf("Aranet %s heard, but no measurements in broadcast (%u bytes). "
                          "Is Smart Home integration on?\n",
                          dev->getAddress().toString().c_str(), (unsigned)m.size() - 2);
        }
    }
};

bool aranet_scan(Reading &out, uint32_t timeout_ms)
{
    static ScanCallbacks callbacks;
    s_found = false;

    NimBLEDevice::init("");
    NimBLEScan *scan = NimBLEDevice::getScan();
    scan->setAdvertisedDeviceCallbacks(&callbacks, true);
    scan->setActiveScan(false);  // listen only
    scan->setInterval(100);
    scan->setWindow(100);
    scan->setMaxResults(0);
    // The library ends the scan itself after the timeout, also on its own task.
    scan->start(timeout_ms / 1000, [](NimBLEScanResults) {}, false);

    uint32_t t0 = millis();
    while (!s_found && scan->isScanning() && millis() - t0 < timeout_ms + 2000) delay(20);
    delay(100);  // let the Bluetooth task finish with the last broadcast

    NimBLEDevice::deinit(true);

    if (s_found) out = s_reading;
    return s_found;
}
#endif
