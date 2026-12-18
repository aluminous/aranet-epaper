# Aranet4 e-paper display

Firmware for a LilyGo T5 4.7" e-paper board (ESP32-S3, "Screen-4.7-S3") that
charts the last 48 hours of CO2, temperature and humidity from an Aranet4
sensor. It only listens: the Aranet4 must have **Smart Home integration**
switched on so that it broadcasts its measurements over Bluetooth.

![24 hour view](preview-24h.png)

## What it does

- Wakes from deep sleep every 5 minutes, listens for the sensor's broadcast,
  stores one sample (kept in flash, 16 days) and redraws without flashing the
  screen. A full refresh runs once an hour.
- On external power it also refreshes each time the sensor has a new reading.
- Marks the highest and lowest value in view; the time axis shows clock times
  once the clock is set.
- Draws antialiased chart lines, 1 to 4 px thick (set in the menu).
- Draws a grey "shadow" behind the data, chosen in the menu: the same hours of
  the previous day (in views of 24 h or less), the usual range for the time of
  day (average ± one standard deviation over up to 14 earlier days), or nothing.
- Shows humidity as relative (%), absolute (g/m³, "AH") or dew point, indoors
  and out.
- Shows the sensor's and the board's battery level.
- After any reset or power-up, first shows a sunrise with the build date and
  the restart reason, so that resets can be spotted.
- Optional Wi-Fi (joined with WPS): clock sync, and outdoor temperature,
  humidity and PM2.5/PM10 from [Open-Meteo](https://open-meteo.com).

## Buttons

| Button | On the chart | In the menu |
| --- | --- | --- |
| IO21 ("SENSOR_VN") | open the menu | next line |
| IO0 / BOOT ("STR_IO0") | cycle 24 h, 12 h, 6 h, 48 h | select |

The buttons sit along the top edge, from the left: SENSOR_VN, STR_IO0 and
reset. The menu marks what each one does with a pointer just below it
(positions set in `src/config.h`). Holding either button in the menu returns
to the chart.

Menu: shadow type and its grey level, line thickness, humidity type, Wi-Fi (WPS), outdoor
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
