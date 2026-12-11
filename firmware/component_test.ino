// Component test – ESP32-S3 + INMP441 + LED
// Serial Monitor: 115200 baud
// Needs Arduino ESP32 core 3.x (for ESP_I2S.h).

#include <ESP_I2S.h>

const int PIN_SCK = 6;
const int PIN_WS  = 5;
const int PIN_SD  = 4;
const int PIN_LED = 12;

const uint32_t SAMPLE_RATE = 16000;
const int      BLOCK       = 256;

I2SClass i2s;
int32_t  buf[BLOCK];

bool okBoard = false, okI2S = false, okMicData = false, okMicNoise = false, okClap = false;
String micChannel = "none";

void line() { Serial.println("----------------------------------------"); }

bool startI2S(i2s_std_slot_mask_t slot) {
  i2s.end();
  i2s.setPins(PIN_SCK, PIN_WS, -1, PIN_SD);
  return i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_32BIT,
                   I2S_SLOT_MODE_MONO, slot);
}

// Reads blocks for 'ms' and returns stats of the mic signal
void readStats(uint32_t ms, int32_t &peakOut, float &avgPeakOut,
               uint32_t &zeroBlocks, uint32_t &stuckBlocks, uint32_t &blocks) {
  peakOut = 0; avgPeakOut = 0; zeroBlocks = 0; stuckBlocks = 0; blocks = 0;
  uint32_t start = millis();
  while (millis() - start < ms) {
    size_t n = i2s.readBytes((char*)buf, sizeof(buf)) / sizeof(int32_t);
    if (n == 0) continue;
    blocks++;

    bool allZero = true, allSame = true;
    int64_t sum = 0;
    for (size_t i = 0; i < n; i++) {
      if (buf[i] != 0) allZero = false;
      if (buf[i] != buf[0]) allSame = false;
      buf[i] >>= 14;
      sum += buf[i];
    }
    if (allZero) zeroBlocks++;
    else if (allSame) stuckBlocks++;

    int32_t mean = sum / (int32_t)n, peak = 0;
    for (size_t i = 0; i < n; i++) {
      int32_t s = abs(buf[i] - mean);
      if (s > peak) peak = s;
    }
    if (peak > peakOut) peakOut = peak;
    avgPeakOut += peak;
  }
  if (blocks) avgPeakOut /= blocks;
}

void setup() {
  Serial.begin(115200);
  delay(2000);  // time to open the Serial Monitor
  line();
  Serial.println("COMPONENT TEST - ESP32-S3 clap switch");
  line();

  // ---------- 1. Board ----------
  Serial.println("[1] ESP32-S3 board");
  Serial.printf("    Chip:   %s rev %d, %d cores, %d MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(), ESP.getCpuFreqMHz());
  Serial.printf("    Flash:  %u MB\n", ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("    PSRAM:  %u MB", ESP.getPsramSize() / (1024 * 1024));
  if (ESP.getPsramSize() == 0) Serial.print("  (0 = set Tools > PSRAM > OPI PSRAM)");
  Serial.println();
  okBoard = true;
  Serial.println("    -> OK");
  line();

  // ---------- 2. LED ----------
  Serial.println("[2] LED on GPIO 12 - WATCH IT: blinks 5 times");
  pinMode(PIN_LED, OUTPUT);
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_LED, HIGH); delay(300);
    digitalWrite(PIN_LED, LOW);  delay(300);
  }
  Serial.println("    -> Did it blink? If not: check LED direction (long leg to resistor),");
  Serial.println("       resistor solder joints, and that the short leg reaches the ground rail.");
  line();

  // ---------- 3. I2S ----------
  Serial.println("[3] I2S driver (SCK=6, WS=5, SD=4)");
  okI2S = startI2S(I2S_STD_SLOT_LEFT);
  Serial.println(okI2S ? "    -> OK" : "    -> FAIL: I2S could not start");
  line();

  // ---------- 4. Mic data ----------
  Serial.println("[4] INMP441 data - stay quiet for 2 s...");
  int32_t peak; float avgPeak; uint32_t zeros, stuck, blocks;
  if (okI2S) {
    delay(200);
    readStats(300, peak, avgPeak, zeros, stuck, blocks);  // discard start-up
    readStats(2000, peak, avgPeak, zeros, stuck, blocks);

    if (blocks > 0 && zeros < blocks / 2 && stuck < blocks / 2) {
      okMicData = true; micChannel = "LEFT";
    } else {
      Serial.println("    No data on LEFT channel, trying RIGHT...");
      startI2S(I2S_STD_SLOT_RIGHT);
      delay(200);
      readStats(300, peak, avgPeak, zeros, stuck, blocks);
      readStats(2000, peak, avgPeak, zeros, stuck, blocks);
      if (blocks > 0 && zeros < blocks / 2 && stuck < blocks / 2) {
        okMicData = true; micChannel = "RIGHT";
      }
    }

    Serial.printf("    Blocks read: %u, all-zero: %u, stuck: %u\n", blocks, zeros, stuck);
    if (okMicData) {
      Serial.printf("    -> OK, mic sends data on %s channel\n", micChannel.c_str());
      if (micChannel == "RIGHT")
        Serial.println("       (L/R is probably NOT connected to GND - check that wire)");
    } else if (blocks == 0) {
      Serial.println("    -> FAIL: no data at all. Check SCK (GPIO 6) and WS (GPIO 5).");
    } else if (zeros >= blocks / 2) {
      Serial.println("    -> FAIL: only zeros. Check SD (GPIO 4), VDD (3V3) and GND of the mic.");
    } else {
      Serial.println("    -> FAIL: value is stuck. Check SD wire and mic power.");
    }
  }
  line();

  // ---------- 5. Background noise ----------
  Serial.println("[5] Background noise");
  if (okMicData) {
    Serial.printf("    Average peak: %.0f, max peak: %d\n", avgPeak, peak);
    if (avgPeak < 5)        Serial.println("    -> SUSPICIOUS: almost no signal. Mic may be blocked or dead.");
    else if (avgPeak > 3000) Serial.println("    -> NOISY: check capacitor (polarity!) and GND connections.");
    else { okMicNoise = true; Serial.println("    -> OK"); }
  } else {
    Serial.println("    -> skipped (no mic data)");
  }
  line();

  // ---------- 6. Clap test ----------
  Serial.println("[6] Clap test - CLAP LOUDLY within 5 seconds!");
  if (okMicData) {
    float quiet = avgPeak < 50 ? 50 : avgPeak;
    readStats(5000, peak, avgPeak, zeros, stuck, blocks);
    float ratio = peak / quiet;
    Serial.printf("    Loudest peak: %d (%.1fx background)\n", peak, ratio);
    if (ratio > 8) { okClap = true; Serial.println("    -> OK, clap detected clearly"); }
    else if (ratio > 3) Serial.println("    -> WEAK: clap closer, or lower CLAP_RATIO in the clap code");
    else Serial.println("    -> FAIL: no clap heard. Is the mic sound hole blocked?");
  } else {
    Serial.println("    -> skipped (no mic data)");
  }
  line();

  // ---------- Summary ----------
  Serial.println("SUMMARY");
  Serial.printf("  Board:        %s\n", okBoard    ? "OK" : "FAIL");
  Serial.println("  LED:          check by eye (should have blinked 5x)");
  Serial.printf("  I2S driver:   %s\n", okI2S      ? "OK" : "FAIL");
  Serial.printf("  Mic data:     %s\n", okMicData  ? "OK" : "FAIL");
  Serial.printf("  Mic noise:    %s\n", okMicNoise ? "OK" : "CHECK");
  Serial.printf("  Clap heard:   %s\n", okClap     ? "OK" : "CHECK");
  line();
  Serial.println("Press the RESET button to run the test again.");
}

void loop() {
  // Live level meter after the test: clap and watch the bar
  if (!okMicData) { delay(1000); return; }
  int32_t peak; float avgPeak; uint32_t zeros, stuck, blocks;
  readStats(100, peak, avgPeak, zeros, stuck, blocks);
  int bars = constrain(peak / 200, 0, 50);
  Serial.print("Level ");
  for (int i = 0; i < bars; i++) Serial.print('#');
  Serial.printf(" %d\n", peak);
}
