# Development log

## 2026-12-14 — 5 GHz uplink and package manager test

Installed a locally built `wpad-mbedtls` APK in the running image0 overlay,
replacing `wpad-basic-mbedtls`; the original APK is backed up on the router at
`/tmp/wpad-basic-backup.apk` for this boot. The first STUD attempt failed
because the old supplicant process stayed running and the first script used
`eap2`, which this OpenWrt parser treated as open Wi-Fi (`key_mgmt=NONE`).
Restarted `wpad`, corrected the setting to `wpa2`, and verified TTLS/MSCHAPV2
authentication, DHCP, DNS, and ping to both an IP address and `openwrt.org`.
The router received `10.12.138.172/16` over 5 GHz. The working wireless and
network settings are currently uncommitted; the router will need them saved
to reconnect after a reboot.

Added the official `mipsel_24kc/packages` APK feed to the router's
`customfeeds.list`, installed `whiptail` and its dependencies in the overlay,
and transferred `scripts/nokia-wifi-menu.sh` to `/root/nokia-wifi-menu.sh`,
available as `nokia-wifi`. Its main terminal menu rendered over SSH; scanning
and interactive connection still need owner testing. The custom `econet/en7528`
target feed returns HTTP 404, so matching kernel modules must still come from
this build. The script and package changes have not been added to a new image.

## 2026-12-13 — Boot reached stock SSH service

After the router powered up, an SSH login to `192.168.1.1` was rejected with
the stock-style message `login will be forbidden about 300s because of the
continuous authentication failure (over 3 times)`. A banner-only TCP read,
without an authentication attempt, returned `SSH-2.0-dropbear_2017.75`; this
OpenWrt build packages Dropbear 2026.94. This strongly indicates the router
booted stock image1, consistent with the previously rising boot failure
counter. No further SSH login, bootloader, flash, or ESP32 menu action was
attempted. Confirm the active slot from the UART boot log before changing it.
The owner used `switchImage` at `bootram>` and confirmed OpenWrt image0 booted.
Both flag copies then read `(commit=0, next_active=0, active=0,
image0_valid=1, boot_fail_num=0)` after more than two minutes uptime; the
persistent boot-success reset worked.

## 2026-12-13 — OLED menu integration in progress

Prepared an ESP32 menu sketch, a passive fixed-channel `airodump-ng` survey
helper, and router button handlers. The sketch and shell scripts passed local
compile/syntax checks; a mocked CSV survey produced the expected network
record. Nothing from this menu stage has been uploaded to the ESP32 or
installed on the router yet. During Ethernet reconnaissance, a temporary
NetworkManager device address was set on `enp2s0`; the owner asked to revert
it while the router was still booting. The device was returned to the saved
automatic IPv4 setting. `192.168.1.123/24` then appeared as a DHCP lease
from the router, confirmed by NetworkManager DHCP options and the kernel's
`dynamic` address flag. No persistent laptop network profile was changed.
On the running OpenWrt image0, installed the passive survey helper at
`/usr/sbin/nokia-oled-survey`; direct 2.4 and 5 GHz tests returned AP records.
Filtered incomplete airodump CSV rows with invalid channel or empty privacy.
Backed up the three original router button handlers in
`/root/oled-menu-backup-20261213/` and installed WPS=Up, WLAN=Down,
LED=OK handlers. This deliberately replaces the WLAN button's Wi-Fi toggle
while the menu integration is active. All three handlers sent their markers
through router UART to the ESP32. Flashed the compiled OLED menu sketch to
the ESP32; esptool verified the image hash. A scripted button sequence caused
the ESP32 to launch a passive 2.4 GHz survey through the serial shell and
receive `@OLED_BEGIN`, network records, and `@OLED_END`.
The owner confirmed the OLED shows the 2.4 GHz network list, a selected
network's detail screen, double-OK return to the list, WPS/WLAN selection
movement, and the 5 GHz list. The button and survey integration is therefore
working on the current image0 overlay and ESP32 firmware. The survey helper
and button overrides are stored in the router's persistent overlay; they are
not yet included in a newly built OpenWrt image.

## 2026-12-13 — I2C OLED probe prepared

Added `esp32/uart_oled_probe/` as the next stage after the verified UART
bridge. It keeps transparent 115200-baud console forwarding, probes I2C
addresses 0x3C and 0x3D on ESP32 GPIO21/22, and shows router UART activity
on a 128x64 SSD1306 status screen. The OLED height can be changed to 32.
The sketch compiled successfully with the host's installed Adafruit GFX,
BusIO, and SSD1306 libraries (292,213 bytes program; 21,896 bytes globals).
After the owner connected the I2C OLED, the sketch was uploaded to the ESP32
and esptool verified the flash hashes. A 115200-baud USB capture reported
`OLED detected at 0x3C`. The owner confirmed the status text is visible, so
the tested display path works with the SSD1306 driver. The exact resolution
has not been separately confirmed.
The UART bridge remains part of the new sketch, but the router shell path has
not yet been retested after this upload.

## 2026-12-13 — ESP32 router UART bridge prototype

Added `esp32/uart_console_bridge/uart_console_bridge.ino`, a transparent
115200-baud USB-to-router UART2 bridge for a classic ESP32 DevKit/WROOM using
GPIO16/17. It sends no automatic login or shell commands. Added wiring and
first-test steps in the sketch README. The project records router button GPIOs
as WLAN 32, WPS 30, and LED-labeled button 34; these are not ESP32 GPIO
assignments. USB device identification confirmed an ESP32-D0WD-V3.
Arduino-ESP32 2.0.17 was installed after the latest-core download failed with
a connection reset. The first compile failed because esptool could not import
Python `serial`; a project-local virtual environment with PySerial resolved
that dependency. The bridge then compiled and uploaded, with esptool verifying
the ESP32 flash hashes. The first router power-on produced no UART bytes.
The owner's router TX-to-ESP32 TXD and router RX-to-ESP32 RXD connections are
straight-through UART0 wiring; this sketch uses crossed UART2 connections on
ESP32 GPIO16/17. A revised sketch now prints a periodic waiting message so
the USB monitor can distinguish a running ESP32 from a silent router link.
After rewiring, the owner's 115200-baud picocom capture showed readable Nokia
bootloader output, proving the router TX to ESP32 RX2 path and baud setting.
The capture also showed garbled bytes with the router powered off, consistent
with a floating ESP32 RX pin, plus garbling around the bootloader's LZMA
decompression. The latter has not yet been characterized. Boot flags in the
capture reported `boot_fail_num = 3`; no boot flag change was made.
Enabled the ESP32 GPIO16 internal pull-up after UART2 setup. This revision
compiled (262,445 bytes program, 21,408 bytes globals), uploaded to the
ESP32, and esptool verified the flash hash. A six-second 115200-baud USB
capture after upload showed readable ESP32 boot text, the bridge ready banner,
and its waiting message. The owner then captured a clean, readable router
boot through the updated bridge from the first-stage bootbase into the
OpenWrt 6.18.64 kernel. This confirms the router TX to ESP32 GPIO16 RX path,
the ESP32 to USB output path, and their 115200-baud configuration. The
capture contained two first-stage boot sequences with `boot_fail_num`
increasing from 5 to 6 before Linux started; the cause of the extra restart
is not established. The persistent flash profile's boot-success helper is
designed to clear this count after 70 seconds of uptime. The later console
capture showed `Please press Enter to activate this console`, a root shell,
and a successful `uptime` command. This confirms router RX from ESP32 GPIO17
and host-to-router input forwarding as well. The MT7615 driver logged that it
loaded the Nokia MT7663 factory EEPROM. No NAND changes were made during
this bridge test. The OLED controller and pinout remain unidentified.

## 2026-12-07 — Live MT7663 calibration restored; private build fix prepared

The owner copied the unit's private 1,536-byte EEPROM into the beta 2
overlay and rebooted. The driver logged `loaded Nokia MT7663 factory EEPROM`;
`iw phy phy1 info` reported 20.0 dBm on channel 36 and the listed neighboring
channels. The fallback from `mt7663pr2h.bin` to `mt7663pr2h_rebb.bin` still
loaded N9 firmware version `7663mp1827`.

The cause of recurrence was the fresh `rootfs_data` overlay: the prior
EEPROM copy existed only in the old overlay, not in beta 2 SquashFS. A local
`nokia-private-mt7663-eeprom` package now installs the private blob into the
flash profile's rootfs; `flash_recovery` excludes it. The source package
tracks no EEPROM bytes, and the private input is Git-ignored. The laptop copy
matches the stock backup SHA-256
`eb4f9b61033f0667e8c380f2c8ce23f1185a1c7ab939073c29769d8c988514a1`.
**This build fix has not yet been rebuilt or flashed.** The running beta 2
installation is calibrated through its persistent overlay.

## 2026-12-07 — Beta 2 first persistent boot and package check

The owner rebooted after the verified image0 write. `/etc/openwrt_release`
reported OpenWrt SNAPSHOT `econet/en7528`; `/dev/root` mounted at `/rom` and
`/dev/ubi0_1` mounted at `/overlay` as UBIFS. The kernel created a new
`rootfs_data` filesystem. `/usr/sbin/mdk4` and `/usr/sbin/iwconfig` were
executable, `/usr/sbin/iwpriv` linked to `iwconfig`, and `apk info -e` listed
both `mdk4` and `wireless-tools`.

The MT7615 driver did not find the private file
`mediatek/nokia-g2425ga-mt7663-eeprom.bin` and reported `Nokia MT7663 EEPROM
file unavailable: -12`. It loaded the fallback MT7663 firmware and reported
N9 version `7663mp1827`. Restore the unit's private calibration to the new
overlay before 5 GHz power tests. The owner has not yet reported a boot-counter
readback, LAN/SSH check after reboot, or AP plus monitor injection test.

## 2026-12-07 — Beta 2 image0 TRX written and verified

The owner booted the 6,851,979-byte minimal wired recovery initramfs over
UART. It found BMT at block 2047, BBT at block 1885, the expected 18-partition
map, and a tmpfs root. Image0 child `mtd5` auto-attached as `ubi0` and created
`ubiblock0_0`; no UBI filesystem was mounted. The new private TRX was staged
over wired SSH as `/tmp/nokia-image0-candidate.trx`. The router reported
35,603,142 bytes and SHA-256
`61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb`,
matching the local artifact.

The owner ran `ubiblock --remove /dev/ubi0_0` and
`ubidetach -d 0 /dev/ubi_ctrl`. UART reported that `ubiblock0_0` was released
and `ubi0: mtd5 is detached`. The owner then wrote the new file to `tclinux`
(`mtd3`, 34 MiB) using `mtd write` and ran `mtd verify`; matching MD5
`9e514f89d951255fa53cfd7a44cbaaa9` and `Success` were reported. The
owner did not provide a post-detach path check or the final hash/map check
output immediately before the write; the earlier hash/map matched. No reboot
result has been reported. See [FLASHING-BETA2.md](FLASHING-BETA2.md) for the
repeatable procedure and stop conditions.

## 2026-12-07 — Monitor injection build and package integration

Backports 7.2 already contains the sole-chanctx fallback in
`ieee80211_monitor_start_xmit()`. The original four-file linux-wireless
proposal was checked with `patch --dry-run`: it reported no rejects, but used
fuzz and would duplicate that fallback. A quilt-generated local adaptation in
`package/kernel/mac80211/patches/subsys/999-wifi-mac80211-restore-monitor-injection.patch`
adds the missing same-channel, running non-monitor VIF selection for the
regulatory check. This retains the existing 2.4 GHz fallback and adds the 5 GHz
path. The package clean and verbose compile passed; the build log records the
999 patch being applied. The mac80211 maintainer declined the original complex
proposal in the [linux-wireless thread](https://lore.kernel.org/linux-wireless/20260424120807.25005-1-brite.airgeddon@gmail.com/);
this is a local test patch, not an accepted upstream fix. No router injection
test has run yet.

`wireless-tools` comes from OpenWrt's source tree. No `mdk4` package was found
in the configured feeds, so `package/mdk4/` packages the existing MIPS 24kc
binary from the owner's IPK. The copied binary matches SHA-256
`c930eede5873019d3a9501309d0367608595afb0397256dacfe5d4eb4b654700`;
ELF metadata shows it is statically linked. Both packages are in the feature
RAM and flash profile's shared `DEVICE_PACKAGES`. A clean flash config seed
followed by `make defconfig` selected both packages. The dedicated minimal
`flash_recovery` profile deliberately overrides that package list and excludes
them.

The full flash build completed. Its manifest lists `mdk4` and
`wireless-tools`; the generated SquashFS contains `/usr/sbin/mdk4` and
`/usr/sbin/iwconfig`. The private flash TRX is 35,603,142 bytes (SHA-256
`61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb`),
48,442 bytes below the 34 MiB `FACTORY_SIZE`. This is an offline build result;
the TRX has not been written to NAND or tested on the router.

The first flash build overwrote the minimal recovery filename with a shared
10.6 MiB initramfs. Rebuilding from
`analysis/nokia-g2425ga-recovery.config`, which enables multi-profile and
per-device rootfs, restored the dedicated wired recovery image. It is
6,851,979 bytes with SHA-256
`e8a3b0f958ea4aa5a017db60e11cdb023c2254d43d7b9365b2dc1d857079fe0c`,
identical to the previously built minimal image. Its manifest contains
Dropbear, NAND and UBI tools, and excludes the new wireless packages. The
image ends well below the bootloader's `0x81f00000` address when loaded at
`0x80020000`. It was later RAM-booted for the beta 2 update above.

## 2026-12-06 — RAM boot auto-attaches image0 UBI

The candidate image uploaded to router `/tmp` has the expected SHA-256
`b1776227b2d86653d5905e2647142a739a4493e5aea401598c04ca2ae97e7b70`; the
flash map identifies `mtd3` as the 34 MiB image0 `tclinux` partition. The
owner-pasted boot log confirms UBI auto-attached child partition `mtd5` as
`ubi0` and created `ubiblock0_0` for volume `rootfs`. Authorized read-only SSH
recon confirmed `ubi0/mtd_num` is `5`, volumes `rootfs` and `rootfs_data` are
present, and neither is mounted: the current root is tmpfs. No flash write has
been made for this candidate. Before writing the parent `tclinux` partition,
remove the unused ubiblock, detach `ubi0`, and verify detachment; this sequence
is not yet hardware-validated. The detailed evidence and recovery-tool impact
are in `researches/recovery-firmware.md`.

## 2026-12-06 — Expanded image0 TRX written and verified

The owner staged the 35,603,142-byte image0 TRX in RAM. Its SHA-256 matched
`b1776227b2d86653d5905e2647142a739a4493e5aea401598c04ca2ae97e7b70`, and
`mtd3` was confirmed as the 34 MiB `tclinux` partition. The owner then wrote
the image to `tclinux`; `mtd verify` returned matching MD5
`c6dfcb6dacf8d158dccd866e21fe3246` for the partition and source file and
reported `Success`. The `Ctrl-C` shown afterward was issued after verification
completed. First boot and package checks are recorded in the following entry.

## 2026-12-06 — Expanded image0 first boot and package check

The router rebooted into the expanded image0 build. `/etc/openwrt_release`
reports the expected Econet EN7528 target, and `/overlay` is mounted from
`/dev/ubi0_1` as UBIFS. The first boot created a new `rootfs_data` filesystem;
the prior overlay's settings and privately installed MT7663 EEPROM therefore
did not carry into this image. Read-only SSH checks confirmed `aircrack-ng`,
`aireplay-ng`, `tcpdump`, `iperf3`, `ethtool`, `lsusb`, and `iw` are present;
APK reports the expected `aircrack-ng`, `tcpdump-mini`, `iperf3`, `ethtool`,
and `usbutils` packages installed.

The MT7663 driver initially did not find the Nokia EEPROM file and reported
`mt7663pr2h.bin` missing, then switched to `mt7663pr2h_rebb.bin`; it proceeded
to report N9 firmware `7663mp1827`. The fallback firmware loads. Restored the
private 1,536-byte EEPROM to
`/lib/firmware/mediatek/nokia-g2425ga-mt7663-eeprom.bin` with mode 0600;
router-side SHA-256 matches the private source
`eb4f9b61033f0667e8c380f2c8ce23f1185a1c7ab939073c29769d8c988514a1`. The
first copy attempt used BusyBox `install`, which is unavailable; copying and
`chmod` succeeded. After reboot, dmesg confirmed `loaded Nokia MT7663 factory
EEPROM`, and `iw phy phy1 info` reports a 20 dBm maximum for channel 36 (and
other listed 5 GHz channels), resolving the previous 3 dBm limit. This is the
PHY's advertised power limit; actual transmission has not been measured. Both
default AP interface sections remain disabled with open encryption; `iw dev`
showed no active wireless interfaces before the reboot. Secure AP setup and
radio traffic tests remain pending. No NAND errors or bad/worn blocks were
reported.

## 2026-12-06 — Built smaller dedicated RAM recovery initramfs

The separate `nokia_g2425ga_flash_recovery` profile now builds a 6,851,979-byte
UART initramfs at
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash_recovery-initramfs-kernel.bin`.
SHA-256 is
`e8a3b0f958ea4aa5a017db60e11cdb023c2254d43d7b9365b2dc1d857079fe0c`.
The sender uses 1-KiB XMODEM blocks: 6,692 for this image versus 10,127 for
the existing 10,369,163-byte recovery image, saving 3,517,184 bytes and 3,435
blocks (33.9%). The recovery root has wired networking/Dropbear, `mtd`,
`nand-utils`, and `ubi-utils`; it excludes Aircrack-ng, `iw`, Wi-Fi drivers,
radio firmware, and the capture/diagnostics package set. The current tested
UART image was left intact. The persistent image0 TRX was not rewritten.

Build correction/error log: the first dedicated profile still used OpenWrt's
shared initramfs and generated a byte-identical 10.37-MB image. Enabling
per-device rootfs after an incomplete configuration attempt produced a larger
image and left the prior manifest stale. A subsequent manually edited,
out-of-sync config caused `make -j2` to fail at `package/install` without a
specific underlying error in the captured output. The build was corrected
using a clean config stub with `TARGET_MULTI_PROFILE` and
`TARGET_PER_DEVICE_ROOTFS` set before `make defconfig`; the recovery profile
was selected and Wi-Fi defaults were removed. Defconfig also printed existing
recursive Kconfig dependency errors from unrelated Qt5/Qt6 packages. The final
build completed; the recovery manifest was regenerated from the resulting
root's APK installed database because the old output manifest had not been
refreshed automatically.

The exact recovery config is saved at
`analysis/nokia-g2425ga-recovery.config`; the feature-build `.config` was
restored afterward. The target profile remains in source. The 6.85-MB image
still needs a RAM boot, wired SSH, read-only NAND/UBI inspection, and recovery
tool checks. Do not use it for a NAND write yet. A key safety issue remains:
the flash profile exposes image0's UBI partition, and a RAM-booted kernel may
attach it once it contains a valid OpenWrt image. The updater must inspect UBI
mounts and attachments and refuse to write until a safe release procedure is
tested. Full requirements and validation stages are in
`researches/recovery-firmware.md`.

## 2026-12-05 — Scope returned to updating persistent image0

The owner chose to keep OpenWrt in image0 and use UART RAM boot for firmware
updates. The in-system image1 write attempt was rejected because the running
image0 device tree exposes image1 as read-only; `mtd -f` cannot override that
kernel flag. The command failed before writing, so NAND was unchanged. Removed
the temporary image1 target/DTS and its generated artifacts, and deleted the
staged image1 TRX from router `/tmp`. The earlier image0 TRX with aircrack-ng
had SHA-256 `0478f35b50df009bf7cbf42d294a9ab8b41273534db71f5782438da7f307f012`.

Build note: two parallel full-build attempts stopped at `target/linux`; a
serial `target/linux/compile V=s` completed. A subsequent verbose install was
interrupted at the owner's request to abandon image1 work. The image0 image
was subsequently rebuilt with the expanded diagnostics package set below.

## 2026-12-05 — Added capture and diagnostics tools to image0

Added `tcpdump-mini`, `iperf3`, `ethtool`, and `usbutils` alongside the
existing `aircrack-ng`, `iw`, and USB storage support. The expanded root
SquashFS is 7,660,754 bytes; the TRX remains within the 34 MiB slot at
35,603,142 bytes. The manifest confirms all five tools. The image is
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx`,
SHA-256 `b1776227b2d86653d5905e2647142a739a4493e5aea401598c04ca2ae97e7b70`.
Build and image-size checks completed; it has not been flashed or tested on
the router.

## 2026-12-05 — Proposed alternating OpenWrt image-slot workflow

The owner proposed keeping the tested OpenWrt installation in image0, installing
an image1-compatible OpenWrt build into the other slot, then switching to
image1 for testing. If image1 fails, the working image0 can serve as the
bootloader's alternate slot; UART and RAM boot remain recovery paths. This is a
proposed workflow, not yet validated as an OpenWrt-to-OpenWrt rollback test.

The current flash profile cannot simply be written into image1: its DTS fixes
`tclinux`, kernel, and UBI offsets to image0 (starting at `0x00080000`), and
exposes image1 at `0x02280000` as read-only `stock_fallback`. A dedicated
image1 DTS/profile must shift the slot-local partitions to image1 and be
checked against the bootloader's image1 load path before writing. Keep the
known-good image0 build and stock backups until that profile boots and rollback
has been tested. No image1 write or slot switch was performed for this method.

## 2026-12-05 — Added and built the image1 firmware target

Added permanent `nokia_g2425ga_image1` image target and DTS. It maps image0 as
read-only `stock_fallback`; image1 kernel is at `0x02280000`, UBI at
`0x02680000`, and reserved bootram at `0x04460000`. Both Nokia targets inherit
the same package set, including `aircrack-ng`. Full `make -j2` completed with
exit status 0. The image1 TRX is
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_image1-squashfs-tclinux.trx`
(35,603,142 bytes; SHA-256
`ecafeed150eb88cc63df18bdd265ff02f7e6a6a3ba0024f48827deb8e9176334`). Offline
checks passed for HDR2/JAMCRC, component lengths, UBI magic at the 4 MiB
boundary, image1 DTS markers/offsets, and the copied stock bootram. `dtc`
reported the duplicate unit-address warning for the outer slot and its nested
kernel partition, following the existing Econet partition-node convention.
`make defconfig` also printed existing recursive-dependency errors in unrelated
Qt5/Qt6 feed options, but returned success and retained the Nokia flash profile
and `CONFIG_PACKAGE_aircrack-ng=y`. This artifact has not been RAM-booted,
written to NAND, or tested for image1-to-image0 fallback.

## 2026-12-05 — Added aireplay-ng to the Nokia image package set

Selected OpenWrt's `aircrack-ng` 1.7 package in the G-2425G-A image definition
and build configuration. Its successful target build stages
`/usr/sbin/aireplay-ng`; APK output is
`openwrt/bin/packages/mipsel_24kc/packages/aircrack-ng-1.7-r1.apk` (383 KiB).
The full build then completed successfully for the selected flash profile. Its
manifest lists `aircrack-ng - 1.7-r1`; image artifact is
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx`
(34 MiB, SHA-256 `0478f35b50df009bf7cbf42d294a9ab8b41273534db71f5782438da7f307f012`).
The current router was not changed, the image was not flashed, and no frame
injection was run.

## 2026-12-05 — Passive monitor captures verified on both radios

The live NAND boot has both APs enabled on channel 1 (2.4 GHz) and channel
36 (5 GHz). A temporary `mon5g` interface came up alongside the 5 GHz AP
and was removed cleanly. The router had no `tcpdump` or default route, so
locally built `libpcap1` and `tcpdump-mini` APKs were transferred over SSH
and installed. `apk` warned that online indexes were unreachable but
installed both local packages. The first 5 GHz capture filtered to the
router's own transmitter saw zero frames in 15 seconds; the unfiltered retry
captured 10 radiotap/802.11 frames with zero kernel drops. A temporary
`mon2g` captured 10 frames with zero kernel drops, including the router's
own beacon. `stat` was unavailable in the router shell during the first
attempt; later checks used `wc -c`. Both monitor interfaces were removed,
both APs remained up, and the OpenWrt build `.config` was restored. Private
sample captures are `analysis/mon5g-sample-2026-12-05.pcap` and
`analysis/mon2g-sample-2026-12-05.pcap`; they are Git-ignored.

## 2026-12-05 — Both Wi-Fi APs enabled and password corrected

The owner enabled 2.4 GHz and 5 GHz WPA2 APs with UCI. Pasting the command
block caused the hidden `read -s` prompt to consume the following command as
the initial 11-character key. Replaced that key on both APs with the same
new 20-character random password; `uci commit` and `wifi reload` succeeded.
Verified both keys have length 20, both AP interfaces exist, and hostapd
reloaded each passphrase. The password is intentionally absent from this log.

## 2026-12-05 — Persistent image0 missing private 5 GHz calibration

After another reboot, `mt7615e` requested
`mediatek/nokia-g2425ga-mt7663-eeprom.bin` and reported it unavailable.
The 1,536-byte factory EEPROM is present in the private stock config backup
at `analysis/stock-hardware/config-ubi/0/configs/bin_ac/RT30xxEEPROM.bin`
(SHA-256 `eb4f9b61033f0667e8c380f2c8ce23f1185a1c7ab939073c29769d8c988514a1`).
It was intentionally excluded from the distributable flash image. The
`mt7663pr2h.bin` to `mt7663pr2h_rebb.bin` message is a firmware fallback;
previous boots continued to the N9 firmware version after it. `scp` failed
because the image has no `/usr/libexec/sftp-server`; no file was transferred
by that attempt. With the owner's authorized password file, SSH stdin then
transferred the EEPROM into the persistent UBIFS overlay. Source, temporary,
and installed file hashes matched; the installed file is mode 0600. After a
controlled reboot, dmesg reports `loaded Nokia MT7663 factory EEPROM`, N9
firmware loads via the `mt7663pr2h_rebb.bin` fallback, and channel 36 reports
20.0 dBm. Both Wi-Fi interfaces are disabled in UCI, so no AP was tested.
Do not publish the EEPROM or an image containing it.

## 2026-12-05 — OpenWrt boots from NAND; counter helper repaired

The owner selected image0 at `bootram>` and reset. The bootloader loaded the
Nokia-wrapped OpenWrt image from `0x00080000`; UBI rootfs attached, squashfs
and UBIFS overlay mounted, OpenWrt reached a shell, and LAN linked. The first
boot exposed two helper bugs: `/rom` appears as `/dev/root` rather than
`ubiN:rootfs`, and this image has no `od` applet. The helper skipped the
counter reset. Both raw flag copies were saved at `(0,0,0,1,1)`.

Fixed the source helper to check `/dev/root` plus a sysfs UBI rootfs volume
and verify full flag readback with `cmp`. Installed the corrected helper in
the live persistent overlay, ran it, and confirmed both flags at
`(0,0,0,1,0)` with only the counter byte changed. A controlled second reboot
again booted image0; at uptime 94 seconds the counter automatically returned
to zero in both copies. The full first and second boot dmesg logs and selected
UART evidence are under `analysis/`; the source fix is exported as patch 0008.
The flashed squashfs still contains the old helper, so factory reset must
wait until a rebuilt image containing this fix is installed and tested.

An incremental build completed successfully. The rebuilt private flash TRX
is 35,603,142 bytes, SHA-256
`0b54661cc220d62ed8cef9755e346d5455bfdeaf8f7037916732e756ab1c925f`.
Its HDR2/JAMCRC and UBI boundary checks passed; extracting the build's
squashfs confirmed the corrected helper SHA-256
`ccba33653ddde883794c511266d17fc4667d3ddbe4ea7f5ca192a975abfe493a`.
The rebuilt image has not been flashed. The build log is
`analysis/rebuild-boot-success-2026-12-05.log`.

## 2026-12-05 — First OpenWrt image0 write verified; boot pending

The owner wrote the staged 35,603,142-byte Nokia flash TRX to `tclinux`
(image0) from the flash-profile RAM boot. `mtd verify` reported `Success` and
matching MD5 `d3711989dc11d1524e33f27f1338d6d5`. Subsequent read-only SSH
confirmed stock image1's full SHA-256 still matches its backup, both flag
copies remain `(1,1,0,1,1)` and select image1, and no new NAND/ECC/remap
error appeared. The router has not yet booted the new image0. Detailed
transcript and the missing `od` utility workaround are recorded in
`analysis/image0-first-write-2026-12-05.log`.

## 2026-12-05 — Live flash-profile RAM recon after stock failover

- Authorized SSH recon confirmed the expected 18-partition map: `mtd3` is
  `tclinux` (image0), `mtd7` is `stock_fallback`, and `mtd13`/`mtd14` are the
  two flag copies. `/rom` is not mounted, so this is still a RAM boot.
- A full 35,651,584-byte image0 read was saved privately as
  `analysis/image0-after-failover-2026-12-05.bin`. SHA-256
  `b8ed3639fc0296ded26f740307c5629087e9b3860215e0cc163245d735c1e4f8`
  matches `stock-backup/mtd2-image0.bin` exactly.
- Both 262,144-byte flag reads were saved privately and are byte-identical;
  SHA-256 `e9ea9195ac5caa5351c2391f5160938d65ee70d66cfcc6920500df31ffa05c88`.
  Their first five words are `(commit=1, next_active=1, image0_valid=0,
  image1_valid=1, boot_fail_num=1)`. The counter increased from stock's reset
  value 0 during this new RAM boot, as expected.
- Full `dmesg` was saved privately as
  `analysis/flash-profile-ram-dmesg-after-failover-2026-12-05.log`. BBT/BMT
  initialization passed with zero factory-bad and worn blocks. No NAND read,
  ECC, or remap error appeared after the full image0 read. The `UBI error: no
  valid UBI magic found inside mtd5` persists because image0 is still stock
  format. No NAND write was initiated during SSH reconnaissance.

## 2026-12-05 — Automatic stock image1 failover observed

The owner-pasted UART boot shows the first stage moving from the previously
read counter 8/image0 state to image1 at `0x02280000`, with counter 0. The
second stage and stock Linux confirmed image1; stock mounted squashfs,
reached `user>`, and later printed `reset boot_fail_num = 0 done`. Selected
lines and stock baseline errors are in `analysis/stock-failover-2026-12-05.log`.
The older `nokia-uart.log` is a different boot (counter 2). Manual switching,
damaged-image recovery, OpenWrt NAND boot, and post-boot raw flag reread are
still untested.

This is the chronological record for the Nokia G-2425G-A OpenWrt port. The
[README](README.md) contains the current status and commands. OpenWrt now
boots from image0 NAND; the first two persistent boots are recorded above.

## 2026-12-05 — Live SSH reconnaissance found boot counter at eight

- The owner authorized read-only SSH reconnaissance of the live flash-profile
  RAM boot. The first SSH attempt with the existing `nokia-openwrt-ram` host
  alias failed because this RAM boot generated a new ED25519 host key. A
  separate `/tmp/nokia-ram-ssh-known-hosts-20261205` file was used for this
  diagnostic connection; the existing known-hosts entry was not changed.
- `/proc/mtd` still showed `flag` as `mtd13`, `flagback` as `mtd14`, and
  `stock_fallback` as `mtd7`. The full `dmesg` was saved privately at
  `analysis/flash-profile-ram-dmesg-2026-12-05.log`. No NAND ECC or read
  error was found in the log. It did show `UBI error: no valid UBI magic found
  inside mtd5` while image0 still contains stock firmware, four PHY LED
  pinctrl setup failures, and missing Nokia MT7663 EEPROM file messages.
  These are recorded separately from the successful BBT/BMT initialization.
- Both current flag partitions were read into private, Git-ignored files
  `analysis/flag-current-2026-12-05.bin` and
  `analysis/flagback-current-2026-12-05.bin` (262,144 bytes each). They are
  byte-identical, SHA-256
  `f32bc0f39ec5e3ed0c07aea0cbd52e7ebb29c49609d015060c7f9e651af1c437`.
  Their first five little-endian words are `(commit=0, next_active=0,
  image0_valid=1, image1_valid=0, boot_fail_num=8)`. The original backup was
  `(1, 1, 0, 1, 0)`. The stock first stage writes flags and increments the
  counter on every boot, including RAM boots; therefore earlier wording that
  RAM testing made no NAND writes applies only to OpenWrt commands, not to
  the bootloader's own metadata updates.
- Existing first-stage disassembly shows it increments the counter and, when
  it exceeds eight, flips selected/valid slot and clears the counter. With
  current `boot_fail_num=8`, the next uninterrupted boot is expected to
  select stock image1. Its complete contents were just verified against the
  saved backup. This is a prediction from code, not a live reboot result.
  No reboot or `switchImage` was initiated during this reconnaissance.

## 2026-12-05 — Next recovery gate planned

- Re-read the full README and flash-layout notes after the fallback readback.
  The next meaningful recovery milestone is a stock image0/image1 selection
  trial while both slots still contain stock firmware. The bootloader's
  `switchImage` command writes flag metadata; it has not been tested live.
  Recorded preconditions, stop conditions, and the lack of a verified partial
  flag-write restore path in `analysis/slot-recovery-plan.md`.
- The full `dmesg` scan was subsequently completed by SSH; results are in
  the newer reconnaissance entry above. No `switchImage` command has run.

## 2026-12-05 — Corrected factory BBT recognized on live RAM boot

- The owner RAM-booted the corrected flash-profile initramfs and supplied
  read-only `dmesg`, `/proc/mtd`, and `/proc/mounts` checks. The NAND driver
  reported `found BMT in block 2047`, `found BBT in block 1885`, and
  `BBT & BMT found`. It reported 2048 total blocks, 1885 user blocks,
  zero factory-bad blocks, zero worn blocks, and 163 reserve blocks
  (`235 MiB usable space`). This confirms that the 250-entry BBT setting
  resolves the previous live initialization failure.
- Remap was enabled for the image0 kernel, reserved bootram, flag, and
  flagback ranges. `/proc/mtd` exposed `tclinux` (0x02200000 bytes), its
  0x00400000-byte kernel subpartition, `ubi` (0x01de0000 bytes),
  `nokia_bootram` (0x00020000 bytes), `stock_fallback` (0x02200000 bytes),
  and the other expected stock partitions. Device numbering is dynamic:
  `ri` appeared as `mtd1` and `ubi` as `mtd5` in this boot.
- `cat /proc/mounts | grep ' /rom '` returned no line, consistent with a
  RAM root. After the delayed check, the UART console printed
  `[nokia-g2425ga] skipping boot counter reset: persistent UBI root not mounted`.
  This confirms the helper took its RAM-boot no-write path. No NAND write was
  requested or reported. Image0 read integrity, persistent boot,
  successful-boot counter handling, and recovery still need validation
  before flashing.
- The owner then read all 272 eraseblocks (35,651,584 bytes) of
  `/dev/mtd7`, labeled `stock_fallback`. `dd` returned `272+0` records and
  SHA-256 `b8ed3639fc0296ded26f740307c5629087e9b3860215e0cc163245d735c1e4f8`,
  exactly matching the existing `stock-backup/mtd3-linux.bin` image1 backup.
  The supplied `dmesg | tail -20` showed normal LAN link messages and no
  NAND error in those final lines; it was not a full error-log scan. This
  verifies the current flash profile can read the entire stock fallback
  partition without a byte difference. Image0, persistent writes, and the
  recovery switch remain untested.

## 2026-12-05 — Upstream release research and handoff

- Reviewed OpenWrt's current GitHub contribution guide, new-device review
  rules, patch workflow, supported-device guidance, and project rules.
  Recorded the path to a signed-off source submission, the outstanding
  hardware evidence, private-artifact blockers, and the lack of an identified
  contributor certificate in `OPENWRT-RELEASE-HANDOFF.md`.
- Added the handoff link to `README.md`. This is documentation only; the
  corrected BBT image transfer/boot outcome is still pending and no NAND
  write has been made.

## 2026-12-05 — Stock BBT found; 250-entry format identified

- The normal read-only RAM profile booted again. `/proc/mtd` shows only
  `all_flash` and `ri`; the user's 163-block read from the end of `all_flash`
  was 21,364,736 bytes and is kept private at
  `analysis/nand-reserve-2026-12-05.bin` (SHA-256
  `fc902b26a56ffbde3cf55e6e21df242a0971540095156f96f62daba0e7be5f7c`).
- Offline inspection found a `RAWB` factory BBT at physical block 1885
  (`0x0eba0000`) and a `BMT` header at block 2047 (`0x0ffe0000`). The BBT
  header reports version 1, zero factory-bad entries, and checksum 1. The
  250-entry checksum calculation returns 1; the driver's default 1000-entry
  calculation returns 54821 because the unused space is `0xff`. This explains
  why the previous flash-profile RAM boot rejected the present BBT.
- Added `econet,bbt-table-size = <250>` to the flash-only DTS. This is a
  source fix; it must be built and RAM-tested. Do not write NAND until BMT
  initialization, partition reads, and the recovery path are validated.
- The first local `make -j2` rebuild stopped at `package/base-files`. A
  targeted verbose retry identified the environment error:
  `fakeroot daemon: socket (Operation not permitted)`. This is a build-sandbox
  restriction, not a source compile error. Retrying outside that sandbox
  completed through `package/index json_overview_image_info checksum`; no
  router operation was involved.
- The rebuilt flash-profile initramfs SHA-256 is
  `36573ee1c3fd773218786da9837402437a1985e0f7171d81379886746f54402b`.
  The rebuilt private TRX SHA-256 is
  `c17df15d9d28c5deea207eebfc8fdc99c22e2de34fcdff1a1d8e0f71d5f3c2f3`.
  Offline inspection confirmed both embedded device trees contain the
  250-entry property. These are build checks only; neither new image has been
  booted or written to NAND. The source change is exported as
  `patches/0007-nokia-g2425ga-bbt-table-size.patch`.

## 2026-12-02 — Flash-profile RAM test exposed BBT initialization issue

- Booted the flash-profile initramfs from RAM. `/proc/mtd` shows image0 at
  `0x00080000`, UBI at `0x00480000` (`0x01de0000` bytes), bootram reserved at
  `0x02260000`, and the expected stock fallback/flag/data partition labels.
- The BMT driver found the existing BMT at block 2047 and enabled the marked
  remap ranges. It then reported `BBT not found and
  econet,can-write-factory-bbt is unset, giving up`. Although partitions are
  listed, BMT initialization did not complete; treat NAND mapping and writes
  as unsafe until understood. Driver source warns that factory BBT
  reconstruction may cause data loss. A 250-versus-1000 BBT table-size
  mismatch is a possibility to investigate, not a confirmed explanation.
- The persistent `ubiN:rootfs` mount check did not match in this RAM boot. The
  flash-only startup helper therefore skipped the boot-counter write. No NAND
  data was written. Next: read-only inspection of the stock BBT/reserve blocks
  and comparison with the driver parser. Details are in
  [flash-layout.md](analysis/flash-layout.md).

## 2026-12-02 — Flash candidate rebuilt and format-checked

- The build with the persistent profile and boot-counter helper completed
  through `package/index json_overview_image_info checksum`. The resulting
  private TRX is 35,603,142 bytes, SHA-256
  `d062e318f0e7a9d8525c2f6e11c8d0c40f86ff9a581e539b2b2d76d1fc48e523`.
- Local checks passed for the 280-byte HDR2 header, total/component lengths,
  JAMCRC, UBI magic at offset `0x400000`, bootram at `0x21e0000`, exact match
  to stock bootram, decompressible kernel/bootram, and Nokia flash DTS markers
  in the kernel. The staged root filesystem contains the counter helper.
- This verifies image packaging only. BMT/MTD behavior, persistent UBI mount,
  counter reset on a flash boot, image selection/recovery, and 5 GHz
  calibration still need hardware validation. No NAND write or flash boot has
  occurred.

## 2026-12-02 — Persistent flash candidate source

- Built the first Nokia flash-profile image and checked its header, JAMCRC,
  kernel DT strings, UBI offset, and appended bootram. The image is
  35,603,142 bytes (SHA-256
  `5e51d276df3b8d0e1eec04c613984f2eba2631fb55c89a4eee30708395c7337d`). It
  predates the success-counter helper added after this build, so do not flash
  this artifact.
- Extracted the stock rootfs and found the boot-success sequence in `rcS`:
  after 70 seconds, `clean_boot_fail_counter.sh` invokes `Imagetool update`.
  Disassembly of `Image_flag_update` shows `update` zeroes `boot_fail_num`
  (flag word at byte offset 16) and writes both flag partitions. Added the
  two flag MTD partitions, reserve-size assertion, and a Nokia flash-only
  OpenWrt helper that mirrors and verifies this reset. The helper refuses to
  run unless persistent UBI `rootfs` is mounted at `/rom`, so RAM initramfs
  testing will not write the boot flags. Rebuild and test the flash boot path
  before attempting any firmware NAND write.
- First-stage bootbase analysis found that it selects `next_active` when the
  flags agree and loads the appended bootram after the 280-byte header,
  compressed kernel, and rootfs. It reads the Nokia CRC from that same
  header. The current `image0_is_valid=0` does not itself block a trial boot
  of image0; when the boot counter exceeds eight, first-stage code selects
  the other slot. The reset helper now mirrors the stock mechanism, but its
  MTD writes and fallback behavior remain untested on hardware. See
  `analysis/flash-layout.md` for the exact offsets and recovery limits.

Read-only hashes from the current RAM boot matched the backed-up stock
bootloader, romfile, image0, image1, OFLT and config region starts. Both stock
34 MiB firmware backups are byte-identical. Static inspection of the
second-stage `switchImage` handler showed that it toggles the selected slot
and writes the two flag partitions; no flag command was run. The stock HDR2
image has a 280-byte header and an appended compressed bootram, while the
generic OpenWrt image has a 256-byte header. A new local-only packer converts
the header, reserves the final image0 eraseblock for bootram, and updates the
image lengths and JAMCRC. A separate flash DTS/profile was added so the
existing RAM recovery image remains read-only. A dry run checked the packer
against an existing UBI TRX; it was a format test with a different board's
kernel, not a Nokia boot test. See [flash-layout.md](analysis/flash-layout.md)
for the map and remaining checks. No NAND or boot flags were changed.

## Initial work

1. **Stock access.** We obtained a root shell over the stock firmware's SSH
   service. This let us read flash and inspect the running system without
   changing its partitions.
2. **UART troubleshooting.** The J431 three-pad header produced readable boot
   output after correcting the wiring. A previous USB serial adapter's TX pin
   measured roughly 4–6 V, so we used an ESP32 board as the 3.3 V serial
   interface instead. The ESP32 was held in reset (`EN` to `GND`) so its USB
   serial bridge could be used directly. UART signals cross: router TX to
   adapter RX, router RX to adapter TX, and ground to ground. Do not connect
   the adapter's 5 V power pin to the router.
3. **Bootloader access.** The boot log revealed two bootloader stages. The
   first stage has a bootloader-upgrade prompt; the second stage has a
   three-second boot-command prompt. Pressing a key at the second prompt
   invokes a hidden authorization check. Repeated Enter caused three failed
   attempts and a reset loop. We analyzed the backed-up second-stage image,
   corrected the password derivation, and verified entry to `bootram>`.
   Details are in `analysis/bootloader-auth.md`; the derived password is kept
   in the local `bootpasswd.txt` file.
4. **Stock backup.** `backup-stock.sh` copied the non-overlapping MTD devices
   over SSH into `stock-backup/`. `mtd4` is a rootfs subpartition inside
   `mtd3`, so the script skips that duplicate range. It saves `/proc/mtd` and
   checksums in `stock-backup/proc-mtd.txt` and `stock-backup/SHA256SUMS`.
5. **Hardware inventory.** The stock boot log, PCI IDs, interfaces, device
   tree, and other read-only observations were collected under
   `analysis/stock-hardware/`. `analysis/hardware-summary.md` explains them.
6. **OpenWrt source and initial generic build.** We cloned upstream OpenWrt `main` at commit
   `9f5cd5e03`, selected the generic `econet/en7528` target with an initramfs,
   ran `make defconfig`, updated and installed feeds, and started `make -j2`.
   Feed and build logs are in `analysis/`.
7. **Nokia RAM boot.** We added a Nokia G-2425G-A profile and device tree,
   transferred its initramfs into RAM through `bootram>`, and jumped to it.
   Linux identified the board, saw 256 MiB of RAM (about 242 MiB reported as
   `MemTotal`), started four CPUs, and initialized NAND, PCIe, and Ethernet.
   The test device tree exposes only one `all_flash` MTD entry; this is a
   deliberate safety measure and is not a final flash partition map.
8. **WiFi discovery.** PCI devices `14c3:7603` and `14c3:7663` are present,
   but the first Nokia image had no matching driver modules or firmware and no
   `iw` utility. The next build selects the MT7603 and MT7615e drivers, MT7663
   AP firmware, and `iw` for testing.

## Dated progress

- **2026-11-29 — Nokia RAM boot verified.** The Nokia profile booted from
  RAM. `/proc/meminfo` reported `MemTotal: 247936 kB`; no OOM events appeared
  in the supplied log. `/proc/mtd` showed only the intentionally broad,
  non-final `all_flash` entry. PCI enumerated both WiFi devices, but the image
  lacked their drivers/firmware and `iw`.
- **2026-11-29 — WiFi-enabled build completed (reported).** Selected
  `kmod-mt7603`, `kmod-mt7615e`, `mt7663-firmware-ap`, and `iw`. The user
  reports that `make` finished. The manifest confirms `kmod-mt7603`,
  `kmod-mt7615e`, `kmod-mt7663-firmware-ap`, and `iw`. The image is
  7,631,204 bytes (XMODEM length `747164` hex) and is ready for another
  RAM-only boot test.
- **2026-11-29 — WiFi image transferred to RAM.** The bootloader memory words
  at `0x80020000` and `0x80767160` match the first and final words of the
  7,631,204-byte image. Ready to test by jumping to the image; no flash was
  written.
- **2026-11-29 — WiFi-enabled image booted from RAM.** Both PCI radios bound to
  `mt7603e` and `mt7615e`. The MT7603 firmware reports initialization complete.
  The MT7663 driver selected its `rebb` firmware fallback and registered a
  wireless PHY. `iw phy` now shows the radios and their 2.4/5 GHz capabilities;
  `iw dev` is empty because both generated AP interfaces are disabled in
  `/etc/config/wireless`. Both drivers reported random MAC addresses, and the
  5 GHz PHY reports 3 dBm while the current world regulatory rules allow up to
  20 dBm on some channels, so MAC/calibration/power behavior still needs
  investigation. No flash was written.
- **2026-11-29 — Wireless config inspected.** The generated `radio0` (2.4 GHz)
  and `radio1` (5 GHz) APs both have `disabled='1'`; regulatory domain is the
  generic world domain `00`. Next test: enable a secured 2.4 GHz AP on channel
  1, then investigate 5 GHz power and stock MAC/calibration data separately.
- **2026-11-29 — 2.4 GHz AP started.** Enabling `radio0` produced interface
  `phy0-ap0` in AP mode on channel 1 (2412 MHz), 20 MHz width, with reported
  20 dBm transmit power. Kernel logs showed repeated bridge state transitions,
  but `iw dev` confirms the AP interface exists. Next verify a client can see
  and associate with it; no flash was written.
- **2026-11-29 — WiFi association and LAN diagnosis.** UART logs show the
  phone authenticated, associated, and completed the WPA2 four-way handshake
  twice, then disconnected. This rules out a wrong WPA2 key as the immediate
  failure. On follow-up inspection, `br-lan` had only `eth0` as a bridge port;
  `phy0-ap0` was up but absent from the bridge. Hostapd logged
  `Failed to add interface phy0-ap0 into bridge br-lan: Invalid argument`,
  and no DHCP client exchange was logged. The likely issue is AP-to-LAN bridge
  integration, which explains association without usable network access. LAN
  itself is `192.168.1.1/24`, and dnsmasq/odhcpd are running with a DHCP pool.
  Next diagnose why netifd/hostapd is not adding the AP interface to `br-lan`;
  do not write the image to flash.
- **2026-11-29 — SSH status.** Dropbear is enabled and listening on TCP port 22
  on all IPv4 addresses, including `192.168.1.1`. The image has no root
  password set, so set one from the UART console before attempting normal
  password-based SSH. Also ensure the client is attached to the router's
  `192.168.1.0/24` LAN; the development workstation's usual network route may
  not reach this isolated address.
- **2026-11-29 — Ethernet/bridge root cause found; source fix prepared.** On
  the RAM boot, `ip link` showed all four DSA switch user ports (`lan1` through
  `lan4`) down, while `br-lan` contained only CPU-facing `eth0`. The Nokia
  compatible string was missing from `target/linux/econet/base-files/etc/board.d/02_network`,
  so OpenWrt fell through to the generic `eth0` LAN setup. Added
  `nokia,g-2425g-a` to the existing DSA-board list so defaults bridge
  `lan1 lan2 lan3 lan4`. This likely also addresses the AP bridge failure;
  rebuild and RAM-only test are pending. The router was powered off, clearing
  the previous RAM image and the runtime root password set during that session.
  No flash was written.
- **2026-11-29 — Nokia DSA fix RAM boot verified.** The rebuilt Nokia image
  booted from RAM. Kernel messages show all four DSA user ports added to
  `br-lan`; `lan4` negotiated 1 Gbps and entered forwarding state. The host
  received DHCP address `192.168.1.123/24` on its wired interface and routed
  `192.168.1.1` directly over that link. Ping returned 2/2 replies and TCP
  port 22 accepted a connection. LAN, DHCP, and SSH service reachability are
  now verified; password login and WiFi bridging remain to test. No flash was
  written.
- **2026-11-29 — Storage check.** Workspace used about 12 GB; filesystem had
  about 130 GB free. Most space is generated OpenWrt build output/cache. Keep
  it during active development to make incremental rebuilds faster. Keep the
  stock backup unchanged.
- **2026-11-29 — Project goal clarified.** Try to support all feasible device
  functions, including GPON where possible. The user's stable baseline target
  is working radios, LAN, USB, LEDs, SSH, and file transfer.
- **2026-11-29 — Display add-on idea.** Explore a USB-connected MCU driving a
  four-pin I2C OLED as a router status display, after USB host support is
  validated and the OLED interface is identified.

- **2026-11-29 — SSH login confirmed.** After the Nokia DSA network-default
  fix, the user set a root password in the new RAM session and connected over
  SSH from a computer on the wired LAN. The workstation received a DHCP
  address from OpenWrt and ping and TCP port 22 checks passed. Only `lan4` has
  been physically validated so far. The new WiFi-to-LAN bridge path remains
  untested.

- **2026-11-29 — Source review of remaining board support.** The EN7528 SoC
  tree defines a USB controller, but it is disabled and the Nokia device tree
  does not enable it or describe its VBUS control. The Nokia tree also has no
  board-specific LEDs or button nodes. These require board mapping and runtime
  validation; no new image build was started for them.

- **2026-11-29 — Live SSH reconnaissance after DSA fix.** Password login from
  the wired workstation succeeded. `br-lan` is up at `192.168.1.1/24`, contains
  `lan1`–`lan4`, and `lan4` has carrier; the other three ports had no cable
  during inspection. `MemTotal` is 247936 kB with 152076 kB available at the
  time of the check. Both `mt7603e` and `mt7615e` are loaded, and the boot log
  confirms their firmware started. Both default AP interfaces are disabled,
  so `iw dev` is empty in this boot. No USB devices enumerate, and only the two
  radio driver LEDs appear in `/sys/class/leds`. Dropbear listens on port 22;
  `dnsmasq` listens on the LAN. No FTP server binary was found. The running
  root filesystem is tmpfs and `/proc/mtd` exposes only `all_flash`, consistent
  with the RAM-only image. WiFi client connectivity, USB, board LEDs, buttons,
  FTP, and GPON remain unverified or unsupported.

- **2026-11-29 — 2.4 GHz WiFi client test passed.** The MT7603 AP was enabled
  with WPA2 as `Nokia-OpenWrt-Test`. The phone connected; `iw` reported its
  station authenticated, associated, and authorized, with RX and TX packets.
  `dnsmasq` assigned it `192.168.1.161`, and `brctl show` confirmed `phy0-ap0`
  is a member of `br-lan` alongside `lan1`–`lan4`. This verifies AP association,
  bridging, and DHCP after the DSA board-default fix. HTTP or SSH traffic from
  the phone to `192.168.1.1` has not yet been reported. The AP configuration
  is in RAM and will be lost on power off.

- **2026-11-29 — IP traffic and HTTP clarified.** The phone's browser could
  not open `http://192.168.1.1`. Live `netstat` showed no listener on TCP 80,
  and a wired `curl` received a connection failure as well, so this does not
  indicate a WiFi failure. From the router, three pings to the phone's DHCP
  address `192.168.1.161` all succeeded, confirming IP traffic over the AP.
  A separate wired-host-to-phone ping got no replies; the reason is not yet
  established and is not needed to explain the router's missing HTTP service.

- **2026-11-29 — 5 GHz AP connects; low power investigated.** The MT7663 AP
  started on channel 36 at 80 MHz. The phone authenticated, associated, and
  completed the WPA2 handshake, received DHCP address `192.168.1.182`, and
  `phy1-ap0` joined `br-lan`. The radio reports only 3 dBm; the phone saw one
  signal bar and `iw` showed about -77 dBm at the router. The mt76 driver
  derives its channel power from EEPROM calibration bytes. The running
  phy1 debugfs EEPROM/OTP views begin with zeros, and both radios use random
  MACs. The Nokia device tree has no EEPROM NVMEM mapping. A read-only scan of
  the complete 256 MiB NAND for aligned plain MT7663 EEPROM headers found no
  convincing candidate outside firmware image contents. The factory data
  source remains unidentified; do not guess or override transmit power values.

- **2026-11-29 — Factory 5 GHz EEPROM recovered.** Offline extraction of the
  stock `mtd6-config.bin` UBI filesystem found
  `configs/bin_ac/RT30xxEEPROM.bin`: exactly 1,536 bytes, MT7663 header
  `63 76`, a valid unicast MAC, and nonzero channel-36 power fields (43 in
  half-dBm units for both chains). The generic `configs/RT30xxEEPROM.bin` is a
  separate 512-byte radio EEPROM. The extracted tree includes credentials and
  is Git-ignored. Added `analysis/make-calibrated-ram-image.py` to inject the
  device-specific MT7663 bytes into the existing initramfs DTB under PCIe
  slot1's WiFi node for a private RAM-only test. In-memory image validation
  passed; the test image has not yet been written or booted. This does not yet
  establish a distributable calibration-loading method.

- **2026-11-29 — Live SSH calibration test prepared.** The running initramfs
  root filesystem is writable tmpfs, and `mt7615-common.ko` and `mt7615e.ko`
  are loadable modules. A new local mt76 patch loads a private
  `mediatek/nokia-g2425ga-mt7663-eeprom.bin` firmware file only on the Nokia
  MT7663, validates its 1,536-byte length and `0x7663` signature, then uses
  it as EEPROM data. The patch passes `patch --dry-run` against the current
  source. A whole-image upload is unnecessary for this test: rebuild the mt76
  package, copy the module and private EEPROM over SSH, and reload only the
  5 GHz modules. Build, runtime module load, and RF power remain untested.
  The private EEPROM must stay out of Git and public images.

- **2026-11-29 — Live 5 GHz EEPROM load confirmed.** The user rebuilt mt76,
  transferred the 1,536-byte private EEPROM and new `mt7615-common.ko` over
  SSH, then unloaded and reloaded the MT7615 modules. Source and destination
  SHA-256 hashes matched. The driver printed `loaded Nokia MT7663 factory
  EEPROM`; the re-enumerated radio is `phy2`, and channel 36 now reports
  20 dBm rather than 3 dBm. The loaded MAC is `00:0c:43:26:60:00`, which
  may be a generic EEPROM default; do not assume it is a unique board MAC.
  `rmmod mt7615e` emitted kernel WARN traces from NAPI/page-pool teardown,
  although the module subsequently loaded. Avoid repeated live unloads until
  investigated. The 5 GHz AP and phone range still need retesting. All
  runtime changes remain in RAM; NAND was not touched.

- **2026-11-29 — Calibrated 5 GHz AP restarted.** `wifi up radio1` created
  `phy2-ap0` on channel 36 at 80 MHz, and `iw dev` reports 20 dBm transmit
  power. `hostapd` reached `AP-ENABLED`, and the interface entered forwarding
  state in `br-lan`. No station was associated at the time of the SSH check.
  Phone signal, DHCP, and traffic after calibration remain to be tested.

- **2026-11-29 — Calibrated 5 GHz range improved.** The user reported five
  phone signal bars for `Nokia-OpenWrt-5G-Test` from the same location that
  previously showed one bar. This matches the AP's reported increase from
  3 to 20 dBm after loading the recovered EEPROM. A later read-only SSH check
  showed no associated station at that instant; the existing DHCP lease was
  from before the module reload. Confirm post-calibration association, a new
  DHCP lease, traffic, and sustained stability separately.

- **2026-11-29 — Source and documentation checkpoint.** The Nokia device
  tree, LAN defaults, RAM image profile, and temporary MT7663 EEPROM loader
  were committed in the separate OpenWrt checkout as `725b5ca56`. A patch
  export is kept under `patches/` in the project repository. This log remains
  chronological: new findings are appended here, while the README summarizes
  the current state and repeatable commands. Private EEPROM and stock backup
  files remain excluded from Git.

- **2026-11-29 — 5 GHz monitor interface created.** On the calibrated MT7663
  (`phy2`), `iw phy phy2 interface add mon0 type monitor` succeeded and
  `ip link set mon0 up` brought the interface up. `iw dev mon0 info` reports
  monitor mode and 20 dBm; a read-only SSH check confirmed `mon0` and the
  channel-36 AP coexist on `phy2`. An attempted `iw dev mon0 set channel 36`
  returned `Resource busy (-16)` while the AP was active, so the monitor
  cannot be independently tuned in this configuration. Packet reception has
  not yet been verified. Next goal: capture frames on the AP's channel, then
  test channel selection with the AP stopped. No NAND write was involved.

- **2026-11-29 — Next device-tree pass: USB host.** The EN7528 SoC tree has
  an xHCI controller and USB PHY, and the current kernel build already has
  `CONFIG_USB_XHCI_MTK=y` and `CONFIG_PHY_EN7528_USB=y`. The Nokia board tree
  had left the controller disabled, so it is now enabled for the next RAM
  image. The stock inventory shows the USB host MMIO region but does not
  identify this board's VBUS enable GPIO. This is a controller probe test;
  USB power and device enumeration remain unverified. No LED/button GPIOs
  were guessed, and the read-only NAND layout remains unchanged.

- **2026-11-29 — Stable MAC source mapped for the next RAM image.** The stock
  RI backup contains the base Ethernet MAC at offset `0x3e`. The first
  128 KiB of that backup and the running OpenWrt NAND view at absolute offset
  `0x06e40000` had identical SHA-256 hashes, confirming RI's raw location on
  this unit. Stock interface records show wired LAN uses base +0, 2.4 GHz
  uses base +9, and 5 GHz uses base +13. Added a read-only RI MTD partition
  with a `mac-base` NVMEM cell, plus NVMEM MAC references for GMAC and both
  PCIe WiFi nodes. Added band limits matching the stock radio roles. These
  changes need a new RAM boot to verify; they do not write NAND. The rest of
  the stock partition layout and radio calibration integration remain open.

- **2026-11-29 — Private image helper updated for the next tree.** The USB
  and RI-MAC device-tree pass adds an existing `wifi@0,0` node for the 5 GHz
  PCIe slot. Updated `analysis/make-calibrated-ram-image.py` to place
  `mediatek,eeprom-data` into that node instead of adding a second node with
  the same name. In-memory patch checks passed for both the old image and the
  new compiled device tree. This allows the next private RAM image to start
  with 5 GHz calibration already present and avoids repeating the live
  module unload that emitted kernel warnings.

- **2026-11-29 — USB and MAC source checkpoint.** The next RAM-test device
  tree was committed in the separate OpenWrt checkout as `462e2000f`; its
  portable diff is `patches/0002-nokia-g2425ga-usb-ri-mac-test.patch` in the
  project repository. The device tree passed preprocessing and `dtc` with
  only the existing EN7528 switch warning. The full image build and router
  test are still pending and remain user-run steps.

- **2026-11-29 — 2.4 GHz calibration format checked.** Stock config UBI has a
  512-byte `RT30xxEEPROM.bin` beginning with chip ID `0x7592`, which the
  MT7603 driver accepts. The current mt76 driver requests 1,024 bytes, so
  this stock file cannot be passed directly as its EEPROM. The 2.4 GHz AP
  works, but its present MAC is random and its calibration source has not
  been validated. The new RI NVMEM mapping should fix the MAC independently
  of that calibration question; test this after the next RAM boot.

- **2026-11-29 — USB and RI-MAC RAM image booted.** The user built the new
  initramfs, prepared a private image with the 1,536-byte factory MT7663
  EEPROM, transferred 7,455 XMODEM blocks, and booted it from RAM. The kernel
  detected the read-only `ri` MTD partition at `0x06e40000`, and `eth0`
  registered with `ac:37:28:6f:1a:b0` rather than a random MAC. xHCI probed
  at `1fb90000`, registered USB buses 1 and 2, and reported two USB 2 ports
  and one SuperSpeed port. The dummy regulator messages mean VBUS control is
  still unmapped; no physical USB device has been enumerated yet. The DSA
  switch and lan4 link came up. Radio MACs and network traffic after this
  boot remain to be checked. NAND was not written.

- **2026-11-29 — Embedded 5 GHz calibration fallback bug found.** During that
  boot, the patched MT7615 driver attempted the private firmware file,
  which is absent from a fresh initramfs, and logged EEPROM file unavailable
  (`-12`). Source inspection showed `mt76_eeprom_init()` had already loaded
  the embedded `mediatek,eeprom-data` property but the Nokia patch ignored
  its positive return value and proceeded to the eFuse fallback. Added an
  early return for a successful device-tree/NVMEM EEPROM load. A rebuild and
  RAM reboot are required to confirm 20 dBm at startup without module reload.
  The corrected patch passed a dry run against the clean mt76 source and was
  committed in the OpenWrt checkout as `ac3b6b582`; its project export is
  `patches/0003-nokia-mt7663-dt-eeprom-fallback.patch`.

- **2026-11-29 — Calibrated USB/RI RAM image verified at boot.** The user
  rebuilt mt76 and the full image, created a private calibrated image of
  7,632,145 bytes, transferred it by XMODEM, and booted from RAM. The Nokia
  EEPROM file fallback message is absent. Read-only SSH checks show 5 GHz
  channel 36 at 20 dBm immediately after boot, where the uncalibrated image
  reported 3 dBm. RI-backed addresses are `ac:37:28:6f:1a:b0` for wired,
  `ac:37:28:6f:1a:b9` for 2.4 GHz, and `ac:37:28:6f:1a:bd` for 5 GHz. The
  `ri` partition remains read-only. USB buses 1 and 2 and their root hubs are
  present; no attached USB device has been observed yet. This verifies the
  calibration and MAC source at startup but does not yet establish AP client
  traffic, USB VBUS, or long-term stability. NAND was not written.

- **2026-11-29 — Physical USB port enumerates a flash drive.** Inserting the
  user's USB drive produced `usb 1-2: new high-speed USB device number 2 using
  xhci-mtk`. A read-only SSH check found USB ID `154b:6000` with product name
  `USB Flash Drive` under `/sys/bus/usb/devices/1-2`. This confirms the
  existing port's VBUS and data path at USB 2 speed. No `/dev/sd*` appeared,
  and the current image lacks `kmod-usb-storage` and SCSI disk support. The
  next Nokia profile now includes USB storage, FAT/ext4 modules, `block-mount`,
  and the radio packages and `iw` for repeatable builds. Source commit
  `501a7164d` is exported as `patches/0004-nokia-usb-storage-profile.patch`.
  Block-device creation and mounting await the next RAM boot; NAND was not
  written.

- **2026-11-30 — USB mass storage and partition detection work.** After adding
  USB storage, SCSI, VFAT/ext4, and `block-mount` to the Nokia profile and
  rebuilding, the user booted a new private calibrated RAM image and inserted
  an 8 GB PNY USB drive. The kernel loaded `usb-storage`, detected the device,
  created `/dev/sda` and `/dev/sda1`, and reported 15,702,016 sectors on the
  disk. Read-only SSH confirmed the block nodes and loaded SCSI disk modules.
  `block info` identified `/dev/sda1` as a FAT32 (`vfat`) volume labeled
  `UBUNTU`.
  USB host, VBUS, mass-storage transport, and partition discovery now work on
  the existing port. Filesystem type and mounting, safe removal, sustained
  transfers, and the unpopulated second port remain untested. No NAND was
  written.

- **2026-11-30 — USB FAT32 read-only mount verified.** The user mounted
  `/dev/sda1` at `/mnt/usb` with `-o ro`. Listing the mounted volume showed
  Ubuntu installer contents (`EFI`, `boot`, `casper`, `dists`, `pool`, and
  `md5sum.txt`). This confirms filesystem driver support and successful
  read-only file access on the populated USB port. Write performance, safe
  removal, sustained transfers, and the unpopulated second port remain
  untested. NAND was not written.

- **2026-11-30 — Three physical buttons correlated to GPIO inputs.** A
  temporary sysfs scan configured GPIO offsets 0–39 as inputs and observed
  active-low transitions on offsets 30, 32, and 34. The user's physical
  layout and press order identify bottom-left WLAN as GPIO30, top-left WPS as
  GPIO34, and top-right button labeled LED as GPIO32. The bottom-right Reset
  button was deliberately not pressed. This is a live input observation, not
  yet a device-tree key binding; the correlation has not been repeated with a
  per-button scan. The temporary GPIO exports were released when scanning
  stopped. No GPIO was driven as an output and NAND was not written.

- **2026-11-30 — Board LED, GPON, and management UI audit.** Read-only SSH
  shows only `mt76-phy0` and `mt76-phy1` under `/sys/class/leds`, with no
  board LED output or input device registered. The top-right button labeled
  LED maps to GPIO32 as an input; this does not identify the LED output pins.
  The stock inventory contains `gpon0`/`gpon0.ani` and proprietary modules
  including `xpon`, `qdma_wan`, and `mtk_xpon_multicast`; the current OpenWrt
  image has no GPON interface or support. The RAM image also has no uhttpd,
  LuCI, or FTP server. LuCI and vsftpd packages are available in the source
  feeds, but neither has been selected or tested. No source or firmware
  changes were made during this audit.

- **2026-11-30 — Added provisional polled button bindings.** The Nokia board
  DTS now declares WLAN GPIO30 as `KEY_RFKILL`, WPS GPIO34 as
  `KEY_WPS_BUTTON`, and the button labeled LED on GPIO32 as
  `KEY_LIGHTS_TOGGLE`. Physical 2×2 layout: top-left WPS, top-right LED,
  bottom-left WLAN, bottom-right Reset. Reset remains unbound because it was
  not pressed during mapping. These GPIOs are polled every 100 ms, matching
  other Econet boards' handling of high GPIO offsets. The source change has
  not been built or boot-tested; the GPIO mapping was inferred from the
  user's button press order correlated with active-low transitions. The LED
  button will report a key event; physical LED outputs remain unmapped.

- **2026-11-30 — Added UART button event messages.** Target-specific
  `/etc/rc.button` handlers now write a message to `/dev/console` when WLAN
  (GPIO30), WPS (GPIO34), or LED (GPIO32) is pressed. WLAN and WPS handlers
  retain the standard OpenWrt radio-toggle and WPS behavior; the LED handler
  currently reports the event only. The handlers are source changes and still
  need to be built into a RAM image and tested over UART. Reset remains
  untouched.

- **2026-11-30 — Resolved a WPS handler package collision.** The first build
  stopped at package installation because a target overlay and the
  `wifi-scripts` package both installed `/etc/rc.button/wps`. Removed the
  duplicate target copy and added a board-name-guarded UART message to the
  existing WPS handler instead. The normal WPS handling remains in place;
  `wifi-scripts` release was bumped so the package is regenerated. Rebuild
  and UART testing are still pending.

- **2026-11-30 — Button-handler build completed.** The user reran the full
  OpenWrt build after the WPS collision fix. The Nokia initramfs kernel image
  was regenerated at 8,017,647 bytes, and the manifest lists `wifi-scripts`
  version `1.0-r6`. This confirms the corrected package set installed and the
  build reached image generation. The image has not yet been tested on the
  router; UART button messages and physical key events remain to verify.

- **2026-11-30 — Corrected physical button-to-GPIO mapping from UART tests.**
  The first UART tests showed the provisional labels were rotated. The tested
  mapping is top-left WPS GPIO32, top-right LED GPIO30, and bottom-left WLAN
  GPIO34; bottom-right Reset remains untested. Updated the Nokia DTS key GPIOs
  and the corresponding UART message labels. WLAN remains `KEY_RFKILL`, WPS
  remains `KEY_WPS_BUTTON`, and the LED-labeled key remains
  `KEY_LIGHTS_TOGGLE`. The UART messages and button dispatch worked in the
  previously booted image, but this corrected assignment is a source change
  and requires another build and RAM-boot before it is verified. NAND was not
  written.

- **2026-11-30 — Clarified physical button identities and corrected mapping.**
  Cross-checking the user's explicit physical-button correction against the
  old image's GPIO labels showed the mapping in the prior entry was inverted.
  Correct physical mapping is WLAN GPIO32, WPS GPIO30, and LED GPIO34. Updated
  the DTS and UART labels accordingly. The running image remains the older
  mapping; corrected sources still need a build and RAM-boot. Reset remains
  untested, and NAND was not written.

- **2026-11-30 — Started board LED mapping investigation.** Read-only checks on
  the running RAM image show only `mt76-phy0` and `mt76-phy1` in `/sys/class/leds`;
  debugfs currently shows just the three requested button GPIOs. Stock firmware
  contains `led_drv.ko`, `tcledctrl.ko`, `libledapi.so`, and `libsal_led.so`,
  including G2425GA-specific code. The extracted board LED config files are
  empty, so the physical output GPIO table is not yet established. REA's MIPS
  provider rejected this module's ABI metadata; local MIPS binutils were used
  for inspection. No GPIO outputs were changed. Continue static table tracing
  or use verified stock runtime controls before adding LED pins to the DTS.

- **2026-11-30 — Verified physical 2.4 GHz LED control.** In the RAM-booted
  OpenWrt shell, the user pulsed `/sys/class/leds/mt76-phy0/brightness` five
  times; the front-panel WLAN 2.4 GHz indicator blinked five times. Repeating
  the same test with `mt76-phy1` changed no visible front-panel indicator.
  This maps the driver LED `mt76-phy0` to the physical 2.4 GHz LED only. The
  5 GHz radio was disabled during the `phy1` pulse test, so that negative
  result is inconclusive. The 5 GHz and remaining board LED outputs remain
  unknown. Stock firmware's
  G2425GA LED table contains vendor-specific identifiers; see
  [analysis/led-mapping.md](analysis/led-mapping.md) for raw evidence.

- **2026-11-30 — Repeated 5 GHz driver LED test with an active interface.**
  The user created `mon5g` on `phy1`, brought it up, and pulsed
  `/sys/class/leds/mt76-phy1/brightness` five times. The monitor interface
  was active on channel 36, yet no front-panel indicator visibly changed.
  The temporary monitor interface was removed after inspection. This narrows
  the earlier negative test: the 5 GHz front-panel LED still requires separate
  board output mapping. It does not establish that the driver LED is
  electrically unwired.

- **2026-11-30 — Decoded the stock G2425GA LED pin map.** The stock
  `led_drv.ko` board records use virtual pin numbers. The G2425GA branch of
  stock `gpio_mgr.ko` maps those numbers to 11 distinct SoC GPIOs. Live,
  temporary sysfs tests confirmed GPIO8 drives Power green (active HIGH) and
  GPIO28 drives Power red (active HIGH). Group tests gave provisional names for
  several other outputs, but one reported label shifted; each needs an
  individual retest before binding it in the device tree. GPIO6 changed an
  indicator during LOW, with its label still to confirm. A reusable
  `analysis/test-led-gpio.sh` script prints HIGH/LOW phases and restores each
  pin to input. See [analysis/led-mapping.md](analysis/led-mapping.md).
