# Nokia UART console bridge

This first-stage ESP32 sketch transparently bridges USB serial to the Nokia
G-2425G-A UART. It only forwards bytes; it does not log in or run router
commands automatically. This lets us confirm boot output and interactive
shell access before adding an OLED or menu.

## Assumptions and wiring

The defaults target a classic ESP32 DevKit/WROOM using UART2 on GPIO16/17:

| Router | ESP32 |
| --- | --- |
| UART TX | GPIO16 / UART2 RX |
| UART RX | GPIO17 / UART2 TX |
| GND | GND |

Keep the router and ESP32 at a common ground. Connect UART signals crossed.
Do not connect the router's power pin to the ESP32. The USB connector remains
connected to the ESP32 for programming and the host serial console. If this is
an ESP32-S3, C3, WROVER, or another board variant, confirm its UART2 pin mapping
before wiring; the defaults may not apply.

The board pins labeled **TXD** and **RXD** are UART0 on this classic ESP32;
the CH340 USB serial adapter uses them. The router's TX-to-TXD and RX-to-RXD
connections do not reach the sketch's UART2 receiver. Power off the router,
remove those two wires, then connect router TX to **ESP32 GPIO16 (RX2)** and
router RX to **ESP32 GPIO17 (TX2)**. Keep the common ground connected. The
sketch prints a waiting message every five seconds until it receives router
bytes, so the USB monitor also confirms that the ESP32 firmware is running.
The sketch enables the ESP32 RX2 internal pull-up to keep the UART idle while
the router is off. Both the USB serial port and router UART use 115200 8N1.

The router button SoC mapping recorded in the project is WLAN GPIO32, WPS
GPIO30, and the button labeled LED GPIO34. These are router-side GPIOs, not
ESP32 pin numbers. Reset has not been mapped. Button integration is deferred
until the serial bridge is verified and electrical isolation/wiring is planned.

## Build and upload

Install the Espressif ESP32 Arduino core. On this Arch host, the bundled
esptool also needs PySerial in a virtual environment. From the repository root:

```sh
python3 -m venv .venv-esp32
.venv-esp32/bin/pip install pyserial
PATH="$PWD/.venv-esp32/bin:$PATH" arduino-cli compile \
  --fqbn esp32:esp32:esp32 esp32/uart_console_bridge
PATH="$PWD/.venv-esp32/bin:$PATH" arduino-cli upload \
  --fqbn esp32:esp32:esp32 -p /dev/ttyUSB0 esp32/uart_console_bridge
```

The USB serial monitor must use 115200 baud. Close the monitor before uploading.

## First test

1. Leave the router powered off while compiling and uploading the sketch.
2. Open the ESP32 USB serial monitor at 115200 baud.
3. Turn on the router. Confirm that its boot log appears in the monitor.
4. At the OpenWrt login prompt, press Enter and enter the root password
   interactively. Confirm that a shell prompt appears, then run only harmless
   read-only checks initially, such as `uptime` and `iw dev`.

Do not connect the OLED or router buttons until this UART test passes. The
later passive-monitor menu can issue bounded, user-selected survey commands
and render their text output; it should never automatically start on boot.
