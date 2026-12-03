#define BLYNK_TEMPLATE_ID "TMPL6rslZWvFM"
#define BLYNK_TEMPLATE_NAME "New Template"
#define BLYNK_AUTH_TOKEN "m6NQgNm-B4t7m9h6RhLghIYRN8SMHKMy"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

constexpr char WIFI_SSID[] = "Hong Hai";
constexpr char WIFI_PASS[] = "honghai6789";

constexpr int PIR_PIN = 27;
constexpr int ALARM_LED_PIN = 26;
constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;

constexpr unsigned long HOLD_TIME_MS = 2000;  // Thời gian giữ sau khi hết chuyển động (ms)

constexpr int OLED_WIDTH = 128;
constexpr int OLED_HEIGHT = 64;
constexpr int OLED_RESET = -1;
constexpr uint8_t OLED_ADDRESS = 0x3C;

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);
bool oledOk = false;
bool alarmEnabled = true;  // V2 điều khiển bật/tắt cảnh báo từ Blynk
unsigned long lastMotionMillis = 0;
int lastActiveState = -1;     // -1: chưa cập nhật, 0: bình thường, 1: đang cảnh báo

void showStatus(bool motionDetected) {
  if (!oledOk) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("PIR + BLYNK MONITOR");
  display.drawLine(0, 12, OLED_WIDTH - 1, 12, SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(0, 25);
  if (motionDetected) {
    display.println("MOTION");
    display.println("DETECTED");
  } else {
    display.println("NO MOTION");
  }
  display.display();
}

void syncOutputs(bool active) {
  digitalWrite(ALARM_LED_PIN, active ? HIGH : LOW);

  int targetState = active ? 1 : 0;
  if (targetState != lastActiveState) {
    showStatus(active);
    lastActiveState = targetState;

    if (Blynk.connected()) {
      Blynk.virtualWrite(V0, active ? "MOTION DETECTED" : "NO MOTION");
      Blynk.virtualWrite(V1, active ? 255 : 0);
    }
  }
}

BLYNK_WRITE(V2) {
  alarmEnabled = (param.asInt() != 0);
  if (!alarmEnabled) {
    syncOutputs(false);
  }
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V2);
  Blynk.virtualWrite(V0, lastActiveState == 1 ? "MOTION DETECTED" : "NO MOTION");
  Blynk.virtualWrite(V1, lastActiveState == 1 ? 255 : 0);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT_PULLDOWN);
  pinMode(ALARM_LED_PIN, OUTPUT);
  digitalWrite(ALARM_LED_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  oledOk = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  showStatus(false);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startAttempt < 10000)) {
    delay(200);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.connect(5000);
  }

  if (digitalRead(PIR_PIN) == HIGH && alarmEnabled) {
    lastMotionMillis = millis();
    syncOutputs(true);
  } else {
    syncOutputs(false);
  }
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run();
  }

  const unsigned long now = millis();
  const bool pirHigh = (digitalRead(PIR_PIN) == HIGH);

  if (alarmEnabled && pirHigh) {
    lastMotionMillis = now;
    syncOutputs(true);
  } else {
    if (lastActiveState == 1 && (!alarmEnabled || (now - lastMotionMillis >= HOLD_TIME_MS))) {
      syncOutputs(false);
    }
  }

  delay(20);
}