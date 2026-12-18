#pragma once

// One sample is stored per wake-up, and HIST_DAYS of them are kept.
#define BIN_SECONDS 300
#define HIST_DAYS 16  // the widest view (2 days) plus USUAL_DAYS before it
#define HIST_BINS (HIST_DAYS * (86400 / BIN_SECONDS))

// How long to listen for an Aranet4 broadcast each wake-up before giving up.
#define SCAN_TIMEOUT_MS 30000

// Leave empty to use the first Aranet4 heard. Set to a lower-case address
// such as "aa:bb:cc:dd:ee:ff" if more than one Aranet is in range.
#define ARANET_ADDRESS ""

// 0 = Celsius, 1 = Fahrenheit
#define USE_FAHRENHEIT 0

// The "usual range" shadow: the average, plus and minus USUAL_SDS standard
// deviations, of the readings around the same time of day on the days before.
#define USUAL_DAYS 14           // how many earlier days to use, as far as there is data
#define USUAL_MIN_DAYS 3        // draw nothing with fewer days than this
#define USUAL_SDS 1
#define USUAL_AROUND_MINUTES 30 // "around the same time": this much either side

// The screen normally updates without flashing; ghosting builds up, so this
// often it does a full flashing refresh instead. 0 = always full.
#define FULL_REFRESH_MINUTES 60

// On external power the board also wakes between samples, each time the
// sensor has a new measurement, to refresh the current values.
// The board has no charge-detect line, so "external power" means: a USB host
// (computer) is connected, or the battery voltage is at charging level.
#define POWERED_REFRESH 1
#define POWERED_VOLTS 4.20f

// Where the buttons sit along the top edge of the screen (pixels from the
// left, screen the right way up), so the menu can point at them. From left to
// right the board has SENSOR_VN (IO21), STR_IO0 (IO0) and the reset button.
#define BUTTON_NEXT_X 611    // SENSOR_VN
#define BUTTON_SELECT_X 687  // STR_IO0

// --- Wi-Fi extras (only used once a network is set up from the menu) -------
#define TIMEZONE "KST-9"                    // POSIX TZ string: Korea, UTC+9
#define WEATHER_PLACE "Songpa-gu, Seoul"
#define WEATHER_LAT "37.5145"
#define WEATHER_LON "127.1059"
#define WEATHER_MINUTES 30                  // default fetch interval (menu: 30, 60, 120)
#define TIME_SYNC_HOURS 24                  // clock sync, on external power only
