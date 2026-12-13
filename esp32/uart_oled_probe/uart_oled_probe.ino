#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <driver/gpio.h>

// A display probe built on the verified, transparent Nokia UART bridge.
// It never sends commands to the router on its own.
#ifndef OLED_SDA_PIN
#define OLED_SDA_PIN 21
#endif
#ifndef OLED_SCL_PIN
#define OLED_SCL_PIN 22
#endif
#ifndef OLED_HEIGHT
#define OLED_HEIGHT 64  // Change to 32 for a 128x32 SSD1306 module.
#endif

static constexpr int ROUTER_RX_PIN = 16;  // Router TX -> ESP32 RX2.
static constexpr int ROUTER_TX_PIN = 17;  // Router RX <- ESP32 TX2.
static constexpr uint32_t BAUD = 115200;
static constexpr uint32_t DISPLAY_INTERVAL_MS = 1000;
static constexpr uint32_t ROUTER_IDLE_MS = 30000;

Adafruit_SSD1306 display(128, OLED_HEIGHT, &Wire, -1);
bool display_ready = false;
bool router_seen = false;
uint8_t display_address = 0;
uint32_t last_router_byte_ms = 0;
uint32_t last_display_ms = 0;

static bool i2c_present(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

static void draw_status() {
  if (!display_ready) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Nokia G-2425G-A"));
  display.println(F("UART 115200 8N1"));
  display.println();

  const uint32_t idle_ms = millis() - last_router_byte_ms;
  if (!router_seen) {
    display.println(F("Router: waiting"));
  } else if (idle_ms < ROUTER_IDLE_MS) {
    display.println(F("Router: data seen"));
  } else {
    display.println(F("Router: quiet"));
  }

  if (OLED_HEIGHT >= 64) {
    display.println(F("USB serial: bridge"));
    display.print(F("OLED I2C: 0x"));
    display.println(display_address, HEX);
    display.println(F("No auto commands"));
  }
  display.display();
}

void setup() {
  Serial.begin(BAUD);
  Serial2.setRxBufferSize(4096);
  Serial2.begin(BAUD, SERIAL_8N1, ROUTER_RX_PIN, ROUTER_TX_PIN);
  gpio_pullup_en(static_cast<gpio_num_t>(ROUTER_RX_PIN));

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  Wire.setClock(400000);
  delay(250);
  Serial.println();
  Serial.println(F("Nokia UART + SSD1306 OLED probe ready (115200 8N1)"));
  Serial.println(F("Router TX -> GPIO16, router RX <- GPIO17, OLED SDA -> GPIO21, SCL -> GPIO22"));

  if (i2c_present(0x3C)) display_address = 0x3C;
  else if (i2c_present(0x3D)) display_address = 0x3D;

  if (display_address != 0) {
    display_ready = display.begin(SSD1306_SWITCHCAPVCC, display_address);
  }
  if (display_ready) {
    Serial.print(F("OLED detected at 0x"));
    Serial.println(display_address, HEX);
    draw_status();
  } else {
    Serial.println(F("No SSD1306 OLED detected at 0x3C or 0x3D; UART bridge remains active."));
  }
}

void loop() {
  while (Serial2.available() > 0) {
    const int value = Serial2.read();
    if (value >= 0) {
      router_seen = true;
      last_router_byte_ms = millis();
      Serial.write(static_cast<uint8_t>(value));
    }
  }

  while (Serial.available() > 0) {
    const int value = Serial.read();
    if (value >= 0) Serial2.write(static_cast<uint8_t>(value));
  }

  if (display_ready && millis() - last_display_ms >= DISPLAY_INTERVAL_MS) {
    last_display_ms = millis();
    draw_status();
  }
}
