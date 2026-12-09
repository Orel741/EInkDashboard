// E-ink dashboard for the TRMNL 7.5" (OG) DIY kit: Seeed XIAO ESP32-S3 Plus +
// 800x480 black/white panel (UC8179, GDEY075T7).
//
// Two kinds of wake-up:
//  * data update (every `refreshMin` minutes): Wi-Fi, time sync, weather from
//    Open-Meteo, departures from IDOS, full refresh of the panel;
//  * clock tick (every other minute, no Wi-Fi): redraw from the data kept in RTC
//    memory with a partial refresh, so only the changed pixels (clock digits,
//    "in N min") flip. After `maxPartial` partial refreshes a full one is done
//    to clear ghosting.
//
// Buttons on the kit (they also wake it up):
//   D1 (GPIO2)  refresh now
//   D2 (GPIO3)  press: next look (Klasický → Widgety → Hodiny → …)
//               hold for a second: status page (battery, Wi-Fi, memory), then back
//   D4 (GPIO5)  settings: opens the "EInk-Dashboard" Wi-Fi with a settings page
#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <GxEPD2_BW.h>

#include "model.h"
#include "settings.h"
#include "departures.h"
#include "weather.h"
#include "ui.h"
#include "net.h"
#include "portal.h"

// ---- pins (Seeed TRMNL 7.5" OG DIY kit) ----
static const int PIN_EPD_SCK = 7, PIN_EPD_MOSI = 9, PIN_EPD_CS = 44, PIN_EPD_DC = 10, PIN_EPD_RST = 38,
                 PIN_EPD_BUSY = 4;
static const int PIN_BAT_ADC = 1, PIN_BAT_EN = 6;
static const gpio_num_t BTN_REFRESH = GPIO_NUM_2, BTN_INFO = GPIO_NUM_3, BTN_SETUP = GPIO_NUM_5;
static const char* FIRMWARE_VERSION = "1.0";

static const char* TZ_BRNO = "CET-1CEST,M3.5.0,M10.5.0/3";
static const size_t PAGE_MAX = 512 * 1024;  // IDOS page is ~130-250 kB
static const unsigned long PORTAL_TIMEOUT_MS = 10 * 60 * 1000;

static GxEPD2_750_GDEY075T7 epd(PIN_EPD_CS, PIN_EPD_DC, PIN_EPD_RST, PIN_EPD_BUSY);
static GFXcanvas1* canvas = nullptr;  // 800x480 frame buffer, bit set = white

// ---- kept across deep sleep (RTC memory) ----
RTC_DATA_ATTR static Screen cache;        // last downloaded data
RTC_DATA_ATTR static bool cacheValid = false;
RTC_DATA_ATTR static time_t shownAt = 0;  // `now` of the frame currently on the glass
RTC_DATA_ATTR static bool shownValid = false;
RTC_DATA_ATTR static int partialCount = 0;
RTC_DATA_ATTR static int wifiFailures = 0;
RTC_DATA_ATTR static bool nightShown = false;

static Settings cfg;

// ------------------------------------------------------------------ display
static void displayBegin(bool initial) {
  SPI.begin(PIN_EPD_SCK, -1, PIN_EPD_MOSI, PIN_EPD_CS);
  epd.selectSPI(SPI, SPISettings(4000000, MSBFIRST, SPI_MODE0));
  epd.init(0, initial, 2, false);
}

static void canvasBegin() {
  if (!canvas) {
    canvas = new GFXcanvas1(SCREEN_W, SCREEN_H);
  }
}

static void fullRefresh() {
  displayBegin(true);
  epd.writeImage(canvas->getBuffer(), 0, 0, SCREEN_W, SCREEN_H);
  epd.refresh(false);
  epd.hibernate();
  partialCount = 0;
}

static void showScreen(Screen& s) {
  canvasBegin();
  drawScreen(*canvas, s);
  fullRefresh();
  shownAt = s.now;
  shownValid = true;
}

static void showNotice(const char* title, const char* const* lines, int n) {
  canvasBegin();
  drawNotice(*canvas, title, lines, n);
  fullRefresh();
  shownValid = false;  // the next frame must be a full refresh
}

// Redraws the cached screen at a new time with a differential (partial) refresh.
// The controller forgot the old image in deep sleep, so it is drawn again first.
static void clockTick(time_t now) {
  canvasBegin();
  bool full = !shownValid || partialCount >= cfg.maxPartial;
  if (full) {
    cache.now = now;
    showScreen(cache);
    return;
  }
  displayBegin(false);
  cache.now = shownAt;
  drawScreen(*canvas, cache);
  epd.writeImageToPrevious(canvas->getBuffer(), 0, 0, SCREEN_W, SCREEN_H);
  cache.now = now;
  drawScreen(*canvas, cache);
  epd.writeImage(canvas->getBuffer(), 0, 0, SCREEN_W, SCREEN_H);
  epd.refresh(0, 0, SCREEN_W, SCREEN_H);
  epd.hibernate();
  partialCount++;
  shownAt = now;
}

// ------------------------------------------------------------------ battery
static float batteryVolts = 0;

static int batteryPercent() {
  pinMode(PIN_BAT_EN, OUTPUT);
  digitalWrite(PIN_BAT_EN, HIGH);
  delay(10);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);
  long sum = 0;
  for (int i = 0; i < 30; i++) { sum += analogRead(PIN_BAT_ADC); delayMicroseconds(100); }
  digitalWrite(PIN_BAT_EN, LOW);
  float v = (sum / 30.0f) / 4095.0f * 3.6f * 2.0f * 0.968f;  // divider + Seeed calibration
  batteryVolts = v;
  Serial.printf("Battery %.2f V\n", v);
  if (v < 2.5f) return -1;  // no battery connected
  // Li-ion discharge curve, roughly.
  static const float V[] = {3.30f, 3.60f, 3.70f, 3.75f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
  static const int P[] = {0, 10, 25, 40, 55, 70, 80, 92, 100};
  if (v <= V[0]) return 0;
  for (int i = 1; i < 9; i++)
    if (v <= V[i]) return P[i - 1] + (int)((v - V[i - 1]) / (V[i] - V[i - 1]) * (P[i] - P[i - 1]));
  return 100;
}

// ------------------------------------------------------------------ sleep
static void sleepFor(uint32_t seconds) {
  if (seconds < 20) seconds = 20;
  Serial.printf("Sleeping %u s\n", seconds);
  Serial.flush();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  uint64_t mask = 0;
  for (gpio_num_t b : {BTN_REFRESH, BTN_INFO, BTN_SETUP}) {
    rtc_gpio_init(b);
    rtc_gpio_set_direction(b, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en(b);
    rtc_gpio_pulldown_dis(b);
    mask |= 1ULL << b;
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // keep pull-ups during sleep
  esp_sleep_enable_ext1_wakeup(mask, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_sleep_enable_timer_wakeup((uint64_t)seconds * 1000000ULL);
  esp_deep_sleep_start();
}

static int secOfDay(const struct tm& t) { return t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec; }

// Seconds until the next wake: the next minute with the clock on, otherwise the
// next whole refresh interval. Sleeps through the night pause.
static uint32_t secondsUntilNext(time_t now) {
  struct tm t;
  localtime_r(&now, &t);
  int s = secOfDay(t);
  if (isNight(cfg, t)) {
    int until = cfg.nightEndHour * 3600 - s;
    if (until <= 0) until += 24 * 3600;
    return until + 2;
  }
  int step = cfg.showClock ? 60 : (cfg.refreshMin > 0 ? cfg.refreshMin : 5) * 60;
  int next = (s / step + 1) * step;
  return next - s + 1;  // a second late, so the minute has surely turned
}

// ------------------------------------------------------------------ network
static bool connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(cfg.wifiSsid, cfg.wifiPass);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) delay(100);
  Serial.printf("Wi-Fi %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "failed");
  return WiFi.status() == WL_CONNECTED;
}

static bool syncTime() {
  configTzTime(TZ_BRNO, "pool.ntp.org", "time.cloudflare.com");
  struct tm t;
  return getLocalTime(&t, 10000);
}

static void fetchWeather(Screen& s) {
  char path[512];
  weatherPath(cfg.lat, cfg.lon, path, sizeof(path));
  char* body = nullptr;
  long len = httpsGet("api.open-meteo.com", path, &body, 32 * 1024);
  Weather w;
  if (len > 0 && parseWeather(body, w)) s.weather = w;  // keep the old forecast on failure
  free(body);
}

static void fetchBoards(Screen& s, const BoardConfig* boards, int count) {
  s.boardCount = count;
  char* page = nullptr;
  long len = -1;
  const char* pageStop = nullptr;
  for (int i = 0; i < count; i++) {
    Board& b = s.boards[i];
    if (!pageStop || strcmp(pageStop, boards[i].stop) != 0) {  // reuse the page for the same stop
      free(page);
      char path[256];
      idosPath(boards[i].stop, path, sizeof(path));
      len = httpsGet("idos.cz", path, &page, PAGE_MAX);
      pageStop = boards[i].stop;
    }
    if (len > 0) {
      parseIdos(page, len, boards[i], s.fetchedAt, b);
      Serial.printf("%s: %d departures\n", boards[i].title, b.count);
    } else {
      strncpy(b.title, boards[i].title, sizeof(b.title) - 1);
      b.title[sizeof(b.title) - 1] = '\0';
      b.ok = false;
      b.count = 0;
    }
  }
  free(page);
}

// Full data update. Returns false when there was no network.
static bool dataUpdate(bool userWake) {
  if (WiFi.status() != WL_CONNECTED && !connectWifi()) {
    wifiFailures++;
    if (wifiFailures == 3) {  // tell once, then keep trying quietly
      char l1[96];
      snprintf(l1, sizeof(l1), "Nedaří se připojit k síti „%s“.", cfg.wifiSsid);
      const char* lines[] = {l1, "Zkouším to dál.", "Pro změnu Wi-Fi zmáčkni tlačítko D4."};
      showNotice("Wi-Fi nedostupná", lines, 3);
    }
    return false;
  }
  wifiFailures = 0;
  if (!syncTime()) return false;

  time_t now = time(nullptr);
  struct tm local;
  localtime_r(&now, &local);

  Screen& s = cache;
  if (!cacheValid) memset(&s, 0, sizeof(s));
  s.now = now;
  s.fetchedAt = now;
  s.showClock = cfg.showClock;
  s.look = cfg.look;
  strncpy(s.place, cfg.place, sizeof(s.place) - 1);
  s.nightEndHour = cfg.nightEndHour;
  s.message[0] = '\0';
  s.batteryPct = batteryPercent();
  fetchWeather(s);

  s.night = isNight(cfg, local) && !userWake;
  if (s.night) {
    s.boardCount = 0;
    nightShown = true;
  } else {
    nightShown = false;
    bool morning = isMorningMode(cfg, local);
    s.morningMode = morning;
    if (morning && cfg.morningCount > 0) fetchBoards(s, cfg.morning, cfg.morningCount);
    else fetchBoards(s, cfg.other, cfg.otherCount);
  }
  if (s.batteryPct >= 0 && s.batteryPct <= 10)
    snprintf(s.message, sizeof(s.message), "Slabá baterie (%d %%) – nabij mě", s.batteryPct);
  cacheValid = true;
  showScreen(s);
  return true;
}

// ------------------------------------------------------------------ status page
static void showInfo() {
  bool online = connectWifi();
  if (online) syncTime();
  int pct = batteryPercent();
  char bat[32], ssid[40], rssi[32], ip[24], last[16], next[16], mem[40];
  if (pct >= 0) snprintf(bat, sizeof(bat), "%d %% (%.2f V)", pct, batteryVolts);
  else snprintf(bat, sizeof(bat), "není připojená");
  snprintf(ssid, sizeof(ssid), "%s%s", cfg.wifiSsid, online ? "" : " (nepřipojeno)");
  if (online) {
    int r = WiFi.RSSI();
    snprintf(rssi, sizeof(rssi), "%d dBm (%s)", r, r > -60 ? "výborný" : r > -70 ? "dobrý" : r > -80 ? "slabý" : "špatný");
    snprintf(ip, sizeof(ip), "%s", WiFi.localIP().toString().c_str());
  } else {
    strcpy(rssi, "–");
    strcpy(ip, "–");
  }
  struct tm t;
  if (cacheValid) {
    localtime_r(&cache.fetchedAt, &t);
    snprintf(last, sizeof(last), "%d:%02d", t.tm_hour, t.tm_min);
  } else {
    strcpy(last, "–");
  }
  time_t nextAt = (cacheValid ? cache.fetchedAt : time(nullptr)) + cfg.refreshMin * 60;
  localtime_r(&nextAt, &t);
  snprintf(next, sizeof(next), "%d:%02d", t.tm_hour, t.tm_min);
  snprintf(mem, sizeof(mem), "%u kB + %u kB PSRAM", (unsigned)(ESP.getFreeHeap() / 1024),
           (unsigned)(ESP.getFreePsram() / 1024));
  const char* labels[] = {"Baterie", "Wi-Fi", "Signál", "IP adresa", "Poslední data", "Další aktualizace",
                          "Volná paměť", "Firmware"};
  const char* values[] = {bat, ssid, rssi, ip, last, next, mem, FIRMWARE_VERSION};
  canvasBegin();
  drawInfo(*canvas, "Stav zařízení", labels, values, 8);
  fullRefresh();
  shownValid = false;
  delay(8000);
}

// ------------------------------------------------------------------ setup mode
static void enterSetup() {
  const char* lines[] = {
      "1. Na telefonu se připoj k Wi-Fi síti  EInk-Dashboard",
      "2. Stránka s nastavením se otevře sama (jinak otevři 192.168.4.1)",
      "3. Vyplň Wi-Fi a zastávky a dej Uložit",
      "",
      "Bez změny se po 10 minutách vrátí k odjezdům.",
  };
  showNotice("Nastavení", lines, 5);
  cacheValid = false;  // settings may change what the boards show
  runPortal(cfg, PORTAL_TIMEOUT_MS);
  if (cfg.wifiSsid[0]) ESP.restart();
  const char* idle[] = {"Displej zatím nemá nastavenou Wi-Fi.", "Pro nastavení zmáčkni tlačítko D4."};
  showNotice("Nenastaveno", idle, 2);
  sleepFor(24 * 3600);
}

// ------------------------------------------------------------------ main
void setup() {
  Serial.begin(115200);
  setenv("TZ", TZ_BRNO, 1);
  tzset();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  uint64_t pressed = cause == ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0;
  for (gpio_num_t b : {BTN_REFRESH, BTN_INFO, BTN_SETUP}) rtc_gpio_deinit(b);
  pinMode(BTN_SETUP, INPUT_PULLUP);
  delay(5);
  bool setupHeld = digitalRead(BTN_SETUP) == LOW;  // also works when held during reset
  if (cause != ESP_SLEEP_WAKEUP_TIMER && cause != ESP_SLEEP_WAKEUP_EXT1) {
    cacheValid = false;  // power-on or reset: start clean
    shownValid = false;
  }

  bool stored = loadSettings(cfg);
  if (!stored || !cfg.wifiSsid[0] || (pressed & (1ULL << BTN_SETUP)) || setupHeld) enterSetup();

  bool userWake = pressed != 0;
  time_t now = time(nullptr);
  bool timeValid = now > 1700000000;

  if (pressed & (1ULL << BTN_INFO)) {
    pinMode(BTN_INFO, INPUT_PULLUP);
    delay(800);
    if (digitalRead(BTN_INFO) == LOW) {
      showInfo();  // held: status page, then fall through to a fresh dashboard
    } else {
      // Short press: switch to the next look and redraw from the cached data.
      cfg.look = (cfg.look + 1) % LOOK_COUNT;
      saveSettings(cfg);
      if (cacheValid && timeValid) {
        cache.look = cfg.look;
        cache.now = now;
        showScreen(cache);
        sleepFor(secondsUntilNext(now));
      }
    }
  }

  struct tm local;
  localtime_r(&now, &local);
  bool night = timeValid && isNight(cfg, local) && !userWake;

  bool needData = userWake || !cacheValid || !timeValid ||
                  now - cache.fetchedAt >= cfg.refreshMin * 60 - 20 ||
                  (night && !nightShown) || (!night && cache.night);

  if (night && nightShown) {
    sleepFor(secondsUntilNext(now));  // screen already shows the night pause
  } else if (needData) {
    if (!dataUpdate(userWake)) {
      // No network: keep the clock running on the old data, retry next minute.
      if (cacheValid && timeValid && cfg.showClock) clockTick(now);
      sleepFor(wifiFailures < 3 ? 60 : cfg.refreshMin * 60);
    }
  } else if (cfg.showClock) {
    clockTick(now);
  }
  sleepFor(secondsUntilNext(time(nullptr)));
}

void loop() {}
