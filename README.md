# Nokia G-2425G-A OpenWrt port

OpenWrt boots from RAM on this Nokia ONT. The stock firmware and flash remain
intact. This is a development image: the device tree has a read-only
all-flash MTD view, so it is not ready for installation to NAND.

For the chronological work log, see [PROGRESS.md](PROGRESS.md). Hardware
inventory and bootloader notes are under [analysis](analysis/).

## Current status

| Function | Result |
| --- | --- |
| RAM boot and console | Works at 115200 8N1; four MIPS CPUs and 256 MiB RAM detected |
| NAND | 256 MiB Micron SPI NAND detected; read-only RI partition probes at `0x06e40000`, full Nokia partition layout still needs validation |
| Wired LAN | DSA switch and LAN bridge work; lan4 has a 1 Gbps link; lan1–lan3 need physical tests |
| LAN DHCP and SSH | Computer received 192.168.1.123/24 and logged in as root over wired SSH |
| 2.4 GHz radio | MT7603 WPA2 AP works; phone received DHCP and replied to 3/3 router pings |
| 5 GHz radio | MT7663 WPA2 AP connects and gives DHCP; live factory EEPROM load raised reported AP power from 3 to 20 dBm; phone reported five bars at the prior one-bar location |
| 5 GHz monitor | `mon0` can be created and brought up alongside the AP; packet capture remains to test, and independent channel change returned `Resource busy` while the AP was active |
| Factory MACs | RI-backed wired MAC appeared in the new boot; radio MACs still need a runtime check |
| USB | xHCI controller probes and registers two USB buses; VBUS power and device enumeration are untested |
| LEDs and buttons | Only radio driver LEDs appear in sysfs; board LEDs and buttons lack device-tree definitions |
| Web UI, FTP, and GPON | No HTTP or FTP server is installed; GPON is not validated on OpenWrt |

The Nokia board network defaults now bridge the switch's physical lan1–lan4
ports. Physical traffic has been confirmed only on lan4. The 2.4 GHz MAC is
currently random. The 5 GHz radio originally reported 3 dBm; a stock MT7663
EEPROM from the config UBI image raised its PHY limit to 20 dBm in a live SSH
test. The restarted AP also reports 20 dBm and is bridged to LAN. The EEPROM
supplies MAC `00:0c:43:26:60:00`; its uniqueness and board mapping need
verification. The phone showed five signal bars where it previously showed
one. Post-calibration association, DHCP, and throughput still need a separate
check.

The current RAM image reads the stock RI partition for stable LAN and WiFi
MAC addresses. The first boot showed the RI partition and a nonrandom wired
MAC. The injected 5 GHz calibration needs another image: the temporary mt76
patch continued into its fallback path after reading the device-tree EEPROM.
That source bug is fixed locally but has not been rebuilt or tested yet.

## Build the RAM image

The OpenWrt checkout and selected Nokia profile are in [openwrt](openwrt/).
The build includes the MT7603 and MT7615e drivers, MT7663 AP firmware, and
iw. The Nokia source changes are also exported as a standalone patch in
[patches](patches/) because `openwrt/` is a separate Git checkout excluded
from this repository. Run the build yourself from a computer terminal:

~~~sh
cd ~/Desktop/nokia-G-2425G-a/openwrt
set -o pipefail
make -j2 2>&1 | tee ../analysis/build-network-dsa.log
~~~

The test image is:

~~~text
openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga-initramfs-kernel.bin
~~~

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
RAM changes disappear after power-off. The first boot with calibration embedded
in the device tree did **not** confirm that the driver used it; the patch's
fallback path overwrote the loaded data. The source fix now returns when
`mt76_eeprom_init()` reports an EEPROM from device tree or NVMEM. Rebuild and
RAM-test this change before treating the image as calibrated.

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
3. Test a USB device in the physical port; map VBUS control if needed. Map
   LEDs and buttons before adding their Nokia device-tree definitions.
4. Rebuild and confirm the embedded 5 GHz EEPROM is used at boot; verify the
   RI-based radio MAC mapping and find the 2.4 GHz radio calibration
   path. Build a verified Nokia NAND partition map and recovery procedure
   before considering a persistent flash image.
5. Add a web UI or file transfer service and investigate GPON after the core
   network is stable.

Stock backups are in the local stock-backup directory; keep them private and
unchanged. The current OpenWrt device tree deliberately exposes NAND as a
single read-only all_flash partition.
