#pragma once
// All project settings live here. Wi-Fi names and passwords are in wifi_secrets.h.

// ---------- Pins (same on ESP32-C3 and ESP32-C6, see docs/circuit.png) ----------
#define PIN_SOIL     0
#define PIN_DHT      3
#define PIN_OLED_SDA 4
#define PIN_OLED_SCL 5
#define PIN_RELAY    7
#define PIN_BUTTON   9  // the BOOT button on the board

// ---------- Display ----------
// 0 = normal, 2 = upside down (180 degrees). The layout doesn't fit sideways (1 or 3).
#define OLED_ROTATION 2
// How long the QR code of the dashboard stays on the display. Press BOOT to see it again.
#define QR_SECONDS 20

// ---------- Relay ----------
// 1 = relay turns on when IN is LOW, 0 = relay turns on when IN is HIGH.
// If the pump runs while the display says OFF, change this value.
#define RELAY_ACTIVE_LOW 1

// ---------- Soil sensor calibration ----------
// The dashboard shows the live sensor reading in mV. Write down the value with
// the sensor in dry soil and in wet soil, then put the two numbers here.
#define SOIL_DRY_MV 2200
#define SOIL_WET_MV 1000
// Below this the sensor is treated as disconnected.
#define SOIL_MIN_VALID_MV 300

// ---------- Automatic watering ----------
// The moisture levels for each plant are in plants.h.
#define PUMP_MAX_SECONDS   60   // the pump never runs longer than this in one go
#define PUMP_REST_SECONDS  10   // delay between automatic runs, until it's changed on the dashboard

// Temperature and humidity move the start point. Hot, dry air dries plants faster,
// so watering starts earlier. In cool, humid air it starts later.
#define NORMAL_TEMPERATURE   25    // C
#define NORMAL_HUMIDITY      60    // %
#define START_PER_DEGREE     1.0   // added to the start point for each degree above normal
#define START_PER_HUMIDITY   0.2   // added for each 1% of humidity below normal
#define WEATHER_MAX_RAISE    15    // weather never raises the start point by more than this
#define WEATHER_MAX_LOWER    10    // or lowers it by more than this

// ---------- Graphs ----------
// 720 points, 5 seconds apart, cover the last hour. They use about 6 KB of RAM.
#define HISTORY_POINTS 720
#define HISTORY_INTERVAL_SECONDS 5

// ---------- Network ----------
#define WIFI_TIMEOUT_SECONDS 20
#define HOST_NAME "irrigation"  // dashboard address: http://irrigation.local
