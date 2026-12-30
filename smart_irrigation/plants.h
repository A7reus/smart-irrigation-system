#pragma once

// Plant presets for the dashboard. To add a plant, add a line. The dashboard also has a
// "Custom" plant, whose levels are set there.
//
// start: water at or below this soil moisture (%), in normal weather
// stop:  stop watering at or above this soil moisture (%)
//
// The crop start points come from FAO Irrigation and Drainage Paper 56, Table 22:
// start = 100 - depletion fraction p in percent (tomato: p = 0.40, so 60%).
// They treat 100% as fully watered soil and 0% as dry soil, so calibrate the sensor
// (config.h). "General" and "Cactus" are estimates, they are not in that table.
struct Plant {
  const char *name;
  int start;
  int stop;
};

constexpr Plant PLANTS[] = {
  {"General", 30, 60},  // the first one is used until another is chosen
  {"Tomato",  60, 90},
  {"Pepper",  70, 90},
  {"Potato",  65, 90},
  {"Maize",   45, 90},
  {"Rice",    80, 95},
  {"Cactus",  15, 40},
};
constexpr int PLANT_COUNT = sizeof(PLANTS) / sizeof(PLANTS[0]);

constexpr bool levelsValid(int start, int stop) {
  return start >= 5 && start + 5 <= stop && stop <= 100;
}
constexpr bool plantsValid(int i = 0) {
  return i == PLANT_COUNT || (levelsValid(PLANTS[i].start, PLANTS[i].stop) && plantsValid(i + 1));
}
static_assert(plantsValid(), "plants.h: start must be 5 or more, and stop at least 5 above it");
