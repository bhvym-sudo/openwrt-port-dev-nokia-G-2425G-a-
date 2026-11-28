# Nokia G-2425G-A OpenWrt development notes

This folder is the working record for bringing up OpenWrt on a Nokia
G-2425G-A ONT. **OpenWrt has not been booted on this unit yet.** The first
goal is a temporary OpenWrt boot from RAM, with serial output and basic
hardware checks. A board-specific firmware image and flash installation come
later, after the RAM boot and recovery method are understood.

## Where we are now

- Stock firmware still boots, and its root shell is reachable by SSH.
- A working 115200 8N1 UART connection shows both bootloader stages and Linux
  boot messages. The second-stage `bootram>` prompt is accessible.
- Stock flash partitions have been copied to `stock-backup/`, with sizes and
  SHA-256 checksums recorded.
- Hardware and bootloader observations are saved in `analysis/`.
- Official OpenWrt source is checked out in `openwrt/`. Its **generic EN7528
  initramfs** profile is configured and a `make -j2` build is running. The
  build log is `analysis/build.log`. There is no completed image yet as of
  this README.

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
6. **OpenWrt source and build.** We cloned upstream OpenWrt `main` at commit
   `9f5cd5e03`, selected the generic `econet/en7528` target with an initramfs,
   ran `make defconfig`, updated and installed feeds, and started `make -j2`.
   Feed and build logs are in `analysis/`.

## Hardware observed so far

| Part | Evidence |
| --- | --- |
| SoC | EcoNet EN7528; stock Linux reports `econet,en751221` |
| CPU | Four MIPS 1004Kc logical processors |
| RAM | 256 MiB in bootloader; stock Linux uses 240 MiB |
| Flash | 256 MiB Micron MT29F2G01 SPI NAND; 128 KiB erase blocks |
| 2.4 GHz Wi-Fi | PCI ID `14c3:7603`, stock `mt7603eap` driver |
| 5 GHz Wi-Fi | PCI ID `14c3:7663`, stock `rtpci` driver |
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
| `openwrt/.config` | Current generic EN7528 initramfs build configuration |
| `configs/en7528-generic-initramfs.config` | Shareable minimal target selection |
| `analysis/build.log` | Current OpenWrt build output |

The bootloader's `mtd` output contains calculated inactive-image addresses
that exceed the physical 256 MiB NAND size. **Do not use those addresses as
flash destinations.** The generic OpenWrt device tree also contains broad
placeholder NAND ranges. Neither is a Nokia-specific flash map.

## What we are trying to prove next

1. Finish the generic EN7528 initramfs build and identify its kernel/image
   files under `openwrt/bin/targets/econet/en7528/`.
2. Determine the exact RAM load address, image format, and execution method
   accepted by this bootloader. Its `xmdm <addr> <len>` command receives bytes
   into RAM; it does **not** flash them. The local XMODEM sender passed a
   simulated receiver test but has not been tried on this router. The
   bootloader's `go` behavior for an uploaded image is still unknown.
3. Attempt a temporary boot only after the image and boot command are
   validated. Capture the complete serial log and check UART, RAM, NAND
   detection, LAN, and PCI devices.
4. Build a Nokia-specific device tree and image definition from those results.
   Assess Wi-Fi and GPON separately. Plan any flash installation only after a
   working RAM boot, correct partition map, and tested recovery path.

No OpenWrt image has been written to the router's flash during this work.

## Monitoring and resuming the build

The current build was launched from `openwrt/` with:

```sh
make -j2 > ../analysis/build.log 2>&1
```

To watch the existing build from a second terminal:

```sh
cd /home/tenebris/Desktop/nokia-G-2425G-a
tail -f analysis/build.log
```

If that build has already finished or stopped when returning later, check
the end of the log and the output directory before rerunning `make`:

```sh
cd /home/tenebris/Desktop/nokia-G-2425G-a
tail -50 analysis/build.log
ls -lh openwrt/bin/targets/econet/en7528/
```

An interrupted OpenWrt build can generally be resumed from `openwrt/` with
`make -j2`; do not start a second build while the current one is still running.
