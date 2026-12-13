#include <Arduino.h>
#include <driver/gpio.h>

// First-stage ESP32 firmware: transparently bridge the host USB serial port
// and the Nokia router's 3.3 V UART. This deliberately sends no commands on
// startup, so bootloader timing and shell input stay under operator control.
// Defaults are for a classic ESP32 DevKit/WROOM using UART2.

#ifndef ROUTER_UART_RX_PIN
#define ROUTER_UART_RX_PIN 16  // ESP32 RX2 <- router TX
#endif

#ifndef ROUTER_UART_TX_PIN
#define ROUTER_UART_TX_PIN 17  // ESP32 TX2 -> router RX
#endif

static constexpr uint32_t USB_BAUD = 115200;
static constexpr uint32_t ROUTER_BAUD = 115200;
static constexpr uint32_t WAITING_MESSAGE_INTERVAL_MS = 5000;

static bool router_data_seen = false;
static uint32_t last_waiting_message_ms = 0;

void setup() {
  Serial.begin(USB_BAUD);
  Serial2.setRxBufferSize(4096);
  Serial2.begin(ROUTER_BAUD, SERIAL_8N1,
                ROUTER_UART_RX_PIN, ROUTER_UART_TX_PIN);
  // UART RX has no driven idle level while the router is powered off.
  // Keep it high so an unconnected router cannot look like random bytes.
  gpio_pullup_en(static_cast<gpio_num_t>(ROUTER_UART_RX_PIN));

  delay(250);
  Serial.println();
  Serial.println("Nokia UART bridge ready (115200 8N1)");
  Serial.println("Router TX -> ESP32 GPIO16/RX2; router RX <- ESP32 GPIO17/TX2; common GND.");
  Serial.println("USB keyboard <-> router UART; no automatic commands sent.");
  last_waiting_message_ms = millis();
}

void loop() {
  while (Serial2.available() > 0) {
    const int byte_from_router = Serial2.read();
    if (byte_from_router >= 0) {
      if (!router_data_seen) {
        router_data_seen = true;
        Serial.println("[bridge] Router UART bytes received:");
      }
      Serial.write(static_cast<uint8_t>(byte_from_router));
    }
  }

  while (Serial.available() > 0) {
    const int byte_from_host = Serial.read();
    if (byte_from_host >= 0) {
      Serial2.write(static_cast<uint8_t>(byte_from_host));
    }
  }

  const uint32_t now = millis();
  if (!router_data_seen &&
      now - last_waiting_message_ms >= WAITING_MESSAGE_INTERVAL_MS) {
    Serial.println("[bridge] Waiting for router data on ESP32 GPIO16/RX2...");
    last_waiting_message_ms = now;
  }
}
