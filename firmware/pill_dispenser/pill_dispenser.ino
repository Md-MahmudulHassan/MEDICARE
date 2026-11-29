// Smart Pill Dispenser v4 - ESP32 DevKit V1
// Changes from v3: new local web page, Wi-Fi name/password can be changed from that page, DS3231 removed.
// Libraries: AccelStepper, LiquidCrystal_I2C, ArduinoJson (v7)
// Serial Monitor: 115200 baud shows what the device is doing.
// The web page lives in webpage.h (second tab in the same sketch folder).
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <AccelStepper.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include "webpage.h"

// ================= SETTINGS =================
// Default Wi-Fi. A network saved from the local web page overrides these.
const char* wifiSSID     = "HELLO";                       // 2.4 GHz network or laptop hotspot
const char* wifiPassword = "09876543";
const char* SERVER  = "http://192.168.137.1:3000";        // no trailing slash. Use https://... for cloud
const char* API_KEY = "3f4d20d07802e7e0270cd9dc890dcf80"; // device key from the website Settings page
const char* TZ_RULE = "UTC-6";                            // POSIX rule: "UTC-6" means UTC+6 (Bangladesh)

const char* apSSID     = "Pillcare";                 // local control page at http://192.168.4.1
const char* apPassword = "pill1234";                     // must be at least 8 characters

const int  STEPS_PER_DOSE = 2048;                         // calibrate to the mechanism (4096 = one full turn)
const unsigned long POLL_MS          = 30000;             // schedule check interval
const unsigned long ALERT_TIMEOUT_MS = 30UL * 60 * 1000;  // missed after 30 min
const int  GRACE_MIN = 2;                                 // still dispense if up to 2 min late (never twice a day)

// ================= PINS =================
#define LCD_SDA 21                    // 16x2 I2C LCD
#define LCD_SCL 22
#define MOTOR_IN1 26
#define MOTOR_IN2 27
#define MOTOR_IN3 32
#define MOTOR_IN4 33
#define BUTTON_PIN 14                 // button to GND
#define LED_PIN 25                    // alert LED + 220 ohm
#define WIFI_LED_PIN 4                // status LED (optional): on = connected, blinking = not
#define BUZZER_PIN 13                 // active buzzer (use a transistor if it draws >20 mA)

LiquidCrystal_I2C lcd(0x27, 16, 2);   // try 0x3F if the LCD stays blank

AccelStepper stepper(AccelStepper::HALF4WIRE, MOTOR_IN1, MOTOR_IN3, MOTOR_IN2, MOTOR_IN4);
int motorSpeed = 400, motorAcceleration = 300;
bool motorRunning = false;
int pendingDose = -1;                 // dose being dispensed (-1 = manual move from the local page)

Preferences prefs;
WebServer server(80);
WiFiClientSecure secure;
String curSsid, curPass;              // Wi-Fi the device connects to (saved value or default)

struct Dose { char id[32]; char pk[16]; char name[20]; int slot; int h, m; uint8_t days; long fired; };
Dose doses[12]; int nDoses = 0; int version = 0;
struct Ev { char id[32]; char st[10]; time_t at; };
Ev q[10]; int nq = 0;
struct Clk { int y, mo, d, h, mi, s, wd; bool ok; };

bool alerting = false; int alertIdx = -1; unsigned long alertStart = 0;
unsigned long lastPoll = 0, lastLcd = 0, lastWifiTry = 0, nextFlush = 0;
String flashMsg = ""; unsigned long flashUntil = 0;
int srvCode = 0;                      // last server reply: 200/304 ok, 401 bad key, <0 no connection
volatile bool btnFlag = false; volatile unsigned long btnT = 0;

void IRAM_ATTR onBtn() { unsigned long n = millis(); if (n - btnT > 80) { btnT = n; btnFlag = true; } }
void note(String s) { flashMsg = s; flashUntil = millis() + 3000; }
bool sysTimeValid() { return time(nullptr) > 1700000000; }

// ================= CLOCK: internet time, or the server's clock as a fallback =================
Clk getNow() {
  Clk c = {};
  if (sysTimeValid()) {
    time_t tt = time(nullptr); tm t; localtime_r(&tt, &t);
    c = { t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, t.tm_wday, true };
  }
  return c;
}
long daysFromCivil(int y, int m, int d) {
  y -= m <= 2; long era = (y >= 0 ? y : y - 399) / 400; unsigned yoe = y - era * 400;
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}
void syncTimeFromHeader(const String& s) {   // server clock: "Sun, 22 Nov 2026 10:15:30 GMT" (works without internet)
  char wd[4], mon[4]; int d, y, H, M, S;
  if (sscanf(s.c_str(), "%3s, %d %3s %d %d:%d:%d", wd, &d, mon, &y, &H, &M, &S) != 7) return;
  const char* months = "JanFebMarAprMayJunJulAugSepOctNovDec"; const char* p = strstr(months, mon); if (!p) return;
  time_t e = daysFromCivil(y, (p - months) / 3 + 1, d) * 86400L + H * 3600L + M * 60L + S;
  if (!sysTimeValid() || labs((long)(e - time(nullptr))) > 5) { struct timeval tv = { e, 0 }; settimeofday(&tv, nullptr); Serial.println("[time] set from server clock"); }
}

// ================= SCHEDULE FROM SERVER =================
bool parseSchedule(const String& json) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  nDoses = 0; version = doc["version"] | 0;
  for (JsonObject d : doc["doses"].as<JsonArray>()) {
    if (nDoses >= 12) break;
    Dose& x = doses[nDoses++];
    strlcpy(x.id, d["id"] | "", sizeof(x.id));
    size_t L = strlen(x.id); strlcpy(x.pk, L > 14 ? x.id + L - 14 : x.id, sizeof(x.pk));
    strlcpy(x.name, d["name"] | "", sizeof(x.name));
    x.slot = d["slot"] | 0; x.days = d["days"] | 127; x.h = 0; x.m = 0;
    sscanf(d["time"] | "00:00", "%d:%d", &x.h, &x.m);
    x.fired = prefs.getLong(x.pk, 0);           // remembered across reboots: no double dose
  }
  return true;
}
bool httpBegin(HTTPClient& http, const String& url) {
  http.setConnectTimeout(3000); http.setTimeout(4000); http.setReuse(false);
  if (url.startsWith("https")) { secure.setInsecure(); return http.begin(secure, url); }   // add real cert for final version
  return http.begin(url);
}
void pollSchedule() {
  if (WiFi.status() != WL_CONNECTED) { srvCode = -1; return; }
  HTTPClient http;
  if (!httpBegin(http, String(SERVER) + "/api/device/schedule?version=" + version)) { srvCode = -2; return; }
  const char* keys[] = { "Date" }; http.collectHeaders(keys, 1);
  http.addHeader("X-API-Key", API_KEY);
  int code = http.GET(); srvCode = code;
  Serial.printf("[poll] HTTP %d %s\n", code, code < 0 ? HTTPClient::errorToString(code).c_str() : "");
  if (code > 0) { String d = http.header("Date"); if (d.length()) syncTimeFromHeader(d); }
  if (code == 200) {
    String body = http.getString();
    if (parseSchedule(body)) { prefs.putString("sched", body); note("Schedule updated"); Serial.printf("[poll] %d doses, version %d\n", nDoses, version); }
  } else if (code == 401) Serial.println("[poll] Bad API key: copy a fresh key from the website Settings page");
  http.end();
}

// ================= EVENTS TO SERVER (queued, one at a time) =================
bool postEvent(const Ev& e) {
  if (WiFi.status() != WL_CONNECTED) return false;
  HTTPClient http;
  if (!httpBegin(http, String(SERVER) + "/api/device/events")) return false;
  http.addHeader("X-API-Key", API_KEY); http.addHeader("Content-Type", "application/json");
  String body = String("{\"doseId\":\"") + e.id + "\",\"status\":\"" + e.st + "\",\"at\":" + (long)e.at + "}";
  int code = http.POST(body); http.end();
  Serial.printf("[event] %s -> HTTP %d\n", e.st, code);
  return code == 201;
}
void flushOne() {
  if (postEvent(q[0])) { for (int i = 1; i < nq; i++) q[i - 1] = q[i]; nq--; nextFlush = millis() + 200; }
  else nextFlush = millis() + 10000;            // back off after a failure
}
void queueEvent(const char* id, const char* st) {
  if (nq >= 10) { for (int i = 1; i < nq; i++) q[i - 1] = q[i]; nq--; }
  strlcpy(q[nq].id, id, 32); strlcpy(q[nq].st, st, 10); q[nq].at = time(nullptr); nq++;
  nextFlush = 0;
}

// ================= MOTOR AND ALERT =================
bool startMotor(int steps, int direction, int doseIdx) {
  if (motorRunning || steps < 1 || steps > 4096 || (direction != 1 && direction != -1)) return false;
  stepper.enableOutputs();
  stepper.setMaxSpeed(motorSpeed); stepper.setAcceleration(motorAcceleration);
  stepper.moveTo(stepper.currentPosition() + (long)steps * direction);
  pendingDose = doseIdx; motorRunning = true; return true;
}
void stopMotor() {
  if (!motorRunning) return;
  stepper.setCurrentPosition(stepper.currentPosition()); stepper.disableOutputs();
  motorRunning = false; pendingDose = -1; note("Motor stopped"); Serial.println("[motor] stopped");
}
void startAlert(int i) { alerting = true; alertIdx = i; alertStart = millis(); btnFlag = false; }
void endAlert(const char* st) {
  digitalWrite(LED_PIN, LOW); digitalWrite(BUZZER_PIN, LOW);
  queueEvent(doses[alertIdx].id, st);
  note(String(st) == "taken" ? "Dose taken. Thanks!" : "Dose MISSED");
  Serial.printf("[dose] %s: %s\n", doses[alertIdx].name, st);
  alerting = false;
}
void updateMotor() {
  if (!motorRunning) return;
  stepper.run();
  if (stepper.distanceToGo() == 0) {
    stepper.disableOutputs(); motorRunning = false; Serial.println("[motor] done");
    if (pendingDose >= 0) { queueEvent(doses[pendingDose].id, "dispensed"); startAlert(pendingDose); }
    pendingDose = -1;
  }
}
void handleAlert() {
  if (!alerting) return;
  bool on = (millis() % 1000) < 200;            // 200 ms beep + blink each second
  digitalWrite(LED_PIN, on); digitalWrite(BUZZER_PIN, on);
  if (millis() - alertStart > ALERT_TIMEOUT_MS) endAlert("missed");
}
void checkDoses(const Clk& c) {
  long key = c.y * 10000L + c.mo * 100 + c.d; int nowMin = c.h * 60 + c.mi;
  for (int i = 0; i < nDoses; i++) {
    Dose& d = doses[i]; int diff = nowMin - (d.h * 60 + d.m);
    if (((d.days >> c.wd) & 1) && diff >= 0 && diff <= GRACE_MIN && d.fired != key) {
      d.fired = key; prefs.putLong(d.pk, key);  // save first, so a reboot cannot dispense twice
      Serial.printf("[dose] dispensing %s\n", d.name);
      startMotor(STEPS_PER_DOSE, 1, i); return;
    }
  }
}

// ================= STATUS TEXT AND LCD =================
int nextDoseIdx(const Clk& c) {                 // next dose later today, or -1
  int nowMin = c.h * 60 + c.mi, best = 9999, bi = -1;
  for (int i = 0; i < nDoses; i++) {
    int m = doses[i].h * 60 + doses[i].m;
    if (((doses[i].days >> c.wd) & 1) && m > nowMin && m < best) { best = m; bi = i; }
  }
  return bi;
}
String nextDoseText(const Clk& c) {
  int i = nextDoseIdx(c); if (i < 0) return "No more today";
  char b[17]; snprintf(b, sizeof(b), "Next %02d:%02d %s", doses[i].h, doses[i].m, doses[i].name); return String(b);
}
const char* statusText() {
  if (WiFi.status() != WL_CONNECTED) return "NoWiFi";
  if (srvCode == 200 || srvCode == 304) return "OK";
  if (srvCode == 401) return "BadKey";
  return srvCode == 0 ? "..." : "NoSrv";
}
void lcdLine(int row, String s) {
  s = s.substring(0, 16);
  while (s.length() < 16) s += ' ';
  lcd.setCursor(0, row); lcd.print(s);
}
void updateLCD(const Clk& c) {
  if (millis() - lastLcd < 500) return;
  lastLcd = millis();
  char b[17];
  if (c.ok) snprintf(b, sizeof(b), "%02d:%02d:%02d %-6s", c.h, c.mi, c.s, statusText());
  else snprintf(b, sizeof(b), "No time %-7s", statusText());
  lcdLine(0, String(b));
  if (motorRunning) lcdLine(1, "Dispensing...");
  else if (alerting) lcdLine(1, String("TAKE ") + doses[alertIdx].name);
  else if (millis() < flashUntil) lcdLine(1, flashMsg);
  else if (!c.ok) lcdLine(1, WiFi.status() == WL_CONNECTED ? "Waiting server" : "Connecting WiFi");
  else lcdLine(1, nextDoseText(c));
}

// ================= WI-FI SETTINGS =================
void wifiStart() { WiFi.disconnect(); WiFi.begin(curSsid.c_str(), curPass.c_str()); lastWifiTry = millis(); }
void loadWifi() { curSsid = prefs.getString("ssid", wifiSSID); curPass = prefs.getString("wpass", wifiPassword); }

// ================= LOCAL CONTROL PAGE (http://192.168.4.1 or the device's Wi-Fi IP) =================
// The HTML/JS page is in webpage.h
void sendJson(JsonDocument& doc) { String out; serializeJson(doc, out); server.send(200, "application/json", out); }

void setupWebServer() {
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", webpage); });

  server.on("/status", HTTP_GET, []() {
    Clk c = getNow(); JsonDocument d;
    char t[25] = ""; if (c.ok) snprintf(t, sizeof(t), "%04d-%02d-%02d %02d:%02d:%02d", c.y, c.mo, c.d, c.h, c.mi, c.s);
    d["time"] = String(t);
    d["status"] = motorRunning ? "Dispensing" : alerting ? "Take medicine" : "Ready";
    d["dose"] = alerting ? String(doses[alertIdx].name) : String("");
    d["moving"] = motorRunning; d["alert"] = alerting; d["server"] = String(statusText());
    int ni = c.ok ? nextDoseIdx(c) : -1; char nb[40] = "";
    if (ni >= 0) snprintf(nb, sizeof(nb), "%02d:%02d %s", doses[ni].h, doses[ni].m, doses[ni].name);
    d["next"] = String(nb);
    bool con = WiFi.status() == WL_CONNECTED;
    JsonObject w = d["wifi"].to<JsonObject>();
    w["connected"] = con; w["ssid"] = con ? WiFi.SSID() : curSsid; w["ip"] = con ? WiFi.localIP().toString() : String("");
    w["rssi"] = con ? WiFi.RSSI() : 0; w["saved"] = curSsid;
    sendJson(d);
  });

  server.on("/schedule", HTTP_GET, []() {
    JsonDocument d; JsonArray a = d.to<JsonArray>();
    for (int i = 0; i < nDoses; i++) {
      JsonObject o = a.add<JsonObject>(); char tb[6]; snprintf(tb, sizeof(tb), "%02d:%02d", doses[i].h, doses[i].m);
      o["time"] = String(tb); o["name"] = String(doses[i].name); o["days"] = doses[i].days;
    }
    sendJson(d);
  });

  server.on("/move", HTTP_GET, []() {
    if (!server.hasArg("steps") || !server.hasArg("dir")) { server.send(400, "text/plain", "Missing parameters"); return; }
    int steps = server.arg("steps").toInt(), dir = server.arg("dir").toInt();
    if (steps < 1 || steps > 4096 || (dir != 1 && dir != -1)) { server.send(400, "text/plain", "Invalid steps or direction"); return; }
    if (startMotor(steps, dir, -1)) server.send(200, "text/plain", "Motor started"); else server.send(409, "text/plain", "Motor busy");
  });
  server.on("/stop", HTTP_GET, []() { stopMotor(); server.send(200, "text/plain", "Motor stopped"); });
  server.on("/taken", HTTP_GET, []() {
    if (alerting) { endAlert("taken"); server.send(200, "text/plain", "Pills taken confirmed"); }
    else server.send(409, "text/plain", "No ready dose to confirm");
  });

  server.on("/scan", HTTP_GET, []() {            // async scan: the page asks again until the list is ready
    JsonDocument d; int n = WiFi.scanComplete();
    if (n >= 0) {
      JsonArray a = d["networks"].to<JsonArray>();
      for (int i = 0; i < n && i < 20; i++) {
        JsonObject o = a.add<JsonObject>(); o["ssid"] = WiFi.SSID(i); o["rssi"] = WiFi.RSSI(i); o["open"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
      }
      WiFi.scanDelete();
    } else {
      if (n != WIFI_SCAN_RUNNING) WiFi.scanNetworks(true);
      d["scanning"] = true;
    }
    sendJson(d);
  });

  server.on("/wifi", HTTP_POST, []() {           // save a new Wi-Fi name and password, then reconnect
    String s = server.arg("ssid"), p = server.arg("pass"); s.trim();
    if (s.length() < 1 || s.length() > 32) { server.send(400, "text/plain", "Network name must be 1 to 32 characters"); return; }
    if (p.length() > 0 && (p.length() < 8 || p.length() > 63)) { server.send(400, "text/plain", "Password must be 8 to 63 characters"); return; }
    prefs.putString("ssid", s); prefs.putString("wpass", p);
    curSsid = s; curPass = p; srvCode = 0;
    Serial.printf("[wifi] new network saved: '%s'\n", s.c_str());
    server.send(200, "text/plain", "Saved"); wifiStart();
  });
  server.on("/wifi/forget", HTTP_POST, []() {    // go back to the network written in the code
    prefs.remove("ssid"); prefs.remove("wpass"); loadWifi(); srvCode = 0;
    Serial.println("[wifi] saved network removed");
    server.send(200, "text/plain", "Default network restored"); wifiStart();
  });
  server.begin(); Serial.println("Local web server started");
}

// ================= SETUP / LOOP =================
void setup() {
  Serial.begin(115200); delay(200); Serial.println("\nPill dispenser v4 starting");
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init(); lcd.backlight(); lcdLine(0, "Pill Dispenser"); lcdLine(1, "Starting...");
  pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);
  pinMode(WIFI_LED_PIN, OUTPUT); pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP); attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onBtn, FALLING);
  stepper.setMaxSpeed(motorSpeed); stepper.setAcceleration(motorAcceleration); stepper.setMinPulseWidth(1000); stepper.disableOutputs();

  prefs.begin("pills", false);
  parseSchedule(prefs.getString("sched", "{}"));             // saved schedule works offline
  Serial.printf("Loaded %d saved doses\n", nDoses);
  loadWifi();                                                // saved Wi-Fi, or the default above

  WiFi.persistent(false); WiFi.mode(WIFI_AP_STA); WiFi.setSleep(false); WiFi.setAutoReconnect(true);
  if (WiFi.softAP(apSSID, apPassword)) Serial.printf("Access point '%s' at %s\n", apSSID, WiFi.softAPIP().toString().c_str());
  else Serial.println("Access point failed (password needs 8+ characters)");
  lcdLine(1, "Connecting WiFi"); wifiStart();
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print('.'); }
  if (WiFi.status() == WL_CONNECTED) Serial.printf("\nWiFi OK ('%s'), IP %s, server %s\n", curSsid.c_str(), WiFi.localIP().toString().c_str(), SERVER);
  else Serial.printf("\nWiFi FAILED for '%s': change it on http://192.168.4.1 (join the %s network)\n", curSsid.c_str(), apSSID);

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");         // NTP in UTC...
  setenv("TZ", TZ_RULE, 1); tzset();                         // ...then local time (must come after configTime)
  setupWebServer();
  digitalWrite(BUZZER_PIN, HIGH); delay(150); digitalWrite(BUZZER_PIN, LOW);   // boot beep
  pollSchedule(); lastPoll = millis();
}

void loop() {
  unsigned long now = millis();
  server.handleClient();
  updateMotor();                                             // keep this running every pass
  if (WiFi.status() == WL_CONNECTED) digitalWrite(WIFI_LED_PIN, HIGH);
  else {
    digitalWrite(WIFI_LED_PIN, (now / 500) % 2);
    if (now - lastWifiTry > 20000) { Serial.println("[wifi] retrying"); wifiStart(); }
  }
  Clk c = getNow();
  if (c.ok && !motorRunning && !alerting) checkDoses(c);
  handleAlert();
  if (btnFlag) { btnFlag = false; if (alerting) endAlert("taken"); }

  if (!motorRunning && !alerting) {                          // network calls only when the motor and alarm are idle
    unsigned long every = c.ok ? POLL_MS : 5000;             // poll fast until the clock is set
    if (now - lastPoll >= every) { lastPoll = now; pollSchedule(); }
  }
  if (!motorRunning && nq > 0 && now >= nextFlush) flushOne();
  updateLCD(c);
}
