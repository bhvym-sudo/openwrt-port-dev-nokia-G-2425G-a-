# Nokia G-2425G-A LED mapping evidence

## RAM boot observation

On 2026-11-30, five one-second brightness pulses to
`/sys/class/leds/mt76-phy0/brightness` produced five visible flashes of the
front-panel WLAN 2.4 GHz indicator. The same pulses to `mt76-phy1` produced
no visible indicator change. At the start of the test, both sysfs LEDs had
trigger `none` and brightness `0`; several front-panel indicators were already
lit. The 5 GHz radio was disabled (`wireless.radio1.disabled='1'`) for this
first `mt76-phy1` test.

The user then created `mon5g` on `phy1`, brought it up, and repeated the five
brightness pulses on `mt76-phy1`. The monitor interface was up on channel 36
at 20 dBm, but no visible front-panel LED changed. The temporary monitor
interface was removed afterwards. Thus `mt76-phy0` visibly controls the
2.4 GHz indicator, while `mt76-phy1` has no observed front-panel effect even
with an active interface. This does not identify the 5 GHz indicator's output
pin or prove that the driver LED has no electrical connection.

## Stock firmware static evidence

The extracted stock `led_drv.ko` (SHA-256
`4868ff7bf5fa8322ebd4204de78bbeb3bd274fe0b258d2f2847434fc897a8485`)
contains a `led_g2425ga` symbol in `.init.data` at section offset `0x4668`.
Its following 24-byte records, read with the local MIPS toolchain and Python,
are listed below. The numeric fields are **vendor table values**, and their
meaning and Linux GPIO mapping are not yet verified. Do not drive them as
GPIOs from OpenWrt.

| Offset | Six 32-bit values |
| --- | --- |
| `0x4678` | `1, 0, 9, 109, 0, 0` |
| `0x4690` | `56, 0, 10, 82, 0, 0` |
| `0x46a8` | `51, 0, 10, 99, 0, 0` |
| `0x46c0` | `54, 0, 10, 37, 0, 0` |
| `0x46d8` | `55, 0, 10, 105, 0, 0` |
| `0x46f0` | `9, 0, 10, 77, 0, 0` |
| `0x4708` | `10, 0, 10, 78, 0, 0` |
| `0x4720` | `11, 0, 10, 75, 0, 0` |
| `0x4738` | `15, 0, 10, 102, 0, 0` |
| `0x4750` | `67, 0, 10, 102, 0, 0` |
| `0x4768` | `48, 0, 10, 90, 0, 0` |
| `0x4780` | `92, 0, 10, 90, 0, 0` |
| `0x4798` | `60, 0, 10, 107, 0, 0` |
| `0x47b0` | `159, 0, 0, 0, 0, 0` (apparent terminator) |

The `tcledctrl.ko` module exposes `getWlanRadioGpio` and
`getWlan11acRadioGpio`, but their return values come from a runtime
configuration array. The extracted `led.conf.G2425GA` file is zero bytes, so
the board's actual 5 GHz LED pin cannot yet be assigned from this backup.
