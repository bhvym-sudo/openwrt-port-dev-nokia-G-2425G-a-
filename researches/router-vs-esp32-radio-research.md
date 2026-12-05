# Nokia G-2425G-A versus ESP32 for radio research

Status: initial research assessment, 2026-12-04. This note describes observed capabilities and open questions; it is not a claim that untested radio features work.

## The hardware we actually have

The Nokia G-2425G-A has an EcoNet EN7528 SoC, four logical MIPS CPUs, 256 MiB RAM, 256 MiB SPI NAND, a MediaTek MT7603 2.4 GHz radio, and a MediaTek MT7663 5 GHz radio. OpenWrt boots from RAM, leaving stock NAND intact. Wired LAN with DHCP and SSH works on the tested lan4 port. The 2.4 GHz WPA2 AP has passed association, DHCP, and router-to-phone IP traffic. The 5 GHz AP has associated a phone and issued DHCP; a private image using recovered factory EEPROM reports 20 dBm on channel 36 at startup. USB host enumerates and reads a FAT32 flash drive. See [README](../README.md), [hardware inventory](../analysis/hardware-summary.md), and [development log](../PROGRESS.md).

The current RAM profile is a safe place for experiments: its normal flash view is read-only, and changes to the running root filesystem disappear after power-off. Persistent flashing is a separate project and currently blocked by failed BBT initialization; see [flash-layout notes](../analysis/flash-layout.md).

## Which device is better?

| Research task | Better starting point | Reason and confidence |
| --- | --- | --- |
| Router, AP, DHCP, SSH, USB logging, and Linux tools | Nokia | Already demonstrated on this unit; two separate Wi-Fi radios and a full Linux user space. |
| Passive 802.11 observation | Nokia, provisionally | A 5 GHz monitor interface was created and brought up. Actual frame capture and capture quality still need verification. |
| Wi-Fi sensing from channel state information (CSI) | ESP32 | Espressif provides a documented CSI API and example projects. No usable CSI export has been identified for this Nokia's current MT7603/MT7663 OpenWrt drivers. |
| Portable, low-power GPIO and sensor experiments | ESP32 | Microcontroller-style integration is simpler; the exact comparison depends on which ESP32 board is available. |
| Running heavier analysis and storing captures | Nokia or an attached computer | Nokia has Linux, RAM, USB, and networking. A computer remains preferable for large datasets or model training. |
| Bluetooth research | Unknown for Nokia; ESP32 model-dependent | No Bluetooth controller has been verified on the Nokia board. The presence of an MT7663 Wi-Fi device alone does not prove that Bluetooth is wired, enabled, or supported here. |

This is a comparison of *available interfaces*, not a claim that one device is universally stronger. The exact ESP32 model matters for its bands, radio features, memory, and Bluetooth support.

## Monitor mode, frame transmission, and interference

Monitor mode exposes 802.11 frames to software; it is useful for passive measurements such as management traffic, channel occupancy, signal observations, and troubleshooting. A live `mon0` interface was observed alongside the 5 GHz AP. The project log still says packet reception must be checked. The attempt to tune that monitor interface independently while the AP ran returned `Resource busy`, so simultaneous AP operation constrains channel choice on that radio. Linux wireless documentation describes concurrent monitor operation as best effort.

Monitor-mode creation does **not** prove packet injection works on this exact driver/firmware combination. Linux's mac80211 layer has an injection mechanism, but support and behavior need device-specific validation. Deauthentication research concerns management frames and client behavior; it is different from RF jamming. Jamming means deliberate interference with radio reception, which a normal Wi-Fi interface is not designed to provide. Neither is an established capability of this router from the tests recorded so far. Research involving transmitted frames should be confined to an authorized, isolated test setup.

Sources: [Linux wireless modes](https://wireless.docs.kernel.org/en/latest/en/users/documentation/modes.html), [Linux mac80211 injection documentation](https://docs.kernel.org/networking/mac80211-injection.html), and the [project's monitor-mode observation](../PROGRESS.md).

## “Wi-Fi X-ray” or sensing through walls

The useful research term is **Wi-Fi sensing**. Changes in radio propagation can sometimes indicate motion or presence; this does not produce a literal image of a person. A realistic first target is detecting a controlled movement or presence change across a known transmitter–receiver path. Inferring location, pose, or activity, especially through walls, is substantially harder and depends on wall attenuation, multipath, antenna geometry, measurement quality, and calibration. Research papers report both controlled successes and important limits when conditions change.

CSI is central because it describes per-subcarrier channel response. A monitor capture typically supplies packets and metadata such as RSSI, but those are not equivalent to CSI. Espressif documents `esp_wifi_set_csi_rx_cb()` and publishes ESP-CSI examples, including a setup where an ESP32 receives CSI from packets exchanged with a router. This suggests a practical pairing: use the Nokia as an AP and controlled packet source, and the ESP32 as the CSI receiver. The Nokia could log experiment timing or collect results over the network. Whether the Nokia itself can expose usable CSI from MT7603 or MT7663 is an open driver/firmware investigation; greater computing resources do not resolve that missing measurement interface.

Sources: [ESP-IDF CSI documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-guides/wifi-driver/wifi-vendor-features.html), [Espressif ESP-CSI project](https://github.com/espressif/esp-csi), [systematic study of CSI sensing limits](https://arxiv.org/abs/2302.00992), and [through-wall counting study](https://arxiv.org/pdf/2007.03175).

## Buttons and other useful directions

The current board device tree maps WLAN, WPS, and the button labeled LED as GPIO input keys; the corrected bindings still need a fresh RAM build and physical verification. Linux's `gpio-keys-polled` and OpenWrt's `/etc/rc.button/` handlers already provide an event-to-script path. A custom kernel driver is not required simply to run a script on a press. A research-friendly design would distinguish short and long presses, log the selected mode, and keep a clear way to stop an experiment. The Reset button remains unmapped. See the [board device tree](../openwrt/target/linux/econet/dts/en7528_nokia_g2425ga.dts) and [README next steps](../README.md).

Other promising directions are passive spectrum/channel surveys, AP performance and roaming measurements, Wi-Fi sensing with the ESP32 as receiver, a USB-connected ESP32 or sensor node, and radio/network diagnostics triggered by the mapped buttons. A USB Bluetooth adapter or SDR might expand capabilities, but compatibility, power, drivers, and throughput have not been tested on this router.

## Next evidence to collect

1. Record the exact ESP32 board and chipset, because its CSI and Bluetooth options depend on the model.
2. Confirm that the Nokia monitor interface actually receives frames and measure what metadata the driver supplies; do this on the researcher's own network.
3. For sensing, start with an ESP32 CSI baseline in one room, then compare no-person and controlled-motion recordings before testing a wall between the devices.
4. Inspect the MT7603/MT7663 driver and firmware interface specifically for CSI export; treat it as unsupported for planning until a usable data path is demonstrated.
5. Rebuild and RAM-boot the corrected button mapping before assigning research scripts to physical buttons.

## Recommended focus

Start with a controlled Wi-Fi sensing experiment using the Nokia as the AP and the ESP32 as the CSI receiver. First identify the exact ESP32 model and reproduce Espressif's basic CSI capture. Collect a still-room baseline, then a repeatable movement trial in the same room, recording packet rate and environmental conditions. Compare the recordings before adding a wall or trying to classify presence. This gives an observable result with the hardware already available and avoids making the project depend on an unverified Nokia CSI interface.

In parallel, make one short capture on the Nokia's 5 GHz monitor interface to confirm that frames and useful metadata reach user space. This is a separate capability check, not a prerequisite for the ESP32 CSI experiment. Treat custom button actions as a later convenience once the corrected GPIO bindings have been boot-tested. Keep deauthentication and RF-interference ideas out of the initial sensing baseline; they answer different questions and do not help establish CSI quality.
