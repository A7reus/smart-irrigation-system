#pragma once
#include <stdint.h>
#include "config.h"

// Past readings for the dashboard graphs. They are kept in RAM only: RAM doesn't wear
// out, but the history is lost when the ESP32 restarts.
struct Sample {
  int16_t temperature10;  // tenths of a degree
  int8_t soil;            // %
  int8_t humidity;        // %
  bool soilOk;
  bool climateOk;
  bool demo;              // set by hand on the dashboard
};

struct History {
  Sample samples[HISTORY_POINTS];
  uint32_t total = 0;  // samples taken since startup, including overwritten ones

  // When full, the oldest sample is overwritten.
  void add(const Sample &sample) { samples[total++ % HISTORY_POINTS] = sample; }
  // Samples are numbered from 0 since startup. This is the oldest one still kept.
  uint32_t oldest() const { return total > HISTORY_POINTS ? total - HISTORY_POINTS : 0; }
  const Sample &get(uint32_t number) const { return samples[number % HISTORY_POINTS]; }
};
