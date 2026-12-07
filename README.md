# Nokia G-2425G-A OpenWrt port

OpenWrt now boots from image0 on this Nokia ONT. It has survived a second
NAND boot with persistent UBI overlay. Stock image1 remains intact as the
fallback. The stock first-stage bootloader
updates its boot flags and failure counter on every boot. The candidate
includes the stock 250-entry BBT setting. A boot-success helper bug found on
the first NAND boot was fixed in source and the live persistent overlay; the
beta 2 TRX containing the fix has now been written, verified, and booted from
image0. The normal recovery RAM profile retains a
read-only all-flash MTD view; the separate flash-profile RAM image exposes the
candidate partitions.

For the chronological work log, see [PROGRESS.md](PROGRESS.md). Hardware
inventory and bootloader notes are under [analysis](analysis/).

The future upstream submission and release checklist is in
[OPENWRT-RELEASE-HANDOFF.md](OPENWRT-RELEASE-HANDOFF.md).

## Current status

| Function | Result |
| --- | --- |
| RAM boot and console | Works at 115200 8N1; four MIPS CPUs and 256 MiB RAM detected |
| NAND | 256 MiB Micron SPI NAND detected; corrected flash-profile RAM boot finds factory BBT/BMT; stock image0 was backed up and matched before the first OpenWrt write; OpenWrt image0 write and verification passed; stock fallback remains intact |
| Wired LAN | DSA switch and LAN bridge work; lan4 has a 1 Gbps link; lan1–lan3 need physical tests |
| LAN DHCP and SSH | Computer received 192.168.1.123/24 and logged in as root over wired SSH |
| 2.4 GHz radio | MT7603 WPA2 AP works; phone received DHCP and replied to 3/3 router pings |
| 5 GHz radio | MT7663 WPA2 AP connects and gives DHCP; live factory EEPROM load raised reported AP power from 3 to 20 dBm; phone reported five bars at the prior one-bar location |
| Wi-Fi monitor | Passive capture worked on both radios: 10 frames each, zero kernel drops; independent channel change returned `Resource busy` while an AP was active |
| Factory MACs | RI-backed wired and both radio MACs verified: LAN `ac:37:28:6f:1a:b0`, 2.4 GHz `...:b9`, 5 GHz `...:bd` |
| USB | PNY 8 GB FAT32 drive enumerates as `/dev/sda1` and mounts read-only; file listing works |
| Buttons | UART testing corrected the physical mapping: WLAN GPIO32, WPS GPIO30, LED GPIO34. DTS and handler labels now match; corrected image still needs build/test. Reset remains untested |
| Board LEDs | `mt76-phy0` visibly controls 2.4 GHz. Stock driver decoding and live tests confirmed Power green GPIO8 and Power red GPIO28; other candidates need individual label/polarity checks before adding `gpio-leds` nodes |
| Web UI and FTP | Neither uhttpd/LuCI nor an FTP server is present in the RAM image; the source feeds include LuCI and vsftpd |
| GPON | Stock firmware exposes `gpon0` and loads proprietary `xpon` drivers; GPON has no OpenWrt support or test yet |
| Persistent flash | Expanded image0 boots from NAND and mounts its UBIFS overlay; aircrack-ng, aireplay-ng, tcpdump, iperf3, ethtool, and lsusb are present. Stock image1 remains intact. Private MT7663 EEPROM was restored; `iw phy` now reports 20 dBm max on channel 36. APs remain disabled and traffic testing is pending |

## Persistent flash work

The [flash layout and validation notes](analysis/flash-layout.md) explain the
separate Nokia flash profile and what must pass before any NAND write. It
preserves stock image1 as a recovery slot. The existing RAM profile and its
upload commands below remain the tested way to boot OpenWrt today.
The next controlled recovery check is outlined in
[slot-recovery-plan.md](analysis/slot-recovery-plan.md).

The separate 6.85 MB UART recovery initramfs is built at
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash_recovery-initramfs-kernel.bin`.
It is about 34% smaller than the existing tested UART image and retains wired
SSH plus NAND/UBI tools. It booted on 2026-12-07 and was used to update
image0 after removing `ubiblock0_0` and detaching `ubi0`. The written TRX
passed `mtd verify`; its first NAND boot mounted `/rom` and `/overlay`, and
the new packages were present. The exact owner-run
procedure and stop conditions are in [FLASHING-BETA2.md](FLASHING-BETA2.md).
A guarded updater script remains future work. See
[recovery research](researches/recovery-firmware.md).

The complete stock fallback partition was read through the corrected flash
profile and matched the saved stock image1 SHA-256. This confirms the recovery
slot's contents are still intact. The following UART boot confirmed automatic
selection of stock image1 at the counter threshold; see
[failover evidence](analysis/stock-failover-2026-12-05.log).

## Progress dashboard

This dashboard groups the checks by device function. Each labeled row is one
check: green passed, yellow partial or constrained, dark not tested, and red
blocked. The overall percentage counts a partial check as half complete. It is
a test coverage snapshot that predates the first NAND boot; it does not mean
the firmware is fully tested. Historical detail stays in [PROGRESS.md](PROGRESS.md).

![Nokia G-2425G-A OpenWrt test progress dashboard](progress-map.svg)

The Nokia board network defaults now bridge the switch's physical lan1–lan4
ports. Physical traffic has been confirmed only on lan4. The 2.4 GHz MAC is
verified from the RI partition. The 5 GHz radio originally reported 3 dBm;
the stock MT7663 EEPROM now loads at boot and channel 36 reports 20 dBm. The
user previously reported five phone signal bars after calibration. Association,
DHCP, throughput, and sustained stability still need retesting on the current
image.

The current private RAM image reads the stock RI partition for stable LAN and
WiFi MAC addresses. All three MACs were verified over SSH after boot. The
embedded MT7663 calibration is effective at startup: 5 GHz channel 36 now
reports 20 dBm without a module reload. Phone association and traffic still
need retesting with this new image.

## Build the RAM image

The OpenWrt checkout and selected Nokia profile are in [openwrt](openwrt/).
The Nokia profile selects the MT7603 and MT7615e drivers, MT7663 AP firmware,
USB storage and FAT/ext4 support, `block-mount`, `iw`, `aircrack-ng`,
`mdk4`, `wireless-tools`, `tcpdump-mini`, `iperf3`, `ethtool`, and `usbutils`.
The Nokia source changes are also exported as standalone patches in
[patches](patches/) because `openwrt/` is a separate Git checkout excluded
from this repository. Run the build yourself from a computer terminal:

~~~sh
cd ~/Desktop/nokia-G-2425G-a/openwrt
make defconfig
set -o pipefail
make -j2 2>&1 | tee ../analysis/build-usb-storage.log
~~~

The test image is:

~~~text
openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga-initramfs-kernel.bin
~~~

The separate minimal `nokia_g2425ga_flash_recovery` RAM profile is for the
wired flash workflow. It excludes Wi-Fi and the new wireless utilities; it is
not the feature RAM profile above. To rebuild it from the saved configuration:

~~~sh
cd ~/Desktop/nokia-G-2425G-a/openwrt
cp .config /tmp/nokia-feature.config
cp ../analysis/nokia-g2425ga-recovery.config .config
make defconfig
set -o pipefail
make -j2 2>&1 | tee ../analysis/minimal-recovery-build.log
cp /tmp/nokia-feature.config .config
make defconfig
~~~

To rebuild the flash profile, copy `../configs/nokia-g2425ga-flash.config` to
`.config`, run `make defconfig`, then `make -j2`. The flash TRX includes private
stock bootram and must stay local. A full flash build can overwrite the minimal
recovery filename with a shared initramfs; run the minimal recovery build last
before using that RAM image.

### Unit-specific MT7663 calibration in future private flash builds

The beta 2 image flashed on 2026-12-07 created fresh `rootfs_data`, so the
previously restored EEPROM in overlay disappeared. The owner copied the
private 1,536-byte EEPROM back into the running overlay and rebooted; the
driver then logged `loaded Nokia MT7663 factory EEPROM`, and channel 36
reported 20 dBm. That repairs the running installation, but a future fresh
image would otherwise repeat the loss.

The flash profile now selects `nokia-private-mt7663-eeprom`, a local package
that places the owner's EEPROM in the immutable image at
`/lib/firmware/mediatek/nokia-g2425ga-mt7663-eeprom.bin`. The minimal recovery
profile overrides `DEVICE_PACKAGES` and excludes it. The package Makefile is
tracked; its `files/` directory is Git-ignored. Before a private flash build,
populate it from the owner's backup and check the hash:

~~~sh
cd ~/Desktop/nokia-G-2425G-a
mkdir -p openwrt/package/nokia-private-mt7663-eeprom/files
cp analysis/stock-hardware/config-ubi/0/configs/bin_ac/RT30xxEEPROM.bin \
  openwrt/package/nokia-private-mt7663-eeprom/files/nokia-g2425ga-mt7663-eeprom.bin
chmod 600 openwrt/package/nokia-private-mt7663-eeprom/files/nokia-g2425ga-mt7663-eeprom.bin
sha256sum openwrt/package/nokia-private-mt7663-eeprom/files/nokia-g2425ga-mt7663-eeprom.bin
~~~

For this unit, the expected SHA-256 is
`eb4f9b61033f0667e8c380f2c8ce23f1185a1c7ab939073c29769d8c988514a1`.
Then build from `configs/nokia-g2425ga-flash.config` as above and verify the
new flash manifest and rootfs contain the package and file. This produces a
**device-specific private TRX** containing both stock bootram and factory
calibration; do not upload it to a public release or use it on another unit.

## Upload and boot from RAM

1. Open the 115200 baud UART console and enter the second-stage bootloader's
   bootram prompt. See [bootloader notes](analysis/bootloader-auth.md) for the
   previously verified access method.
2. Exit picocom so the sender can open /dev/ttyUSB0.
3. From the project directory, run:

~~~sh
cd ~/Desktop/nokia-G-2425G-a
python3 analysis/send-xmodem.py \
  openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga-initramfs-kernel.bin \
  0x80020000 --port /dev/ttyUSB0
~~~

The sender issues the bootloader's xmdm command and transfers the image.
After it reports that the transfer was acknowledged, reopen picocom:

~~~sh
picocom -b 115200 --flow n /dev/ttyUSB0
~~~

At the bootram prompt, run:

~~~text
jump 80020000
~~~

The image and any settings made in it disappear when the router is powered
off. Set the root password again with passwd after each RAM boot. To avoid
confusing OpenWrt's SSH host key with the stock firmware's key at the same
address, connect from the wired computer with:

~~~sh
ssh -o HostKeyAlias=nokia-openwrt-ram -o CheckHostIP=no root@192.168.1.1
~~~

## Smaller recovery image

The dedicated recovery image is 6,851,979 bytes (6,692 XMODEM blocks) and
keeps wired SSH plus NAND/UBI tools. It was RAM-booted and used for the beta 2
image0 write and verification. To send it from the project directory:

~~~sh
python3 analysis/send-xmodem.py \
  openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash_recovery-initramfs-kernel.bin \
  0x80020000 --port /dev/ttyUSB0
~~~

At `bootram>` run `jump 80020000` after the XMODEM transfer is acknowledged.
The recovery build configuration is saved in
`analysis/nokia-g2425ga-recovery.config`. Follow the verified preflight and
UBI detach sequence in [FLASHING-BETA2.md](FLASHING-BETA2.md) before any
image0 write.

## Test the recovered 5 GHz calibration

The extracted stock EEPROM is private and ignored by Git. The patch in
`openwrt/package/kernel/mt76/patches/999-mt7615-nokia-eeprom-firmware.patch`
lets the MT7663 driver load it from `/lib/firmware/mediatek/` on this Nokia
board. This is a temporary, RAM-only driver test. Rebuild only the mt76
package from the computer:

~~~sh
cd ~/Desktop/nokia-G-2425G-a/openwrt
make package/kernel/mt76/clean
make package/kernel/mt76/compile -j2 V=s
~~~

Then transfer the private EEPROM and new `mt7615-common.ko` over SSH to the
running RAM image. From the project directory on the computer:

~~~sh
cd ~/Desktop/nokia-G-2425G-a
ssh -T -o HostKeyAlias=nokia-openwrt-ram -o CheckHostIP=no root@192.168.1.1 \
  'cat > /lib/firmware/mediatek/nokia-g2425ga-mt7663-eeprom.bin' \
  < analysis/stock-hardware/config-ubi/0/configs/bin_ac/RT30xxEEPROM.bin
ssh -T -o HostKeyAlias=nokia-openwrt-ram -o CheckHostIP=no root@192.168.1.1 \
  'cat > /tmp/mt7615-common.test.ko' \
  < openwrt/build_dir/target-mipsel_24kc_musl/linux-econet_en7528/mt76-2026.10.28~0936617d/mt7615/mt7615-common.ko
~~~

From a router SSH shell, run these commands one at a time and stop if any
module removal or load fails:

~~~sh
cp /lib/modules/$(uname -r)/mt7615-common.ko /tmp/mt7615-common.stock.ko
wifi down radio1
rmmod mt7615e
rmmod mt7615-common
cp /tmp/mt7615-common.test.ko /lib/modules/$(uname -r)/mt7615-common.ko
modprobe mt7615e
wifi up radio1
dmesg | grep -E 'Nokia MT7663|mt7615e' | tail -20
iw phy phy1 info | grep -A8 '5180.0 MHz'
~~~

The stock firmware and NAND are untouched. The driver log confirmed `loaded
Nokia MT7663 factory EEPROM`, and the PHY channel-36 power limit rose from
3 to 20 dBm. The phone showed five bars at the prior one-bar location. The
RAM changes disappear after power-off. An initial embedded-calibration boot
exposed a driver fallback bug; the source fix now returns when
`mt76_eeprom_init()` reports an EEPROM from device tree or NVMEM. The corrected
RAM image reports 20 dBm on 5 GHz at startup with no missing Nokia EEPROM
file request.

For the next RAM boot, prepare a private image from the newly built kernel
image without another driver unload. The helper adds calibration to the
existing 5 GHz WiFi node while preserving its RI-based MAC reference:

~~~sh
cd ~/Desktop/nokia-G-2425G-a
python3 analysis/make-calibrated-ram-image.py \
  analysis/stock-hardware/config-ubi/0/configs/bin_ac/RT30xxEEPROM.bin \
  openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga-initramfs-kernel.bin \
  analysis/calibration/private/nokia-5g-calibrated-initramfs.bin
~~~

Upload that output file with the XMODEM sender, then jump to `80020000` as
above. Check `dmesg`, `iw dev`, and the reported MAC addresses. Do not publish
the test image: it contains this device's factory EEPROM.

Quick checks on the running router:

~~~sh
cat /proc/meminfo | head
cat /proc/mtd
ip link
brctl show
iw phy
iw dev
~~~

## Next work

1. Check calibrated 5 GHz phone association, DHCP, throughput, and stability;
   test physical lan1–lan3 ports.
2. Verify that `mon0` captures 5 GHz frames while the AP runs, then test
   channel selection with the AP stopped. Keep this as a diagnostic feature.
3. Rebuild and RAM-boot the corrected polled button bindings: WLAN GPIO32,
   WPS GPIO30, LED GPIO34. Confirm UART messages and actions. Map the
   board's LED output pins separately; the button
   labeled LED is an input and does not identify an LED GPIO. Do not bind the
   untested Reset control yet.
4. Find the 2.4 GHz radio calibration path. The corrected Nokia flash profile
   now RAM-boots with BBT/BMT initialized and the stock fallback readback
   verified. Check image0 read integrity and design/test the recovery and
   persistent boot procedure before writing image0. See
   [flash layout](analysis/flash-layout.md).
5. Add and test LuCI/uhttpd after setting a root password. Add FTP only if
   needed; GPON requires separate driver and hardware investigation because
   the stock implementation is proprietary.

Stock backups are in the local stock-backup directory; keep them private and
unchanged. The current OpenWrt device tree deliberately exposes NAND as a
single read-only all_flash partition.
