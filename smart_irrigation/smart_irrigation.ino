// IoT Based Smart Irrigation System
// ESP32-C3 or ESP32-C6, capacitive soil sensor, DHT11, SSD1306 OLED, relay and pump.
// Settings: config.h, plants.h and wifi_secrets.h. Web page: dashboard.h.

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <driver/gpio.h>
#include <qrcode.h>

#include "config.h"
#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#else
#include "wifi_secrets.example.h"
#endif
#include "pump_control.h"
#include "history.h"
#include "dashboard.h"

const uint8_t OLED_ADDRESS = 0x3C;
const uint32_t SOIL_INTERVAL_MS = 1000;
const uint32_t DHT_INTERVAL_MS = 2500;  // the DHT11 can't be read faster than this
const uint32_t OLED_INTERVAL_MS = 500;
const uint32_t PRINT_INTERVAL_MS = 5000;
const int MAX_REST_SECONDS = 3600;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
DHT dht(PIN_DHT, DHT11);
WebServer server(80);
Preferences settings;
PumpControl pump(PLANTS[0].start, PLANTS[0].stop,
                 PUMP_MAX_SECONDS * 1000UL, PUMP_REST_SECONDS * 1000UL);

History history;
int plant = 0;  // the chosen preset in plants.h, or CUSTOM_PLANT
const int CUSTOM_PLANT = PLANT_COUNT;
Plant customPlant = {"Custom", PLANTS[0].start, PLANTS[0].stop};
bool oledOk = false;
String address;             // the IP address of the dashboard
bool ownNetwork = false;    // true when the ESP32 made its own Wi-Fi network
bool qrShown = false;
uint32_t qrShownAt = 0;
bool demo = false;  // true while the readings are set by hand on the dashboard
bool soilOk = false;
int soilPercent = 0;
int soilMv = 0;
bool climateOk = false;
float temperature = 0;
float humidity = 0;

// ---------- Relay ----------

int relayLevel(bool on) {
  return (RELAY_ACTIVE_LOW ? !on : on) ? HIGH : LOW;
}

void setupRelay() {
  // Set the "off" level before the pin becomes an output, so the pump doesn't
  // switch on for a moment at startup. digitalWrite() is ignored before pinMode().
  gpio_set_level((gpio_num_t)PIN_RELAY, relayLevel(false));
  // A 5 V relay module that turns on with LOW may not see 3.3 V as "off". Open drain
  // releases the pin instead of driving 3.3 V, so the module pulls it up by itself.
  pinMode(PIN_RELAY, RELAY_ACTIVE_LOW ? OUTPUT_OPEN_DRAIN : OUTPUT);
  digitalWrite(PIN_RELAY, relayLevel(false));
}

const Plant &plantAt(int number) {
  return number == CUSTOM_PLANT ? customPlant : PLANTS[number];
}

// Applies the pump rules, then sets the relay to match.
void updatePump() {
  static bool wasOn = false;
  // Without the DHT11, fall back to the start point for normal weather.
  pump.startPercent = climateOk ? startPercentFor(plantAt(plant), temperature, humidity) : plantAt(plant).start;
  pump.stopPercent = plantAt(plant).stop;
  pump.update(soilOk, soilPercent, millis());
  digitalWrite(PIN_RELAY, relayLevel(pump.on));
  if (pump.on != wasOn) Serial.printf("Pump %s %s\n", pump.on ? "ON" : "OFF", pump.stopReason);
  wasOn = pump.on;
}

// ---------- Sensors ----------

void readSoil() {
  uint32_t total = 0;
  for (int i = 0; i < 16; i++) total += analogReadMilliVolts(PIN_SOIL);
  soilMv = total / 16;
  if (demo) return;
  soilOk = soilMv >= SOIL_MIN_VALID_MV;
  // More water gives a lower voltage.
  soilPercent = constrain(map(soilMv, SOIL_DRY_MV, SOIL_WET_MV, 0, 100), 0, 100);
}

void readClimate() {
  static int failures = 0;
  if (demo) return;
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) {
    // One bad reading is normal for a DHT11. Three in a row means a problem.
    if (++failures >= 3) climateOk = false;
    return;
  }
  failures = 0;
  humidity = h;
  temperature = t;
  climateOk = true;
}

void saveHistory() {
  history.add({(int16_t)lroundf(temperature * 10), (int8_t)soilPercent, (int8_t)lroundf(humidity),
               soilOk, climateOk, demo});
}

// ---------- OLED ----------

bool oledAnswers(int sda, int scl) {
  Wire.end();
  Wire.begin(sda, scl);
  // A check with the wires the wrong way round makes the display ignore the next
  // request, so one try isn't enough.
  for (int i = 0; i < 3; i++) {
    Wire.beginTransmission(OLED_ADDRESS);
    if (Wire.endTransmission() == 0) return true;
    delay(5);
  }
  return false;
}

void setupOled() {
  // The second try covers SDA and SCL being connected the other way round.
  oledOk = (oledAnswers(PIN_OLED_SDA, PIN_OLED_SCL) || oledAnswers(PIN_OLED_SCL, PIN_OLED_SDA))
           && oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false);
  if (!oledOk) {
    Serial.println("OLED not found, check its wiring");
    return;
  }
  oled.setRotation(OLED_ROTATION);
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextWrap(false);
}

void showMessage(const String &title, const String &line1, const String &line2) {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 4);
  oled.print(title);
  oled.setCursor(0, 26);
  oled.print(line1);
  oled.setCursor(0, 42);
  oled.print(line2);
  oled.display();
}

// Draws the code dark on a lit background, 2 pixels per square.
void drawQr(esp_qrcode_handle_t code) {
  int size = esp_qrcode_get_size(code);
  int width = size * 2;
  // On yellow and blue displays there is a thin gap between the colours. The code fits
  // inside the 48 blue rows, which are at the top when the display is upside down.
  int top = width > 44 ? (64 - width) / 2 : (OLED_ROTATION == 2 ? 4 : 18);
  oled.fillRect(0, 0, width + 16, 64, SSD1306_WHITE);
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (esp_qrcode_get_module(code, x, y)) oled.fillRect(8 + x * 2, top + y * 2, 2, 2, SSD1306_BLACK);
    }
  }
}

void printLines(int x, int y, const String &text) {  // 11 characters per line
  for (unsigned i = 0; i < text.length(); i += 11, y += 9) {
    oled.setCursor(x, y);
    oled.print(text.substring(i, i + 11));
  }
}

void showQr() {
  qrShown = true;
  qrShownAt = millis();
  if (!oledOk) return;
  oled.clearDisplay();
  esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func = drawQr;
  config.max_qrcode_version = 3;
  // In capitals the address fits the smallest QR code. Phones treat it the same.
  esp_qrcode_generate(&config, ("HTTP://" + address).c_str());

  oled.setTextSize(1);
  if (ownNetwork) {
    printLines(61, 0, "Join Wi-Fi:");
    printLines(61, 10, AP_NAME);
    printLines(61, 34, "then scan");
  } else {
    printLines(61, 0, "Scan for");
    printLines(61, 10, "dashboard");
  }
  printLines(61, 48, address);
  oled.display();
}

// The BOOT button shows the QR code, or closes it early.
void checkButton() {
  static bool wasDown = false;
  static uint32_t changedAt = 0;
  bool down = digitalRead(PIN_BUTTON) == LOW;
  if (down == wasDown || millis() - changedAt < 50) return;
  wasDown = down;
  changedAt = millis();
  if (!down) return;
  if (qrShown) qrShown = false;
  else showQr();
}

void showStatus() {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextSize(2);  // 10 characters per line, 4 lines

  oled.setCursor(0, 0);
  if (soilOk) oled.printf("Soil %d%%", soilPercent);
  else oled.print("Soil --");

  oled.setCursor(0, 16);
  if (climateOk) oled.printf("Temp %.1fC", temperature);
  else oled.print("Temp --");

  oled.setCursor(0, 32);
  if (climateOk) oled.printf("Humid %.0f%%", humidity);
  else oled.print("Humid --");

  oled.setCursor(0, 48);
  oled.printf("Pump %s", pump.on ? "ON" : "OFF");

  if (demo) {  // small mark in the corner: these readings are simulated
    oled.setTextSize(1);
    oled.setCursor(110, 4);
    oled.print("SIM");
  }
  oled.display();
}

// Prints the readings over USB, for checking the wiring from a PC.
void printStatus() {
  Serial.printf("%ssoil %s %d%% (%d mV) | DHT11 %s %.1fC %.0f%% | pump %s | automatic %s, starts at %d%%, wait %d s | OLED %s\n",
                demo ? "DEMO " : "",
                soilOk ? "ok" : "NO SIGNAL", soilPercent, soilMv,
                climateOk ? "ok" : "NO SIGNAL", temperature, humidity,
                pump.on ? "ON" : "OFF", pump.automatic ? "ON" : "OFF",
                pump.startPercent, pump.waitSeconds(millis()), oledOk ? "ok" : "NOT FOUND");
}

// ---------- Network and dashboard ----------

void setupWifi() {
  if (strlen(WIFI_NAME) > 0) {
    showMessage("Smart Irrigation", "Connecting to", WIFI_NAME);
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(HOST_NAME);
    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_SECONDS * 1000UL) delay(200);
  }

  if (WiFi.status() == WL_CONNECTED) {
    address = WiFi.localIP().toString();
  } else {
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_NAME, AP_PASSWORD);
    address = WiFi.softAPIP().toString();
    ownNetwork = true;
  }
  showQr();
  if (MDNS.begin(HOST_NAME)) MDNS.addService("http", "tcp", 80);
  Serial.println("Dashboard: http://" + address);
}

void sendStatus() {
  char soil[8] = "null", temp[12] = "null", hum[12] = "null", json[500];
  if (soilOk) snprintf(soil, sizeof soil, "%d", soilPercent);
  if (climateOk) {
    snprintf(temp, sizeof temp, "%.1f", temperature);
    snprintf(hum, sizeof hum, "%.0f", humidity);
  }
  snprintf(json, sizeof json,
           "{\"soil\":%s,\"soilMv\":%d,\"temperature\":%s,\"humidity\":%s,"
           "\"pump\":%s,\"automatic\":%s,\"stopReason\":\"%s\","
           "\"startPercent\":%d,\"stopPercent\":%d,\"maxSeconds\":%d,\"waitSeconds\":%d,"
           "\"restSeconds\":%d,\"demo\":%s,\"plant\":%d,\"plantStart\":%d,\"plantStop\":%d}",
           soil, soilMv, temp, hum, pump.on ? "true" : "false",
           pump.automatic ? "true" : "false", pump.stopReason,
           pump.startPercent, pump.stopPercent, PUMP_MAX_SECONDS,
           pump.waitSeconds(millis()), (int)(pump.restMs / 1000), demo ? "true" : "false",
           plant, plantAt(plant).start, plantAt(plant).stop);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

// Reads the "on" value of a request. Answers with an error and returns false if it's missing.
bool readOn(bool &on) {
  String value = server.arg("on");
  if (value != "0" && value != "1") {
    server.send(400, "text/plain", "Use on=1 or on=0");
    return false;
  }
  on = value == "1";
  return true;
}

// Reads a number from a request. Answers with an error and returns false if it's missing or out of range.
bool readNumber(const char *name, float low, float high, float &number) {
  String text = server.arg(name);
  char *end;
  float value = strtof(text.c_str(), &end);
  if (text.isEmpty() || *end || !(value >= low && value <= high)) {
    server.send(400, "text/plain", String(name) + " must be from " + String(low, 0) + " to " + String(high, 0));
    return false;
  }
  number = value;
  return true;
}

// Demo mode: the readings come from the dashboard instead of the sensors.
// It isn't remembered, so a restart always goes back to the real sensors.
void handleDemo() {
  bool on;
  if (!readOn(on)) return;
  if (on) {
    float soil, t, h;
    if (!readNumber("soil", 0, 100, soil) || !readNumber("temperature", 0, 50, t)
        || !readNumber("humidity", 0, 100, h)) return;
    demo = true;
    soilOk = climateOk = true;
    soilPercent = lroundf(soil);
    temperature = t;
    humidity = h;
  } else if (demo) {
    demo = false;
    climateOk = false;  // until the DHT11 is read again
    readSoil();
    readClimate();
  }
  updatePump();
  sendStatus();
}

// The graph data. "after" is the number of the first sample the page doesn't have yet,
// so after the first request only new samples are sent.
void sendHistory() {
  static const uint32_t boot = esp_random();  // tells the page that the ESP32 restarted
  uint32_t first = strtoul(server.arg("after").c_str(), nullptr, 10);
  if (first < history.oldest() || first > history.total) first = history.oldest();

  String json;
  json.reserve(100 + (history.total - first) * 18);
  json += String("{\"boot\":") + boot + ",\"interval\":" + HISTORY_INTERVAL_SECONDS + ",\"max\":" + HISTORY_POINTS
          + ",\"first\":" + first + ",\"points\":[";
  for (uint32_t i = first; i < history.total; i++) {
    const Sample &s = history.get(i);
    if (i > first) json += ',';
    json += '[';
    json += s.soilOk ? String(s.soil) : String("null");
    json += ',';
    json += s.climateOk ? String(s.temperature10 / 10.0f, 1) : String("null");
    json += ',';
    json += s.climateOk ? String(s.humidity) : String("null");
    json += s.demo ? ",1]" : ",0]";
  }
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json + "]}");
}

// The list of presets, for the dashboard buttons.
void sendPlants() {
  String json = "[";
  for (int i = 0; i <= CUSTOM_PLANT; i++) {
    if (i) json += ',';
    json += String("{\"name\":\"") + plantAt(i).name + "\"}";
  }
  server.send(200, "application/json", json + "]");
}

void handlePlant() {
  float number;
  if (!readNumber("plant", 0, CUSTOM_PLANT, number)) return;
  plant = (int)number;
  settings.putString("plant", plantAt(plant).name);
  updatePump();
  sendStatus();
}

// Sets the levels of the custom plant and switches to it.
void handleLevels() {
  float start, stop;
  if (!readNumber("start", 5, 95, start) || !readNumber("stop", 10, 100, stop)) return;
  if (!levelsValid((int)start, (int)stop)) {
    server.send(400, "text/plain", "stop must be at least 5 above start");
    return;
  }
  customPlant.start = (int)start;
  customPlant.stop = (int)stop;
  plant = CUSTOM_PLANT;
  settings.putInt("customStart", customPlant.start);
  settings.putInt("customStop", customPlant.stop);
  settings.putString("plant", customPlant.name);
  updatePump();
  sendStatus();
}

// The name is saved, not the number, so the list in plants.h can be reordered.
void loadPlant() {
  int start = settings.getInt("customStart", 0), stop = settings.getInt("customStop", 0);
  if (levelsValid(start, stop)) {
    customPlant.start = start;
    customPlant.stop = stop;
  }
  String name = settings.getString("plant", "");
  for (int i = 0; i <= CUSTOM_PLANT; i++) {
    if (name == plantAt(i).name) plant = i;
  }
}

// The delay between automatic runs.
void handleDelay() {
  float seconds;
  if (!readNumber("seconds", 0, MAX_REST_SECONDS, seconds)) return;
  pump.restMs = (uint32_t)seconds * 1000UL;
  settings.putInt("restSeconds", (int)seconds);
  updatePump();
  sendStatus();
}

// Automatic watering is remembered after a power cut. The pump itself always starts off.
void saveMode() {
  if (settings.getBool("automatic", false) != pump.automatic) settings.putBool("automatic", pump.automatic);
}

void setupServer() {
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML); });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/pump", HTTP_POST, [] {
    bool on;
    if (!readOn(on)) return;
    pump.setManual(on, millis());
    updatePump();
    saveMode();
    sendStatus();
  });
  server.on("/api/automatic", HTTP_POST, [] {
    bool on;
    if (!readOn(on)) return;
    pump.setAutomatic(on, millis());
    updatePump();
    saveMode();
    sendStatus();
  });
  server.on("/api/demo", HTTP_POST, handleDemo);
  server.on("/api/history", HTTP_GET, sendHistory);
  server.on("/api/plants", HTTP_GET, sendPlants);
  server.on("/api/plant", HTTP_POST, handlePlant);
  server.on("/api/levels", HTTP_POST, handleLevels);
  server.on("/api/delay", HTTP_POST, handleDelay);
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

// ---------- Main program ----------

void setup() {
  setupRelay();
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.begin(115200);
  dht.begin();
  setupOled();
  readSoil();
  settings.begin("irrigation");
  loadPlant();
  pump.restMs = constrain(settings.getInt("restSeconds", PUMP_REST_SECONDS), 0, MAX_REST_SECONDS) * 1000UL;
  setupWifi();
  if (settings.getBool("automatic", false)) {
    // Automatic watering needs the weather, so wait for the DHT11 (up to 3 tries).
    for (int i = 0; i < 3 && !climateOk; i++) {
      delay(DHT_INTERVAL_MS);
      readClimate();
    }
    pump.setAutomatic(true, millis());
  }
  setupServer();
}

void loop() {
  static uint32_t lastSoil = 0, lastClimate = 0, lastOled = 0, lastPrint = 0, lastHistory = 0;
  uint32_t now = millis();

  if (now - lastSoil >= SOIL_INTERVAL_MS) {
    lastSoil = now;
    readSoil();
  }
  if (now - lastClimate >= DHT_INTERVAL_MS) {
    lastClimate = now;
    readClimate();
  }
  updatePump();
  if (now - lastHistory >= HISTORY_INTERVAL_SECONDS * 1000UL) {
    lastHistory = now;
    saveHistory();
  }
  checkButton();
  if (qrShown && millis() - qrShownAt >= QR_SECONDS * 1000UL) qrShown = false;
  if (!qrShown && now - lastOled >= OLED_INTERVAL_MS) {
    lastOled = now;
    showStatus();
  }
  if (now - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = now;
    printStatus();
  }
  server.handleClient();
  delay(2);
}
