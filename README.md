# Aranet4 e-paper display

Firmware for a LilyGo T5 4.7" e-paper board (ESP32-S3, "Screen-4.7-S3") that
charts the last 48 hours of CO2, temperature and humidity from an Aranet4
sensor. It only listens: the Aranet4 must have **Smart Home integration**
switched on so that it broadcasts its measurements over Bluetooth.

![24 hour view](preview-24h.png)

## What it does

- Wakes from deep sleep every 5 minutes, listens for the sensor's broadcast,
  stores one sample (kept in flash, 14 days) and redraws without flashing the
  screen. A full refresh runs once an hour.
- On external power it also refreshes each time the sensor has a new reading.
- Marks the highest and lowest value in view, and in views of 24 h or less
  draws the same hours of the previous day in grey.
- Shows the sensor's and the board's battery level.
- Optional Wi-Fi (joined with WPS): clock sync, and outdoor temperature,
  humidity and PM2.5/PM10 from [Open-Meteo](https://open-meteo.com).

## Buttons

| Button | On the chart | In the menu |
| --- | --- | --- |
| IO21 ("SENSOR_VN") | open the menu | next line |
| IO0 / BOOT ("STR_IO0") | cycle 24 h, 12 h, 6 h, 48 h | select |

Holding either button in the menu returns to the chart.

Menu: previous-day trace on/off and its grey level, Wi-Fi (WPS), outdoor
weather mode and interval, connection info, build info.

## Build and flash

Needs [PlatformIO](https://platformio.org).

```
pio run -t upload
```

The board sleeps most of the time and its USB port disappears with it. If the
upload cannot find the port, hold BOOT, tap RST, release BOOT, then upload.

Settings live in `src/config.h`: sample interval, sensor address filter,
Celsius/Fahrenheit, time zone and the weather location.

`tools/preview.sh` renders the screens on a computer with made-up data, to
check layout changes without flashing.

## Case

`case/` has a 3D-printable, screwless desk case that tilts the screen back
65°: OpenSCAD source, ready-to-print STLs and a quick fit-test piece. See
[case/README.md](case/README.md).

## Notes

- The Wi-Fi password is stored on the board unencrypted.
- Weather requests use HTTPS without checking the server certificate.
- IO0 is both the BOOT button and the display's control strobe, so the display
  cannot be redrawn while that button is held.

## Licence

MIT, see [LICENSE](LICENSE). The board definition in `boards/` comes from
[LilyGo-EPD47](https://github.com/Xinyuan-LilyGO/LilyGo-EPD47).
