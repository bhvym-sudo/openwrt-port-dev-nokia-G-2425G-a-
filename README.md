# Nokia G-2425G-A OpenWrt development notes

This folder is the working record for bringing up OpenWrt on a Nokia
G-2425G-A ONT. OpenWrt has booted successfully from RAM using a Nokia-specific
device tree. Development is still in the hardware validation stage; no image
has been written to flash.

## Where we are now

- Stock firmware still boots, and its root shell is reachable by SSH.
- A working 115200 8N1 UART connection shows both bootloader stages and Linux
  boot messages. The second-stage `bootram>` prompt is accessible.
- Stock flash partitions have been copied to `stock-backup/`, with sizes and
  SHA-256 checksums recorded.
- Hardware and bootloader observations are saved in `analysis/`.
- Official OpenWrt source is checked out in `openwrt/`. The Nokia-specific
  initramfs image booted successfully from RAM. It sees the full 256 MiB RAM
  and initializes PCIe, NAND, and Ethernet. A follow-up build with WiFi
  drivers and firmware selected is in progress; see the progress log below.

The public Git repository tracks notes, scripts, and the small build
configuration fragment in `configs/`. It excludes stock flash dumps, device
configuration exports, passwords, logs, extracted binaries, and the separate
upstream OpenWrt checkout. Those excluded files remain available locally.

## What happened, in order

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

## Hardware observed so far

| Part | Evidence |
| --- | --- |
| SoC | EcoNet EN7528; stock Linux reports `econet,en751221` |
| CPU | Four MIPS 1004Kc logical processors |
| RAM | 256 MiB in bootloader; stock Linux uses 240 MiB |
| Flash | 256 MiB Micron MT29F2G01 SPI NAND; 128 KiB erase blocks |
| 2.4 GHz Wi-Fi | PCI ID `14c3:7603`; device enumerates, OpenWrt driver not yet tested |
| 5 GHz Wi-Fi | PCI ID `14c3:7663`; device enumerates, OpenWrt driver not yet tested |
| Network | Four stock LAN interfaces (`eth0`–`eth3`); optical `pon` interface |

The stock device tree is sparse and does not tell us the Nokia board's full
LAN mapping, LEDs, buttons, or NAND partition layout. The optical stack uses
proprietary stock software; OpenWrt booting successfully would not by itself
establish working GPON service.

## Important files

| Path | Purpose |
| --- | --- |
| `nokia-uart.log` | Captured serial boot output |
| `stock-backup/` | Raw stock flash reads; keep these private and unchanged |
| `analysis/bootloader-auth.md` | Explanation of bootloader authorization and observed commands |
| `analysis/bootram-help.txt` | `bootram>` help output |
| `analysis/bootram-mtd.txt` | Bootloader's partition report |
| `analysis/hardware-summary.md` | Hardware findings and limits |
| `analysis/stock-hardware/` | Read-only stock inventory and live device tree |
| `analysis/send-xmodem.py` | Local XMODEM-CRC sender for the bootloader's RAM receiver |
| `openwrt/.config` | Current Nokia EN7528 initramfs build configuration and selected packages |
| `configs/en7528-generic-initramfs.config` | Shareable minimal target selection |
| `analysis/build.log` | Completed OpenWrt build output |

The bootloader's `mtd` output contains calculated inactive-image addresses
that exceed the physical 256 MiB NAND size. **Do not use those addresses as
flash destinations.** The generic OpenWrt device tree also contains broad
placeholder NAND ranges. Neither is a Nokia-specific flash map.

## Current next steps

1. Confirm both WiFi radios finish firmware startup and are visible to `iw`.
2. Test radio operation and then check Ethernet ports, USB, LEDs, and other
   board hardware.
3. Refine the device tree and OpenWrt profile from test results. Keep flash
   installation out of scope until the NAND partition map and recovery path
   have been independently verified.

## Project target

The goal is to bring up as much of the Nokia G-2425G-A hardware and software
as practical, including both WiFi radios, all LAN ports, USB, LEDs and buttons,
and the optical/GPON interface if support can be developed. A good stable
version should at least provide dependable WiFi, LAN, USB, LEDs, SSH access,
and file transfer (FTP as requested). Validate these functions before planning
a persistent flash installation.

An optional add-on idea is a small status display connected through USB. A
four-pin 0.96-inch OLED is commonly an I2C device, so it would need a USB-to-I2C
bridge or a small MCU (for example, an ESP32) between the router and display;
the OLED must not be wired directly to USB data pins. First validate USB host
support and identify the OLED pinout/controller.

No OpenWrt image has been written to the router's flash during this work.

## Build record

The initial generic and Nokia-specific initramfs builds were launched from
`openwrt/`. Their images are test artifacts, not flash upgrades. The current
WiFi package build uses the same tree and incremental build cache. We are
keeping progress notes and build configuration as development history; there
is no need to publish every intermediate image.

The current package selections are:

```sh
CONFIG_PACKAGE_kmod-mt7603=y
CONFIG_PACKAGE_kmod-mt7615e=y
CONFIG_PACKAGE_kmod-mt7663-firmware-ap=y
CONFIG_PACKAGE_iw=y
```

### Progress log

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
  The MT7663 driver began loading firmware, selecting its `rebb` fallback
  after the preferred `mt7663pr2h.bin` file was not found; final radio state
  still needs checking. No flash was written.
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

To inspect the completed build log and images:

```sh
cd /home/tenebris/Desktop/nokia-G-2425G-a
tail -50 analysis/build.log
ls -lh openwrt/bin/targets/econet/en7528/
```

Further OpenWrt changes can be built from `openwrt/` with `make -j2`; most
already-built tools are reused.
