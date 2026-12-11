// Hue clap switch - ESP32-S3 + INMP441 + status LED
// Double clap -> toggles all lights in a Hue room (on/off)
//
// Serial Monitor: 115200 baud
// Needs: Arduino ESP32 core 3.x, library "ArduinoJson" (v7) from Library Manager
//
// FIRST RUN: leave HUE_KEY empty, upload, open Serial Monitor,
// press the round button on the Hue Bridge when asked.
// Copy the printed key into HUE_KEY and upload again.

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ESP_I2S.h>

// ================= FILL IN =================
const char* WIFI_SSID = "YOUR_WIFI_NAME";      // must be 2.4 GHz
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* HUE_IP    = "192.168.1.2";         // Hue Bridge IP
const char* HUE_KEY   = "";                    // leave empty on first run
const char* ROOM_NAME = "";          // room name in the Hue app
// ===========================================

// ---------- Pins ----------
const int PIN_SCK = 6;
const int PIN_WS  = 5;
const int PIN_SD  = 4;
const int PIN_LED = 12;

// ---------- Clap settings (tune these) ----------
const uint32_t SAMPLE_RATE   = 16000;
const int      BLOCK         = 256;    // 16 ms per block
const float    CLAP_RATIO    = 8.0;    // clap must be this many times louder than background
const int32_t  MIN_PEAK      = 3000;   // absolute minimum loudness
const uint32_t REFRACTORY_MS = 120;    // ignore echo right after a clap
const uint32_t DOUBLE_MIN_MS = 150;
const uint32_t DOUBLE_MAX_MS = 700;
const bool     DEBUG_PLOT    = false;  // true = print levels for Serial Plotter

I2SClass i2s;
int32_t  buf[BLOCK];

float    noiseFloor = 500;
uint32_t lastClap   = 0;
int      clapCount  = 0;
String   roomId     = "";
uint32_t ledOffAt   = 0;

// ---------- Status LED ----------
void flash(uint32_t ms) {               // non-blocking short flash
  digitalWrite(PIN_LED, HIGH);
  ledOffAt = millis() + ms;
}

void blink(int times, int ms) {         // blocking blink pattern
  for (int i = 0; i < times; i++) {
    digitalWrite(PIN_LED, HIGH); delay(ms);
    digitalWrite(PIN_LED, LOW);  delay(ms);
  }
}

void haltWithError() {                  // fast blink forever
  while (true) blink(1, 100);
}

// ---------- Helpers ----------
String normalize(String s) {            // "Keth's Room" -> "kethsroom"
  String out;
  s.toLowerCase();
  for (char c : s) if (isalnum(c)) out += c;
  return out;
}

bool hueRequest(const String& method, const String& path, const String& body, String& resp) {
  HTTPClient http;
  http.begin(String("http://") + HUE_IP + path);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(3000);
  int code;
  if (method == "GET")       code = http.GET();
  else if (method == "PUT")  code = http.PUT(body);
  else                       code = http.POST(body);
  resp = (code > 0) ? http.getString() : "";
  http.end();
  if (code != 200) {
    Serial.printf("Hue request failed: %s %s -> HTTP %d\n", method.c_str(), path.c_str(), code);
    return false;
  }
  return true;
}

// ---------- WiFi ----------
void connectWiFi() {
  Serial.printf("Connecting to WiFi \"%s\"", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    blink(1, 250);                      // slow blink while connecting
    Serial.print(".");
    if (millis() - start > 20000) {
      Serial.println("\nWiFi FAILED - check name/password and that it is 2.4 GHz");
      haltWithError();
    }
  }
  Serial.printf("\nWiFi OK, ESP32 IP: %s\n", WiFi.localIP().toString().c_str());
}

// ---------- First run: get API key ----------
void getHueKey() {
  Serial.println();
  Serial.println("=== NO HUE KEY YET ===");
  Serial.println("Press the round button on the Hue Bridge now (you have 30 s)...");
  uint32_t start = millis();
  while (millis() - start < 30000) {
    String resp;
    if (hueRequest("POST", "/api", "{\"devicetype\":\"clap_switch#esp32s3\"}", resp)) {
      JsonDocument doc;
      if (!deserializeJson(doc, resp) && doc[0]["success"]["username"].is<const char*>()) {
        Serial.println();
        Serial.println("SUCCESS! Your Hue key is:");
        Serial.println(doc[0]["success"]["username"].as<const char*>());
        Serial.println("Copy it into HUE_KEY in the code and upload again.");
        while (true) blink(1, 1000);    // slow blink = done
      }
    }
    flash(50);
    delay(2000);
  }
  Serial.println("Button was not pressed in time. Press RESET to try again.");
  haltWithError();
}

// ---------- Find the room ----------
bool findRoom() {
  String resp;
  if (!hueRequest("GET", String("/api/") + HUE_KEY + "/groups", "", resp)) return false;

  JsonDocument doc;
  if (deserializeJson(doc, resp)) {
    Serial.println("Could not read room list from bridge");
    return false;
  }
  if (doc.is<JsonArray>()) {            // bridge answered with an error
    Serial.println("Bridge error - is HUE_KEY correct?");
    return false;
  }

  Serial.println("Rooms/groups on your bridge:");
  for (JsonPair kv : doc.as<JsonObject>()) {
    const char* name = kv.value()["name"] | "?";
    Serial.printf("  [%s] %s\n", kv.key().c_str(), name);
    if (normalize(name) == normalize(ROOM_NAME)) roomId = kv.key().c_str();
  }

  if (roomId == "") {
    Serial.printf("Room \"%s\" NOT found - copy the exact name from the list above into ROOM_NAME\n", ROOM_NAME);
    return false;
  }
  Serial.printf("Using room \"%s\" (id %s)\n", ROOM_NAME, roomId.c_str());
  return true;
}

// ---------- Toggle the room ----------
void toggleRoom() {
  String resp;
  // Read current state first, so it stays in sync with the Hue app
  if (!hueRequest("GET", String("/api/") + HUE_KEY + "/groups/" + roomId, "", resp)) {
    blink(3, 80); return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, resp)) { blink(3, 80); return; }

  bool anyOn = doc["state"]["any_on"] | false;
  bool turnOn = !anyOn;

  String body = turnOn ? "{\"on\":true}" : "{\"on\":false}";
  if (hueRequest("PUT", String("/api/") + HUE_KEY + "/groups/" + roomId + "/action", body, resp)) {
    Serial.println(turnOn ? "Lights ON" : "Lights OFF");
    blink(2, 100);                      // double flash = success
  } else {
    blink(3, 80);                       // triple flash = error
  }
}

// ---------- Setup ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  delay(1500);
  Serial.println("\n=== Hue clap switch ===");

  connectWiFi();

  if (strlen(HUE_KEY) == 0) getHueKey();   // never returns

  if (!findRoom()) haltWithError();

  i2s.setPins(PIN_SCK, PIN_WS, -1, PIN_SD);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("I2S init failed - check mic wiring");
    haltWithError();
  }
  delay(200);
  for (int i = 0; i < 20; i++) i2s.readBytes((char*)buf, sizeof(buf));

  blink(1, 600);                        // one long blink = ready
  Serial.println("Ready - double clap!");
}

// ---------- Loop ----------
void loop() {
  if (ledOffAt && millis() > ledOffAt) { digitalWrite(PIN_LED, LOW); ledOffAt = 0; }

  if (WiFi.status() != WL_CONNECTED) {
    static uint32_t lastTry = 0;
    if (millis() - lastTry > 5000) { WiFi.reconnect(); lastTry = millis(); }
  }

  size_t n = i2s.readBytes((char*)buf, sizeof(buf)) / sizeof(int32_t);
  if (n == 0) return;

  int64_t sum = 0;
  for (size_t i = 0; i < n; i++) { buf[i] >>= 14; sum += buf[i]; }
  int32_t mean = sum / (int32_t)n;

  int32_t peak = 0;
  for (size_t i = 0; i < n; i++) {
    int32_t s = abs(buf[i] - mean);
    if (s > peak) peak = s;
  }

  uint32_t now  = millis();
  bool     loud = (peak > noiseFloor * CLAP_RATIO) && (peak > MIN_PEAK);

  if (loud) {
    if (now - lastClap > REFRACTORY_MS) {
      uint32_t gap = now - lastClap;
      flash(40);                        // short flash = clap heard
      if (clapCount == 1 && gap >= DOUBLE_MIN_MS && gap <= DOUBLE_MAX_MS) {
        clapCount = 0;
        toggleRoom();
        // flush audio collected during the web request
        for (int i = 0; i < 10; i++) i2s.readBytes((char*)buf, sizeof(buf));
      } else {
        clapCount = 1;
      }
      lastClap = now;
    }
  } else {
    noiseFloor = 0.97f * noiseFloor + 0.03f * peak;
    if (noiseFloor < 50) noiseFloor = 50;
  }

  if (clapCount == 1 && now - lastClap > DOUBLE_MAX_MS) clapCount = 0;

  if (DEBUG_PLOT) {
    Serial.print("peak:");       Serial.print(peak);
    Serial.print(",threshold:"); Serial.println(max((int32_t)(noiseFloor * CLAP_RATIO), MIN_PEAK));
  }
}
