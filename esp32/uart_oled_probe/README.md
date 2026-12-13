# ESP32 I2C OLED test

This sketch adds a simple OLED status screen to the verified UART bridge. It
forwards the router console as before and sends no router commands itself.

## Wiring

| Device pin | ESP32 DevKit pin |
| --- | --- |
| Router TX | GPIO16 (RX2) |
| Router RX | GPIO17 (TX2) |
| Router GND | GND |
| OLED SDA | GPIO21 |
| OLED SCL | GPIO22 |
| OLED GND | GND |
| OLED VCC | 3V3 |

Use a **3.3 V compatible** four-pin I2C OLED. Do not connect the router's
power pin. Connect the OLED with ESP32 USB power disconnected, then reconnect
USB. The sketch probes common SSD1306 addresses `0x3C` and `0x3D` and assumes
a 128x64 display. Set `OLED_HEIGHT` to `32` for a 128x32 SSD1306. If the
display is detected but remains blank or shifted, check whether its controller
is SH1106; that needs a different driver.

## Build and upload

The host has Adafruit GFX, Adafruit BusIO, and Adafruit SSD1306 installed.
From the repository root, with picocom closed:

```sh
PATH="$PWD/.venv-esp32/bin:$PATH" arduino-cli compile \
  --fqbn esp32:esp32:esp32 esp32/uart_oled_probe
PATH="$PWD/.venv-esp32/bin:$PATH" arduino-cli upload \
  --fqbn esp32:esp32:esp32 -p /dev/ttyUSB0 esp32/uart_oled_probe
picocom -b 115200 --flow n /dev/ttyUSB0
```

The USB console reports whether the display was detected. The OLED shows
whether router UART bytes have arrived. Typing in picocom still goes straight
to the router shell. This stage does not yet include buttons or Wi-Fi menus.
