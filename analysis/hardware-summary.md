# Nokia G-2425G-A stock hardware inventory

Read-only collection from the running stock firmware on 2026-11-29 is in
`stock-hardware/inventory.txt` and `stock-hardware/dmesg.txt`. The capture
script is `collect-stock-hardware.sh`. The live device tree is saved as
`stock-hardware/live-device-tree.tar` and extracted under
`stock-hardware/device-tree/`.

| Component | Observation |
|---|---|
| SoC | EcoNet EN7528; stock kernel identifies machine as `econet,en751221` |
| CPU | Four logical MIPS 1004Kc processors |
| RAM | 256 MiB reported by bootloader; stock Linux uses 240 MiB |
| NAND | Micron MT29F2G01 SPI NAND, 256 MiB, 128 KiB erase blocks, 2 KiB pages |
| 2.4 GHz Wi-Fi | PCI `14c3:7603`, stock `mt7603eap` driver |
| 5 GHz Wi-Fi | PCI `14c3:7663`, stock `rtpci` driver |
| Ethernet | Stock exposes `eth0` through `eth3`, plus internal `eth` |
| Optical | Stock `pon` interface and proprietary `xpon` module |

The live stock device tree contains the SoC compatible string, interrupt
controller, WDMA, and WED nodes only. It does **not** describe the board's
LAN port mapping, NAND partitions, GPIO LEDs, or buttons. Those details need
to come from other stock evidence or direct hardware testing.

The bootloader `mtd` output is saved in `bootram-mtd.txt`. Its calculated
inactive-image kernel/rootfs end addresses exceed the 256 MiB NAND capacity,
so they must not be used as flash destinations. The Linux `/proc/mtd` layout
is saved in `stock-hardware/inventory.txt`; logical subpartitions overlap
their parent image partitions.

Initial OpenWrt milestone: build and boot the upstream generic EN7528
initramfs in RAM, then create a board-specific DTS. Upstream references:

- https://github.com/openwrt/openwrt/blob/main/target/linux/econet/image/en7528.mk
- https://github.com/openwrt/openwrt/blob/main/target/linux/econet/dts/en7528_generic.dts

The stock optical stack is proprietary. Basic Linux/OpenWrt boot, serial,
Ethernet, and Wi-Fi must be assessed separately from GPON service support.

The upstream OpenWrt checkout is in `../openwrt` at commit `9f5cd5e03`.
Its generic EN7528 initramfs profile is configured in `../openwrt/.config`.
Build output is captured in `../analysis/build.log`. The bootloader's `xmdm`
receiver accepts XMODEM CRC packets (including 1 KiB STX blocks); the
`send-xmodem.py` sender was checked against a simulated receiver on a local
pseudo-terminal. It has not yet been used on the router.
