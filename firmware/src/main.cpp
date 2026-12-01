// BZ10 add-on monitor, Stages A + B.
//
// Reads pump pressure and two temperatures, times shots from the pressure
// curve, and shows everything on the AZ-Touch display (and optionally on a
// web page). It only READS sensors: nothing here switches mains loads.

#include <Adafruit_ADS1X15.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include <Adafruit_MAX31855.h>
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "pressure.h"
#include "shot_timer.h"
#include "staleness.h"

#if __has_include("secrets.h")
#include "secrets.h"
#define HAVE_WIFI 1
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#else
#define HAVE_WIFI 0
#endif

namespace {

Adafruit_ILI9341 tft(cfg::kTftCs, cfg::kTftDc, cfg::kTftRst);
Adafruit_ADS1115 ads;
Adafruit_MAX31855 boilerTc(cfg::kBoilerTcCs);
Adafruit_MAX31855 groupTc(cfg::kGroupTcCs);

bz10::ShotTimer shotTimer(cfg::kShotTimer);
bz10::Staleness pressureAge(cfg::kSensorMaxAgeMs);
bz10::Staleness boilerAge(cfg::kSensorMaxAgeMs);
bz10::Staleness groupAge(cfg::kSensorMaxAgeMs);

bool adsOk = false;
float pressureBar = 0.0f;
float boilerC = NAN;
float groupC = NAN;

// Pressure history for the plot: one point per 250 ms, 60 s window.
constexpr int kPlotPoints = 240;
float plot[kPlotPoints];
int plotLen = 0;

// Last shots, newest first, for the web page.
constexpr int kShotLog = 10;
bz10::ShotResult shotLog[kShotLog];
int shotCount = 0;

// --- Sensors ---------------------------------------------------------------

void readPressure(uint32_t now) {
  if (!adsOk) return;
  float adcVolts = ads.computeVolts(ads.readADC_SingleEnded(cfg::kAdsChannel));
  bz10::PressureReading r = bz10::sensorVoltsToBar(adcVolts * cfg::kDividerRatio, cfg::kPressureSensor);
  if (r.fault) return;  // leave the value stale so the display shows "--"
  pressureBar = r.bar;
  pressureAge.markValid(now);
  if (shotTimer.update(now, pressureBar)) {
    for (int i = kShotLog - 1; i > 0; --i) shotLog[i] = shotLog[i - 1];
    shotLog[0] = shotTimer.lastShot();
    if (shotCount < kShotLog) ++shotCount;
  }
}

void readTemp(Adafruit_MAX31855& tc, float& out, bz10::Staleness& age, uint32_t now) {
  double c = tc.readCelsius();
  if (isnan(c)) return;  // open/shorted thermocouple: keep stale
  out = static_cast<float>(c);
  age.markValid(now);
}

// --- Display ---------------------------------------------------------------

constexpr int kPlotX = 30, kPlotY = 70, kPlotW = 280, kPlotH = 120;
constexpr float kPlotMaxBar = 12.0f;

void drawValue(int x, int y, int w, const char* text, uint16_t color, uint8_t size) {
  tft.fillRect(x, y, w, 8 * size, ILI9341_BLACK);
  tft.setCursor(x, y);
  tft.setTextSize(size);
  tft.setTextColor(color);
  tft.print(text);
}

void drawStatic() {
  tft.fillScreen(ILI9341_BLACK);
  tft.drawRect(kPlotX - 1, kPlotY - 1, kPlotW + 2, kPlotH + 2, ILI9341_DARKGREY);
  tft.setTextSize(1);
  tft.setTextColor(ILI9341_DARKGREY);
  for (int bar = 0; bar <= 12; bar += 3) {
    int y = kPlotY + kPlotH - static_cast<int>(bar / kPlotMaxBar * kPlotH);
    tft.setCursor(4, y - 3);
    tft.print(bar);
  }
  tft.setCursor(4, 200);
  tft.print("BOILER");
  tft.setCursor(110, 200);
  tft.print("GROUP");
  tft.setCursor(210, 200);
  tft.print("LAST SHOT");
}

void drawPlot() {
  tft.fillRect(kPlotX, kPlotY, kPlotW, kPlotH, ILI9341_BLACK);
  // 9 bar reference line
  int y9 = kPlotY + kPlotH - static_cast<int>(9.0f / kPlotMaxBar * kPlotH);
  tft.drawFastHLine(kPlotX, y9, kPlotW, 0x2945);
  for (int i = 1; i < plotLen; ++i) {
    int x0 = kPlotX + (i - 1) * kPlotW / kPlotPoints;
    int x1 = kPlotX + i * kPlotW / kPlotPoints;
    int ya = kPlotY + kPlotH - static_cast<int>(plot[i - 1] / kPlotMaxBar * kPlotH);
    int yb = kPlotY + kPlotH - static_cast<int>(plot[i] / kPlotMaxBar * kPlotH);
    tft.drawLine(x0, ya, x1, yb, ILI9341_CYAN);
  }
}

void formatTemp(char* buf, size_t n, float c, const bz10::Staleness& age, uint32_t now) {
  if (age.isStale(now)) snprintf(buf, n, "--");
  else snprintf(buf, n, "%.1fC", c);
}

void updateDisplay(uint32_t now) {
  static bool wasRunning = false;
  static uint32_t lastPlotMs = 0;
  char buf[32];

  bool running = shotTimer.running();
  if (running && !wasRunning) plotLen = 0;  // new shot: clear the plot
  wasRunning = running;

  // Pressure, big.
  if (pressureAge.isStale(now)) snprintf(buf, sizeof buf, adsOk ? "-- bar" : "no ADC");
  else snprintf(buf, sizeof buf, "%4.1f bar", pressureBar);
  drawValue(4, 8, 190, buf, ILI9341_WHITE, 4);

  // Shot timer, big.
  uint32_t ms = running ? shotTimer.elapsedMs(now) : shotTimer.lastShot().durationMs;
  snprintf(buf, sizeof buf, "%4.1fs", ms / 1000.0f);
  drawValue(200, 8, 120, buf, running ? ILI9341_GREEN : ILI9341_LIGHTGREY, 4);

  // Plot: sample while a shot runs.
  if (running && now - lastPlotMs >= 250 && plotLen < kPlotPoints) {
    lastPlotMs = now;
    plot[plotLen++] = pressureBar;
    drawPlot();
  }

  // Temperatures.
  formatTemp(buf, sizeof buf, boilerC, boilerAge, now);
  bool hot = !boilerAge.isStale(now) && boilerC >= cfg::kBoilerWarnC;
  drawValue(4, 212, 100, buf, hot ? ILI9341_RED : ILI9341_ORANGE, 2);
  formatTemp(buf, sizeof buf, groupC, groupAge, now);
  drawValue(110, 212, 95, buf, ILI9341_YELLOW, 2);

  // Last shot summary.
  if (shotCount > 0) {
    snprintf(buf, sizeof buf, "%.1fs %.1fb", shotLog[0].durationMs / 1000.0f, shotLog[0].peakBar);
    drawValue(210, 212, 110, buf, ILI9341_LIGHTGREY, 2);
  }
}

// --- Web page (only if secrets.h exists) -------------------------------------

#if HAVE_WIFI
WebServer server(80);

const char kPage[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>BZ10</title>
<style>body{font-family:system-ui;margin:16px;background:#111;color:#eee}b{font-size:2em}td{padding:4px 12px}</style>
</head><body><h1>BZ10</h1><p>Pressure <b id=p>-</b> bar &nbsp; Shot <b id=s>-</b> s</p>
<p>Boiler <b id=b>-</b> &deg;C &nbsp; Group <b id=g>-</b> &deg;C</p>
<h2>Last shots</h2><table id=t></table><script>
const f=v=>v===null?'--':v.toFixed(1);
async function tick(){try{const d=await(await fetch('/api/status')).json();
p.textContent=f(d.pressure_bar);s.textContent=f(d.shot_s);b.textContent=f(d.boiler_c);g.textContent=f(d.group_c);
t.innerHTML=d.shots.map(x=>`<tr><td>${x.duration_s.toFixed(1)} s</td><td>peak ${x.peak_bar.toFixed(1)} bar</td></tr>`).join('');
}catch(e){}setTimeout(tick,500)}tick();</script></body></html>)HTML";

void appendNum(String& s, const char* key, float v, bool stale) {
  s += '"';
  s += key;
  s += "\":";
  s += stale ? String("null") : String(v, 2);
}

void handleStatus() {
  uint32_t now = millis();
  String s = "{";
  appendNum(s, "pressure_bar", pressureBar, pressureAge.isStale(now));
  s += ',';
  appendNum(s, "boiler_c", boilerC, boilerAge.isStale(now));
  s += ',';
  appendNum(s, "group_c", groupC, groupAge.isStale(now));
  s += ",\"shot_running\":";
  s += shotTimer.running() ? "true" : "false";
  s += ',';
  appendNum(s, "shot_s", shotTimer.elapsedMs(now) / 1000.0f, false);
  s += ",\"shots\":[";
  for (int i = 0; i < shotCount; ++i) {
    if (i) s += ',';
    s += "{";
    appendNum(s, "duration_s", shotLog[i].durationMs / 1000.0f, false);
    s += ',';
    appendNum(s, "peak_bar", shotLog[i].peakBar, false);
    s += "}";
  }
  s += "]}";
  server.send(200, "application/json", s);
}

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);  // connects in the background
  MDNS.begin(HOSTNAME);
  server.on("/", [] { server.send_P(200, "text/html", kPage); });
  server.on("/api/status", handleStatus);
  server.begin();
}
#endif

}  // namespace

void setup() {
  Serial.begin(115200);

  // Deselect every SPI device before talking to any of them.
  for (int cs : {cfg::kTftCs, cfg::kTouchCs, cfg::kBoilerTcCs, cfg::kGroupTcCs}) {
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
  }
  pinMode(cfg::kTftBacklight, OUTPUT);
  digitalWrite(cfg::kTftBacklight, LOW);

  tft.begin();
  tft.setRotation(1);  // landscape, 320x240
  drawStatic();

  boilerTc.begin();
  groupTc.begin();

  Wire.begin(cfg::kI2cSda, cfg::kI2cScl);
  adsOk = ads.begin(cfg::kAdsAddress, &Wire);
  if (adsOk) {
    ads.setGain(GAIN_ONE);  // +/-4.096 V range covers the 3.0 V divider output
    ads.setDataRate(RATE_ADS1115_250SPS);
  } else {
    Serial.println("ADS1115 not found: check SDA/SCL wiring and address");
  }

#if HAVE_WIFI
  setupWifi();
#endif

  // Reboot if the loop ever hangs for more than 5 s.
  esp_task_wdt_config_t wdt{5000, 0, true};
  esp_task_wdt_reconfigure(&wdt);
  esp_task_wdt_add(nullptr);
}

void loop() {
  static uint32_t lastPressure = 0, lastTemp = 0, lastDisplay = 0;
  uint32_t now = millis();

  if (now - lastPressure >= cfg::kPressurePeriodMs) {
    lastPressure = now;
    readPressure(now);
  }
  if (now - lastTemp >= cfg::kTempPeriodMs) {
    lastTemp = now;
    readTemp(boilerTc, boilerC, boilerAge, now);
    readTemp(groupTc, groupC, groupAge, now);
  }
  if (now - lastDisplay >= cfg::kDisplayPeriodMs) {
    lastDisplay = now;
    updateDisplay(now);
  }
#if HAVE_WIFI
  server.handleClient();
#endif
  esp_task_wdt_reset();
}
