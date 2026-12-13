#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <driver/gpio.h>

// Nokia G-2425G-A UART console + passive Wi-Fi survey menu.
// Router-side scripts emit @OLED_* records on /dev/console. The ESP32 sends
// only a user-selected, fixed command to the already authenticated shell.
static constexpr int ROUTER_RX_PIN = 16;
static constexpr int ROUTER_TX_PIN = 17;
static constexpr int OLED_SDA_PIN = 21;
static constexpr int OLED_SCL_PIN = 22;
static constexpr uint32_t BAUD = 115200;
static constexpr uint32_t OK_DOUBLE_MS = 450;
static constexpr uint32_t SCAN_TIMEOUT_MS = 16000;
static constexpr uint8_t MAX_NETWORKS = 24;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

struct Network {
  char bssid[18];
  char ssid[33];
  char privacy[16];
  int channel;
  int power;
};
Network networks[MAX_NETWORKS];
uint8_t network_count = 0;
uint8_t selected_network = 0;
uint8_t selected_band = 0;  // 0 = 2.4 GHz, 1 = 5 GHz.

enum class View : uint8_t { Home, Scanning, List, Detail, Error };
View view = View::Home;
bool display_ready = false;
bool dirty = true;
bool scan_active = false;
bool pending_ok = false;
uint32_t first_ok_ms = 0;
uint32_t scan_started_ms = 0;
uint32_t last_button_ms = 0;
uint32_t last_draw_ms = 0;
char error_text[48] = "";
char router_line[160] = "";
size_t router_line_len = 0;

static bool i2c_present(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

static void copy_text(char *dst, size_t size, const char *src) {
  if (!src) src = "";
  snprintf(dst, size, "%s", src);
}

static void short_text(const char *source, uint8_t max_chars) {
  for (uint8_t i = 0; i < max_chars && source[i]; ++i) {
    const char c = source[i];
    display.write(static_cast<uint8_t>(c >= 32 && c <= 126 ? c : '?'));
  }
}

static void draw_screen() {
  if (!display_ready) return;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);

  switch (view) {
    case View::Home:
      display.println(F("Nokia Wi-Fi survey"));
      display.println();
      display.println(selected_band == 0 ? F("> Monitor 2.4 GHz") : F("  Monitor 2.4 GHz"));
      display.println(selected_band == 1 ? F("> Monitor 5 GHz") : F("  Monitor 5 GHz"));
      display.println();
      display.println(F("WPS^ WLANv LED=OK"));
      display.println(F("Login via USB first"));
      break;

    case View::Scanning:
      display.println(selected_band == 0 ? F("2.4 GHz monitor") : F("5 GHz monitor"));
      display.println();
      display.println(F("Passive scan..."));
      display.print(F("Elapsed: "));
      display.print((millis() - scan_started_ms) / 1000);
      display.println(F("s"));
      display.println();
      display.println(F("2x OK: menu"));
      break;

    case View::List: {
      display.print(selected_band == 0 ? F("2.4G ") : F("5G "));
      display.print(network_count);
      display.println(F(" networks"));
      if (network_count == 0) {
        display.println(F("No APs in capture"));
        display.println(F("2x OK: menu"));
      } else {
        const uint8_t first = (selected_network / 4) * 4;
        for (uint8_t index = first;
             index < network_count && index < first + 4; ++index) {
          display.print(index == selected_network ? '>' : ' ');
          short_text(networks[index].ssid, 17);
          display.println();
        }
        display.println(F("OK:info 2x:back"));
      }
      break;
    }

    case View::Detail: {
      const Network &net = networks[selected_network];
      display.println(F("Network details"));
      short_text(net.ssid, 20);
      display.println();
      display.println(net.bssid);
      display.print(F("Ch "));
      display.print(net.channel);
      display.print(F("  Pwr "));
      display.println(net.power);
      short_text(net.privacy, 20);
      display.println();
      display.println(F("2x OK: back"));
      break;
    }

    case View::Error:
      display.println(F("Survey error"));
      display.println();
      short_text(error_text, 20);
      display.println();
      display.println(F("Check USB console"));
      display.println(F("2x OK: menu"));
      break;
  }
  display.display();
  dirty = false;
  last_draw_ms = millis();
}

static void back_one_level() {
  switch (view) {
    case View::Detail: view = View::List; break;
    case View::List:
    case View::Scanning:
    case View::Error: view = View::Home; break;
    case View::Home: break;
  }
  dirty = true;
}

static void start_scan() {
  network_count = 0;
  selected_network = 0;
  error_text[0] = '\0';
  scan_active = true;
  scan_started_ms = millis();
  view = View::Scanning;
  dirty = true;
  Serial.println(F("[OLED] Starting passive survey from router shell"));
  Serial2.print(selected_band == 0 ? F("nokia-oled-survey 2\r")
                                   : F("nokia-oled-survey 5\r"));
}

static void single_ok() {
  switch (view) {
    case View::Home: start_scan(); break;
    case View::List:
      if (network_count > 0) {
        view = View::Detail;
        dirty = true;
      }
      break;
    case View::Scanning:
    case View::Detail:
    case View::Error: break;
  }
}

static void button_event(const char *name) {
  const uint32_t now = millis();
  if (now - last_button_ms < 120) return;
  last_button_ms = now;

  if (strcmp(name, "OK") == 0) {
    if (pending_ok && now - first_ok_ms <= OK_DOUBLE_MS) {
      pending_ok = false;
      back_one_level();
    } else {
      pending_ok = true;
      first_ok_ms = now;
    }
    return;
  }

  if (strcmp(name, "UP") != 0 && strcmp(name, "DOWN") != 0) return;
  const bool up = strcmp(name, "UP") == 0;
  if (view == View::Home) {
    selected_band = up ? 0 : 1;
    dirty = true;
  } else if (view == View::List && network_count > 0) {
    selected_network = up
        ? (selected_network + network_count - 1) % network_count
        : (selected_network + 1) % network_count;
    dirty = true;
  }
}

static void network_record(char *record) {
  if (!scan_active || network_count >= MAX_NETWORKS) return;
  char *save = nullptr;
  char *bssid = strtok_r(record, "|", &save);
  char *channel = strtok_r(nullptr, "|", &save);
  char *power = strtok_r(nullptr, "|", &save);
  char *privacy = strtok_r(nullptr, "|", &save);
  char *ssid = strtok_r(nullptr, "|", &save);
  if (!bssid || !channel || !power || !privacy || !ssid || strlen(bssid) != 17) return;

  Network &net = networks[network_count++];
  copy_text(net.bssid, sizeof(net.bssid), bssid);
  copy_text(net.ssid, sizeof(net.ssid), ssid);
  copy_text(net.privacy, sizeof(net.privacy), privacy);
  net.channel = atoi(channel);
  net.power = atoi(power);
}

static void process_router_line(char *line) {
  // A button event can arrive after an unfinished shell prompt on ttyS0.
  char *record = strstr(line, "@OLED_");
  if (!record) return;
  if (strncmp(record, "@OLED_BTN|", 10) == 0) {
    button_event(record + 10);
  } else if (strncmp(record, "@OLED_NET|", 10) == 0) {
    network_record(record + 10);
  } else if (strncmp(record, "@OLED_ERROR|", 12) == 0 && scan_active) {
    copy_text(error_text, sizeof(error_text), record + 12);
    scan_active = false;
    if (view == View::Scanning) view = View::Error;
    dirty = true;
  } else if (strcmp(record, "@OLED_END") == 0 && scan_active) {
    scan_active = false;
    if (view == View::Scanning) view = View::List;
    dirty = true;
  }
}

static void feed_router_byte(uint8_t byte_value) {
  if (byte_value == '\n') {
    router_line[router_line_len] = '\0';
    if (router_line_len > 0 && router_line[router_line_len - 1] == '\r') {
      router_line[--router_line_len] = '\0';
    }
    process_router_line(router_line);
    router_line_len = 0;
  } else if (byte_value >= 32 && byte_value <= 126) {
    if (router_line_len < sizeof(router_line) - 1) {
      router_line[router_line_len++] = static_cast<char>(byte_value);
    } else {
      router_line_len = 0;
    }
  }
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
  Serial.println(F("Nokia OLED menu ready; USB UART bridge active at 115200"));
  const uint8_t address = i2c_present(0x3C) ? 0x3C :
                          i2c_present(0x3D) ? 0x3D : 0;
  if (address != 0) display_ready = display.begin(SSD1306_SWITCHCAPVCC, address);
  Serial.println(display_ready ? F("OLED detected") : F("OLED not detected; UART bridge active"));
  draw_screen();
}

void loop() {
  while (Serial2.available() > 0) {
    const int value = Serial2.read();
    if (value >= 0) {
      Serial.write(static_cast<uint8_t>(value));
      feed_router_byte(static_cast<uint8_t>(value));
    }
  }
  while (Serial.available() > 0) {
    const int value = Serial.read();
    if (value >= 0) Serial2.write(static_cast<uint8_t>(value));
  }

  const uint32_t now = millis();
  if (pending_ok && now - first_ok_ms > OK_DOUBLE_MS) {
    pending_ok = false;
    single_ok();
  }
  if (scan_active && now - scan_started_ms > SCAN_TIMEOUT_MS) {
    scan_active = false;
    copy_text(error_text, sizeof(error_text), "No survey result. Login?");
    if (view == View::Scanning) view = View::Error;
    dirty = true;
  }
  if (view == View::Scanning && now - last_draw_ms >= 1000) dirty = true;
  if (dirty) draw_screen();
}
