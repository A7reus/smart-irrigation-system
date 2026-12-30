#pragma once
#include <stdint.h>
#include <math.h>
#include "config.h"
#include "plants.h"

// The soil moisture at which watering starts, for this plant and the current weather.
inline int startPercentFor(const Plant &plant, float temperature, float humidity) {
  float shift = (temperature - NORMAL_TEMPERATURE) * START_PER_DEGREE
                + (NORMAL_HUMIDITY - humidity) * START_PER_HUMIDITY;
  if (shift > WEATHER_MAX_RAISE) shift = WEATHER_MAX_RAISE;
  if (shift < -WEATHER_MAX_LOWER) shift = -WEATHER_MAX_LOWER;
  int start = lroundf(plant.start + shift);
  if (start < 5) return 5;
  if (start > plant.stop - 5) return plant.stop - 5;  // always leave room to water
  return start;
}

// Decides when the pump runs. It has no hardware code, so it can be tested on a PC.
struct PumpControl {
  // Settings
  int startPercent;
  int stopPercent;
  uint32_t maxRunMs;
  uint32_t restMs;  // delay between automatic runs, can change at any time

  // State
  bool on = false;
  bool automatic = false;
  const char *stopReason = "";  // why the last run ended: "", "limit", "wet", "sensor"
  uint32_t startedAt = 0;
  uint32_t stoppedAt = 0;
  bool resting = false;

  PumpControl(int startPct, int stopPct, uint32_t maxMs, uint32_t restMillis)
    : startPercent(startPct), stopPercent(stopPct), maxRunMs(maxMs), restMs(restMillis) {}

  // Seconds until automatic watering may start the pump again, 0 if it may start now.
  int waitSeconds(uint32_t now) const {
    if (!automatic || on || !resting || now - stoppedAt >= restMs) return 0;
    return (restMs - (now - stoppedAt) + 999) / 1000;
  }

  // The pump button. Using it always turns automatic watering off.
  void setManual(bool want, uint32_t now) {
    automatic = false;
    if (want) start(now);
    else stop("", now);
  }

  void setAutomatic(bool want, uint32_t now) {
    if (want == automatic) return;
    automatic = want;
    resting = false;
    if (!want) stop("", now);
  }

  // Call often. soilOk is false when the soil sensor can't be read.
  void update(bool soilOk, int soilPercent, uint32_t now) {
    if (on && now - startedAt >= maxRunMs) stop("limit", now);
    if (resting && now - stoppedAt >= restMs) resting = false;
    if (!automatic) return;

    if (!soilOk) {
      if (on) stop("sensor", now);
    } else if (on) {
      if (soilPercent >= stopPercent) stop("wet", now);
    } else if (soilPercent <= startPercent && !resting) {
      start(now);
    }
  }

private:
  void start(uint32_t now) {
    if (on) return;
    on = true;
    startedAt = now;
    stopReason = "";
  }
  void stop(const char *reason, uint32_t now) {
    if (!on) return;
    on = false;
    stoppedAt = now;
    stopReason = reason;
    resting = true;
  }
};
