// Sydney bus sign: Adafruit Matrix Portal S3 driving two chained 64x32 RGB
// LED panels (128x32 pixels in all).
//
// The left panel shows the next buses from STOP_LEFT and the right panel those
// from STOP_RIGHT, drawn by one of the themes in themes.h. The UP and DOWN
// buttons step through the themes, and the choice is remembered.
// Settings (WiFi, API key, stops, brightness, night hours) come from
// ../settings.toml when the firmware is built. Some of them can then be
// changed on the sign's /options web page, which also turns the picture
// upside down for when the sign stands on a table.
//
// While running, http://bussign.local/ (or the sign's address) shows its status
// and a text copy of what is on the panels, and /theme lists and changes the
// theme. Over USB serial, "s" prints the status, "u"/"d" act as the buttons
// and "f" flips the picture. If OTA_PASSWORD is set, new firmware can be
// uploaded over WiFi at /update (user name "sign").

#include <Arduino.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <HTTPUpdateServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <esp_system.h>
#include <esp_task_wdt.h>

#include <cstring>
#include <string>
#include <vector>

#include "busdata.h"
#include "ca_cert.h"
#include "signlayout.h"
#include "themes.h"

// Last, so its macros can't rename anything inside the headers above.
#include "settings.h"

// ----------------------------------------------------------------- settings
// Defaults for anything settings.toml leaves out.

#ifndef CIRCUITPY_WIFI_SSID
#define CIRCUITPY_WIFI_SSID ""
#endif
#ifndef CIRCUITPY_WIFI_PASSWORD
#define CIRCUITPY_WIFI_PASSWORD ""
#endif
#ifndef TFNSW_API_KEY
#define TFNSW_API_KEY ""
#endif
// One stop per panel. STOP_TOP and STOP_BOTTOM are the names from when the
// sign's layout was two rows per stop; settings files that use them still work.
#ifndef STOP_LEFT
#ifdef STOP_TOP
#define STOP_LEFT STOP_TOP
#else
#define STOP_LEFT "206530"  // Pacific Hwy opp Crows Nest Station
#endif
#endif
#ifndef STOP_RIGHT
#ifdef STOP_BOTTOM
#define STOP_RIGHT STOP_BOTTOM
#else
#define STOP_RIGHT "206515"  // Crows Nest Station, Pacific Hwy
#endif
#endif
#ifndef HEADING_LEFT
#define HEADING_LEFT "NORTHBOUND"
#endif
#ifndef HEADING_RIGHT
#define HEADING_RIGHT "SOUTHBOUND"
#endif
#ifndef BRIGHTNESS
#define BRIGHTNESS 60  // percent
#endif
#ifndef FLIP
#define FLIP 0  // 1: picture upside down
#endif
#ifndef HIDE_UNDER_MINUTES
#define HIDE_UNDER_MINUTES 1
#endif
#ifndef REFRESH_SECONDS
#define REFRESH_SECONDS 30
#endif
#ifndef NIGHT_START
#define NIGHT_START "23:30"
#endif
#ifndef NIGHT_END
#define NIGHT_END "05:30"
#endif
#ifndef IGNORE_ROUTES
#define IGNORE_ROUTES ""
#endif
#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""  // empty: updating over WiFi is switched off
#endif

static const char HOSTNAME[] = "bussign";
static const char FIRST_THEME[] = "SMALL";  // until another is chosen
static const int64_t STALE_AFTER = 5 * 60;  // stop showing times this old
static const int REFRESH = REFRESH_SECONDS < 20 ? 20 : REFRESH_SECONDS;

// If the main loop stops for this long (a network call that never returns,
// say) the watchdog restarts the sign, so it can't freeze showing old times.
// A WiFi attempt plus two slow fetches can legitimately take about 100 s.
#ifndef WATCHDOG_SECONDS
#define WATCHDOG_SECONDS 180
#endif

// The options the /options page can change. Each starts at its settings.toml
// value; a different value chosen on the page is remembered in `preferences`.
static bool flip;                 // picture upside down
static int brightness;            // percent
static int hideUnder;             // minutes
static int nightStart, nightEnd;  // minutes after midnight, Sydney time
static String ignoreText;         // as typed, e.g. "113,144"
static std::vector<std::string> ignoreRoutes;

// "HH:MM" as minutes after midnight, or -1 if it isn't a time.
static int hhmmToMinutes(const char *text) {
  int h = -1, m = -1;
  if (sscanf(text, "%d:%d", &h, &m) != 2) return -1;
  if (h < 0 || h > 23 || m < 0 || m > 59) return -1;
  return h * 60 + m;
}

static String minutesToHhmm(int minutes) {
  char text[8];
  snprintf(text, sizeof text, "%02d:%02d", minutes / 60, minutes % 60);
  return text;
}

static std::vector<std::string> splitRoutes(const char *text) {
  std::vector<std::string> out;
  std::string current;
  for (const char *p = text;; p++) {
    if (*p == ',' || *p == '\0') {
      if (!current.empty()) out.push_back(current);
      current.clear();
      if (*p == '\0') break;
    } else if (*p != ' ') {
      current += *p;
    }
  }
  return out;
}

// ------------------------------------------------------------------ display

// The panels (label "64X32-32S", HUB75-E) scan all 32 rows one at a time on
// five address lines and use only the R1/G1/B1 data pins. The driver models
// that as panels 64 rows tall whose bottom half doesn't exist, so the sign is
// drawn in rows 0-31 of a 128x64 display.
static HUB75_I2S_CFG::i2s_pins PINS = {
    42, 41, 40,          // R1 G1 B1
    38, 39, 37,          // R2 G2 B2
    45, 36, 48, 35, 21,  // A B C D E
    47, 14, 2};          // LAT OE CLK

static MatrixPanel_I2S_DMA *matrix;

// Color index on each LED: what the panels show now, and the frame being
// drawn. Only LEDs that differ are rewritten, so a redraw never flickers.
static uint8_t shown[signlayout::HEIGHT][signlayout::WIDTH];
static uint8_t frame[signlayout::HEIGHT][signlayout::WIDTH];

static const signlayout::Put put = [](int x, int y, uint8_t color) {
  if (x >= 0 && x < signlayout::WIDTH && y >= 0 && y < signlayout::HEIGHT) {
    frame[y][x] = color;
  }
};

static void present() {
  for (int y = 0; y < signlayout::HEIGHT; y++) {
    for (int x = 0; x < signlayout::WIDTH; x++) {
      if (frame[y][x] == shown[y][x]) continue;
      const signlayout::Rgb &c = signlayout::COLORS[frame[y][x]];
      matrix->drawPixelRGB888(flip ? signlayout::WIDTH - 1 - x : x,
                              flip ? signlayout::HEIGHT - 1 - y : y, c.r, c.g,
                              c.b);
      shown[y][x] = frame[y][x];
    }
  }
}

static void showMessage(const char *line1, const char *line2 = "") {
  memset(frame, 0, sizeof frame);
  signlayout::drawMessage(put, line1, line2);
  present();
}

static void blank() {
  memset(frame, 0, sizeof frame);
  present();
}

static void startDisplay() {
  HUB75_I2S_CFG config(64, 64, 2, PINS);
  // With the driver's default clock phase these panels show the picture one
  // column to the left, wrapped around, with stray pixels at the edges.
  config.clkphase = false;
  // Six bits per color is plenty for the sign's few colors and lets the
  // panels refresh at about 240 Hz; at eight bits the best is about 130 Hz.
  config.setPixelColorDepthBits(6);
  config.min_refresh_rate = 200;
  matrix = new MatrixPanel_I2S_DMA(config);
  matrix->begin();
  matrix->setBrightness8(brightness * 255 / 100);
  matrix->clearScreen();
}

// ------------------------------------------------------------------ network

static WiFiClientSecure tls;
static HTTPClient http;
static WebServer server(80);
static HTTPUpdateServer updater;
static const char UPDATE_USER[] = "sign";
static bool servicesStarted = false;

static busdata::Clock wallClock;
static String lastError = "none";

static int64_t uptime() { return esp_timer_get_time() / 1000000; }

static void fail(const String &what) {
  lastError = what;
  Serial.println("fetch failed: " + what);
}

static bool connectWifi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  showMessage("CONNECTING", "TO WIFI");
  WiFi.disconnect();
  WiFi.begin(CIRCUITPY_WIFI_SSID, CIRCUITPY_WIFI_PASSWORD);
  const uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    delay(100);
  }
  if (WiFi.status() != WL_CONNECTED) return false;
  Serial.print("WiFi connected, address ");
  Serial.println(WiFi.localIP());
  return true;
}

enum class Fetch { Ok, KeyRejected, Failed };

static Fetch fetchStop(const char *stopId,
                       std::vector<busdata::Departure> &departures) {
  const std::string url = busdata::departureUrl(stopId);
  if (!http.begin(tls, url.c_str())) {
    fail("could not start request");
    return Fetch::Failed;
  }
  http.addHeader("Authorization", String("apikey ") + TFNSW_API_KEY);
  const char *wanted[] = {"Date"};
  http.collectHeaders(wanted, 1);

  const int status = http.GET();
  if (status == 401 || status == 403) {
    http.end();
    lastError = "API key not accepted (HTTP " + String(status) + ")";
    Serial.println(lastError);
    return Fetch::KeyRejected;
  }
  if (status != 200) {
    fail(status > 0 ? "HTTP " + String(status)
                    : HTTPClient::errorToString(status));
    http.end();
    return Fetch::Failed;
  }
  const String date = http.header("Date");
  const String body = http.getString();
  http.end();

  int64_t utc;
  if (busdata::parseHttpDate(date.c_str(), utc)) wallClock.set(utc, uptime());

  if (!busdata::parseDepartures(body.c_str(), body.length(), departures)) {
    fail("reply was not bus data (" + String(body.length()) + " bytes)");
    return Fetch::Failed;
  }
  return Fetch::Ok;
}

// ---------------------------------------------------------------- the sign

static const bool configured = CIRCUITPY_WIFI_SSID[0] && TFNSW_API_KEY[0];

static std::vector<busdata::Departure> leftStop, rightStop;
static bool haveData = false;
static int64_t fetchedAt = 0;
static int64_t nextFetch = 0;
static int failures = 0;
static const char *problem[2] = {nullptr, nullptr};  // message while no data
static bool night = false;

static Preferences preferences;
static int theme = 0;             // index into themes::THEMES
static uint32_t bannerUntil = 0;  // millis() until which the theme's name shows

static bool isNight(int64_t now) {
  if (nightStart == nightEnd) return false;
  int h, m;
  busdata::sydneyHm(now, h, m);
  const int t = h * 60 + m;
  if (nightStart < nightEnd) return nightStart <= t && t < nightEnd;
  return t >= nightStart || t < nightEnd;
}

// Draws whatever the sign should be showing right now.
static void render() {
  if (bannerUntil != 0) {
    if (static_cast<int32_t>(bannerUntil - millis()) > 0) {
      const String position = "THEME " + String(theme + 1) + " OF " +
                              String(themes::THEME_COUNT);
      showMessage(position.c_str(), themes::THEMES[theme].name);
      return;
    }
    bannerUntil = 0;
  }
  if (!configured) {
    showMessage("CHECK", "SETTINGS.TOML");
    return;
  }
  if (night) {
    blank();
    return;
  }
  const int64_t mono = uptime();
  const bool fresh =
      wallClock.known() && haveData && mono - fetchedAt < STALE_AFTER;
  if (!fresh) {
    showMessage(problem[0] ? problem[0] : "LOADING",
                problem[0] ? problem[1] : "");
    return;
  }
  const int64_t now = wallClock.now(mono);
  themes::Board board;
  board.left = {HEADING_LEFT,
                busdata::nextByRoute(leftStop, now, hideUnder, ignoreRoutes)};
  board.right = {HEADING_RIGHT,
                 busdata::nextByRoute(rightStop, now, hideUnder, ignoreRoutes)};
  memset(frame, 0, sizeof frame);
  themes::THEMES[theme].draw(put, board);
  present();
}

// Chooses a theme (any integer: it wraps around), remembers it, and shows its
// name for a moment.
static void setTheme(int index) {
  theme = ((index % themes::THEME_COUNT) + themes::THEME_COUNT) %
          themes::THEME_COUNT;
  preferences.putString("theme", themes::THEMES[theme].name);
  bannerUntil = millis() + 1500;
  if (bannerUntil == 0) bannerUntil = 1;
  Serial.printf("theme %d of %d: %s\n", theme + 1, themes::THEME_COUNT,
                themes::THEMES[theme].name);
  render();
}

// ------------------------------------------------------------------ options

// A settings.toml time that isn't HH:MM counts as the usual one.
static int timeOr(const char *text, int usual) {
  const int minutes = hhmmToMinutes(text);
  return minutes < 0 ? usual : minutes;
}

// Keeps only what a list of routes needs. The result goes into the /options
// page as it is, so it mustn't contain quotes or angle brackets.
static String cleanRoutes(const String &text) {
  String out;
  for (const char ch : text) {
    if ((isalnum(ch) || ch == ',' || ch == ' ') && out.length() < 60) out += ch;
  }
  return out;
}

static const int BUILT_NIGHT_START = timeOr(NIGHT_START, 23 * 60 + 30);
static const int BUILT_NIGHT_END = timeOr(NIGHT_END, 5 * 60 + 30);
static const String BUILT_IGNORE = cleanRoutes(IGNORE_ROUTES);

static void loadOptions() {
  flip = preferences.getInt("flip", FLIP) != 0;
  brightness = constrain(preferences.getInt("bright", BRIGHTNESS), 5, 100);
  hideUnder = constrain(preferences.getInt("hide", HIDE_UNDER_MINUTES), 0, 30);
  nightStart = preferences.getInt("nightStart", BUILT_NIGHT_START);
  nightEnd = preferences.getInt("nightEnd", BUILT_NIGHT_END);
  ignoreText = cleanRoutes(preferences.getString("ignore", BUILT_IGNORE));
  ignoreRoutes = splitRoutes(ignoreText.c_str());
}

// Remembers an option only while it differs from settings.toml, so a later
// change there still takes effect for options the page has left alone.
static void keepInt(const char *key, int value, int builtIn) {
  if (value != builtIn) {
    preferences.putInt(key, value);
  } else if (preferences.isKey(key)) {
    preferences.remove(key);
  }
}

static void saveOptions() {
  keepInt("flip", flip, FLIP != 0);
  keepInt("bright", brightness, constrain(BRIGHTNESS, 5, 100));
  keepInt("hide", hideUnder, constrain(HIDE_UNDER_MINUTES, 0, 30));
  keepInt("nightStart", nightStart, BUILT_NIGHT_START);
  keepInt("nightEnd", nightEnd, BUILT_NIGHT_END);
  if (ignoreText != BUILT_IGNORE) {
    preferences.putString("ignore", ignoreText);
  } else if (preferences.isKey("ignore")) {
    preferences.remove("ignore");
  }
}

static void setFlip(bool on) {
  if (on == flip) return;
  flip = on;
  // Every LED moves, so start from a dark sign.
  matrix->clearScreen();
  memset(shown, 0, sizeof shown);
}

static void fetchBoth(int64_t mono) {
  if (!connectWifi()) {
    fail("no WiFi");
  } else {
    Fetch result = fetchStop(STOP_LEFT, leftStop);
    if (result == Fetch::Ok) result = fetchStop(STOP_RIGHT, rightStop);
    if (result == Fetch::Ok) {
      haveData = true;
      fetchedAt = mono;
      failures = 0;
      problem[0] = problem[1] = nullptr;
      nextFetch = mono + REFRESH;
      return;
    }
    if (result == Fetch::KeyRejected) {
      problem[0] = "API KEY";
      problem[1] = "NOT ACCEPTED";
      nextFetch = mono + 300;
      return;
    }
  }
  // WiFi drop, timeout or bad response: back off, and after about half an
  // hour of nothing working, start afresh.
  failures++;
  const bool connected = WiFi.status() == WL_CONNECTED;
  problem[0] = connected ? "NO BUS DATA" : "NO WIFI";
  problem[1] = "RETRYING";
  nextFetch = mono + min(15 * failures, 120);
  if (failures >= 20) ESP.restart();
}

// Runs once a second.
static void tick(int64_t mono) {
  night = wallClock.known() && isNight(wallClock.now(mono));
  if (night) {
    nextFetch = 0;  // fresh data as soon as morning comes
  } else if (mono >= nextFetch) {
    fetchBoth(mono);
  }
  render();
}

// ------------------------------------------------------------------ buttons

// A press is counted in an interrupt, so one made while the sign is busy
// fetching isn't lost. The contacts bounce on the way down and on the way up,
// so a press only counts if the button was up and nothing has changed for
// DEBOUNCE_MS.
static const uint32_t DEBOUNCE_MS = 250;

struct Button {
  uint8_t pin;
  volatile uint32_t lastEdge;
  volatile bool down;
  volatile uint32_t presses;
  uint32_t handled;
};
static Button upButton = {PIN_BUTTON_UP, 0, false, 0, 0};
static Button downButton = {PIN_BUTTON_DOWN, 0, false, 0, 0};

static void IRAM_ATTR onButtonEdge(void *arg) {
  Button *button = static_cast<Button *>(arg);
  const uint32_t now = millis();
  const bool low = digitalRead(button->pin) == LOW;
  if (!low) {
    button->down = false;
  } else if (!button->down && now - button->lastEdge > DEBOUNCE_MS) {
    button->down = true;
    button->presses = button->presses + 1;
  }
  button->lastEdge = now;
}

static void startButtons() {
  for (Button *button : {&upButton, &downButton}) {
    pinMode(button->pin, INPUT_PULLUP);
    attachInterruptArg(button->pin, onButtonEdge, button, CHANGE);
  }
}

// How many presses of this button haven't been acted on yet.
static int newPresses(Button &button) {
  const uint32_t presses = button.presses;
  const int count = static_cast<int>(presses - button.handled);
  button.handled = presses;
  return count;
}

static void handleButtons() {
  int steps = newPresses(upButton) - newPresses(downButton);
  // Upside down, the buttons have swapped places.
  if (flip) steps = -steps;
  if (steps != 0) setTheme(theme + steps);
}

// ------------------------------------------------------------------- status

static const char *restartReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "restarted itself (update, or 20 failed fetches)";
    case ESP_RST_PANIC: return "crash";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "watchdog (the sign had frozen)";
    case ESP_RST_BROWNOUT: return "power supply dipped";
    case ESP_RST_USB: return "USB";
    default: return "other";
  }
}

static String statusText() {
  const int64_t mono = uptime();
  String out = "Sydney bus sign\n\n";
  out += "up " + String((long)mono) + " s, free memory " +
         String(ESP.getFreeHeap()) + " bytes (lowest " +
         String(ESP.getMinFreeHeap()) + ", largest block " +
         String(ESP.getMaxAllocHeap()) + "), extra RAM free " +
         String(ESP.getFreePsram()) + " of " + String(ESP.getPsramSize()) +
         " (lowest " + String(ESP.getMinFreePsram()) + ")\n";
  out += "WiFi " + String(WiFi.status() == WL_CONNECTED ? "connected" : "down") +
         ", address " + WiFi.localIP().toString() + ", signal " +
         String(WiFi.RSSI()) + " dBm\n";
  if (wallClock.known()) {
    int h, m;
    busdata::sydneyHm(wallClock.now(mono), h, m);
    char text[32];
    snprintf(text, sizeof text, "Sydney time %02d:%02d\n", h, m);
    out += text;
  } else {
    out += "Sydney time not known yet\n";
  }
  out += haveData ? "last good fetch " + String((long)(mono - fetchedAt)) +
                        " s ago"
                  : String("no good fetch yet");
  out += ", failures in a row " + String(failures) + ", last error: " +
         lastError + "\n";
  out += "stops " STOP_LEFT " (left, " + String(leftStop.size()) +
         " departures) and " STOP_RIGHT " (right, " +
         String(rightStop.size()) + " departures)\n";
  out += "theme " + String(theme + 1) + " of " + String(themes::THEME_COUNT) +
         ", " + themes::THEMES[theme].name +
         " (the buttons change it, or see /theme)\n";
  out += "panel refresh " + String(matrix->calculated_refresh_rate) +
         " Hz, brightness " + String(brightness) + "%, picture " +
         (flip ? "upside down" : "right way up") + " (see /options)\n";
  out += "last restart: " + String(restartReason()) + "\n";
  out += "updates over WiFi " +
         String(OTA_PASSWORD[0] ? "on" : "off (no OTA_PASSWORD set)") + "\n\n";

  // What the panels show, one signlayout::COLOR_CODES character per LED.
  out.reserve(out.length() + (signlayout::WIDTH + 1) * signlayout::HEIGHT);
  for (int y = 0; y < signlayout::HEIGHT; y++) {
    for (int x = 0; x < signlayout::WIDTH; x++) out += signlayout::COLOR_CODES[shown[y][x]];
    out += '\n';
  }
  return out;
}

// /theme lists the themes; /theme?set=2, ?set=next or ?set=prev changes it.
static void handleThemePage() {
  const String set = server.arg("set");
  if (set == "next") {
    setTheme(theme + 1);
  } else if (set == "prev") {
    setTheme(theme - 1);
  } else if (set.toInt() >= 1 && set.toInt() <= themes::THEME_COUNT) {
    setTheme(set.toInt() - 1);
  }
  String out = "Themes (the current one is starred). To change: /theme?set=2, "
               "/theme?set=next or /theme?set=prev\n\n";
  for (int i = 0; i < themes::THEME_COUNT; i++) {
    out += String(i == theme ? "* " : "  ") + String(i + 1) + " " +
           themes::THEMES[i].name + "\n";
  }
  server.send(200, "text/plain", out);
}

// /options is a form for the theme and the options saveOptions() remembers;
// submitting it applies them.
static void handleOptionsPage() {
  if (server.method() == HTTP_POST) {
    setFlip(server.hasArg("flip"));
    if (server.hasArg("brightness")) {
      brightness = constrain(server.arg("brightness").toInt(), 5, 100);
      matrix->setBrightness8(brightness * 255 / 100);
    }
    if (server.hasArg("hide")) {
      hideUnder = constrain(server.arg("hide").toInt(), 0, 30);
    }
    const int start = hhmmToMinutes(server.arg("nightStart").c_str());
    const int end = hhmmToMinutes(server.arg("nightEnd").c_str());
    if (start >= 0 && end >= 0) {
      nightStart = start;
      nightEnd = end;
    }
    if (server.hasArg("ignore")) {
      ignoreText = cleanRoutes(server.arg("ignore"));
      ignoreRoutes = splitRoutes(ignoreText.c_str());
    }
    saveOptions();
    const int chosen = server.arg("theme").toInt() - 1;
    if (chosen >= 0 && chosen < themes::THEME_COUNT && chosen != theme) {
      setTheme(chosen);
    } else {
      render();
    }
    // Back to the form with a GET, so reloading it doesn't submit it again.
    server.sendHeader("Location", "/options");
    server.send(303, "text/plain", "saved\n");
    return;
  }

  String out =
      "<!doctype html><html><head><meta charset=utf-8>"
      "<meta name=viewport content='width=device-width,initial-scale=1'>"
      "<title>Bus sign</title><style>"
      "body{font:16px sans-serif;max-width:24em;margin:1em auto;padding:0 1em}"
      "label{display:block;margin:1em 0}input,select,button{font:inherit}"
      "small{display:block;color:#777}</style></head><body>"
      "<h1>Bus sign</h1><form method=post>"
      "<label>Theme <select name=theme>";
  for (int i = 0; i < themes::THEME_COUNT; i++) {
    out += "<option value=" + String(i + 1) + (i == theme ? " selected>" : ">") +
           themes::THEMES[i].name + "</option>";
  }
  out += "</select></label><label><input type=checkbox name=flip";
  out += flip ? " checked" : "";
  out += "> Picture upside down <small>for standing the sign on a table"
         "</small></label>"
         "<label>Brightness <input type=number name=brightness min=5 max=100 "
         "value=" + String(brightness) + "> %</label>"
         "<label>Hide buses leaving in under <input type=number name=hide "
         "min=0 max=30 value=" + String(hideUnder) + "> minutes</label>"
         "<label>Dark from <input type=time name=nightStart value=" +
         minutesToHhmm(nightStart) + "> to <input type=time name=nightEnd "
         "value=" + minutesToHhmm(nightEnd) +
         "> <small>the same time twice: never dark</small></label>"
         "<label>Routes to leave off <input name=ignore maxlength=60 value='" +
         ignoreText + "'> <small>comma separated, e.g. 113,144</small></label>"
         "<button>Save</button></form>"
         "<p><a href=/>Status</a>";
  if (OTA_PASSWORD[0]) out += " &middot; <a href=/update>Update firmware</a>";
  out += "</p></body></html>";
  server.send(200, "text/html", out);
}

static void startServices() {
  MDNS.begin(HOSTNAME);
  server.on("/", [] { server.send(200, "text/plain", statusText()); });
  server.on("/theme", handleThemePage);
  server.on("/options", handleOptionsPage);
  server.begin();
  if (OTA_PASSWORD[0]) updater.setup(&server, "/update", UPDATE_USER, OTA_PASSWORD);
  servicesStarted = true;
}

// --------------------------------------------------------------------- main

static void startWatchdog() {
  esp_task_wdt_config_t config = {};
  config.timeout_ms = WATCHDOG_SECONDS * 1000;
  config.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&config) != ESP_OK) esp_task_wdt_init(&config);
  enableLoopWDT();  // the Arduino core then feeds it each time loop() returns
}

void setup() {
  Serial.begin(115200);
  startWatchdog();
  preferences.begin("sign");
  loadOptions();
  startDisplay();
  theme = themes::find(preferences.getString("theme", FIRST_THEME).c_str());
  startButtons();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setAutoReconnect(true);
  tls.setCACert(TFNSW_ROOT_CA);
  http.setReuse(true);
  http.setConnectTimeout(20000);
  http.setTimeout(20000);
}

void loop() {
  static int64_t lastTick = -1;

  if (Serial.available()) {
    const int command = Serial.read();
    if (command == 's') Serial.print(statusText());
    if (command == 'u') setTheme(theme + 1);
    if (command == 'd') setTheme(theme - 1);
    if (command == 'f') {
      setFlip(!flip);
      saveOptions();
      render();
    }
#ifdef WATCHDOG_TEST
    if (command == 'h') {
      Serial.println("hanging on purpose");
      for (;;) {
      }
    }
#endif
  }
  handleButtons();
  // The theme's name has been up long enough: back to the buses.
  if (bannerUntil != 0 && static_cast<int32_t>(bannerUntil - millis()) <= 0) {
    render();
  }

  if (!configured) {
    render();
    delay(50);
    return;
  }

  if (WiFi.status() == WL_CONNECTED) {
    if (!servicesStarted) startServices();
    server.handleClient();
  }

  const int64_t mono = uptime();
  if (mono == lastTick) {
    delay(10);
    return;
  }
  lastTick = mono;
  tick(mono);
}
