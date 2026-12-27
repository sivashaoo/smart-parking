// Smart Parking | Sivasahoo | Single-bay ESP32 tabletop demonstrator
// Use the ECHO voltage divider shown in hardware/connections.md.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_timer.h>

constexpr uint8_t TRIG_PIN = 5, ECHO_PIN = 18, RED_PIN = 2, GREEN_PIN = 26;
constexpr uint8_t BUZZER_PIN = 25, OLED_ADDR = 0x3C;
constexpr float ENTER_CM = 35, EXIT_CM = 40;
constexpr uint32_t RATE_RS = 10;  // Example charge per started hour
constexpr uint8_t CONFIRM = 3;
static_assert(ENTER_CM < EXIT_CM, "Check distance thresholds");

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool screen = false;
enum Bay { CHECKING, VACANT, OCCUPIED, SENSOR_FAULT };
Bay state = CHECKING, candidate = CHECKING;
uint8_t streak = 0;
uint64_t nextPing = 0, startMs = 0, lastDuration = 0, beepUntil = 0;
bool hasReceipt = false, uncertain = false;

uint32_t fee(uint64_t durationMs) {
  return (uint32_t)((durationMs + 3599999ULL) / 3600000ULL) * RATE_RS;
}

float readCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  return pulseIn(ECHO_PIN, HIGH, 26000UL) * 0.01715f;
}

void observe(float cm, uint64_t now) {
  Bay seen = CHECKING;
  if (cm < 2 || cm > 400) seen = SENSOR_FAULT;
  else if (cm <= ENTER_CM) seen = OCCUPIED;
  else if (cm >= EXIT_CM) seen = VACANT;
  // In the gap, keep the confirmed state and interrupt any pending change.
  if (seen == CHECKING || seen == state) {
    streak = 0;
    return;
  }
  if (seen != candidate) {
    candidate = seen;
    streak = 0;
  }
  if (++streak < CONFIRM) return;
  streak = 0;
  const Bay previous = state;
  state = seen;
  if (state == SENSOR_FAULT) {
    if (previous == OCCUPIED) uncertain = true;
    hasReceipt = false;
    beepUntil = now + 450;
    Serial.println("Echo fault. No fee calculated during loss of tracking.");
  } else if (state == OCCUPIED) {
    startMs = now;
    hasReceipt = false;
    beepUntil = now + 120;
  } else {
    if (previous == OCCUPIED && !uncertain) {
      lastDuration = now - startMs;
      hasReceipt = true;
      Serial.printf("Exit: %lu s, estimated Rs %lu\n",
                    (unsigned long)(lastDuration / 1000), (unsigned long)fee(lastDuration));
    }
    uncertain = false;
    if (previous == OCCUPIED) beepUntil = now + 220;
  }
}

void report(float cm, uint64_t now) {
  const char *label = state == OCCUPIED ? "OCCUPIED" : state == VACANT ? "VACANT" :
                      state == SENSOR_FAULT ? "FAULT" : "CHECKING";
  const bool active = state == OCCUPIED;
  const uint64_t duration = active ? now - startMs : lastDuration;
  char gap[22], elapsed[32] = "", cost[22] = "";
  if (cm >= 2 && cm <= 400) snprintf(gap, sizeof gap, "Gap %.1f cm", cm);
  else snprintf(gap, sizeof gap, "No valid echo");
  if (state == SENSOR_FAULT) {
    snprintf(elapsed, sizeof elapsed, "Check sensor");
  } else if (active && uncertain) {
    snprintf(elapsed, sizeof elapsed, "Tracking interrupted");
    snprintf(cost, sizeof cost, "Fee unavailable");
  } else if (active || hasReceipt) {
    const unsigned long sec = (unsigned long)(duration / 1000);
    snprintf(elapsed, sizeof elapsed, "%s%02lu:%02lu:%02lu",
             active ? "Time " : "Last ", sec / 3600, sec / 60 % 60, sec % 60);
    snprintf(cost, sizeof cost, "Est. Rs %lu", (unsigned long)fee(duration));
  }
  Serial.printf("%s | %s | %s | %s\n", label, gap, elapsed, cost);
  if (!screen) return;
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(label);
  oled.setTextSize(1);
  oled.setCursor(0, 22);
  oled.print(gap);
  oled.setCursor(0, 36);
  oled.print(elapsed);
  oled.setCursor(0, 50);
  oled.print(cost);
  oled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(RED_PIN, LOW);
  digitalWrite(GREEN_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  Wire.begin(21, 22);
  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() == 0) {
    screen = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  }
  if (screen) oled.setTextColor(SSD1306_WHITE);
  else Serial.println("OLED unavailable. Using Serial Monitor.");
}

void loop() {
  const uint64_t now = esp_timer_get_time() / 1000ULL;
  if (now >= nextPing) {
    nextPing = now + 250;
    const float cm = readCm();
    observe(cm, now);
    report(cm, now);
  }
  const bool blink = state == SENSOR_FAULT && (now / 250) % 2;
  digitalWrite(RED_PIN, state == OCCUPIED || blink ? HIGH : LOW);
  digitalWrite(GREEN_PIN, state == VACANT || blink ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, now < beepUntil ? HIGH : LOW);
  delay(2);
}
