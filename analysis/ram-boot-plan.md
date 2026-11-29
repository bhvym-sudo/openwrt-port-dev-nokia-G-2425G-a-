# Generic EN7528 initramfs RAM boot experiment

Status: image built and checked; transfer and boot on this Nokia are **not yet
tested**.

## Local image

- File: `../openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-en7528_generic-initramfs-kernel.bin`
- Size: 6,446,760 bytes (`0x625ea8`); 6,296 XMODEM 1 KiB blocks.
- Expected RAM start: `0x80020000`, from upstream
  `openwrt/target/linux/econet/image/Makefile` (`KERNEL_LOADADDR`).
- Expected end: `0x80645ea8`, below the second-stage bootloader's linked
  address `0x81f00000`.
- The published `sha256sums` file verifies this image locally.

The image is a raw MIPS kernel plus appended device tree, not a TRX or a
flashable Nokia image. The generic device tree is only for initial bring-up.

## Bootloader evidence

- `xmdm <addr> <len>` parses both arguments as hexadecimal and passes them to
  the XMODEM receive routine. It writes to RAM, not NAND. Bootloader handler
  `0x81f00970` in `bootram-image1-analysis.elf`.
- `jump <addr>` parses a hexadecimal address and calls it as a code pointer.
  Bootloader handler `0x81f017a4`. This is static analysis; a boot of this
  OpenWrt image has not been observed.
- The local `send-xmodem.py` tool was tested against a simulated receiver,
  not against this router.

REA evidence: `ev_f5936bcccba88a2e677168bc5ae9f93ed56f188bb18919a3ede25490602de026`
for the jump handler, and the corresponding complete `analyze_function`
result for `0x81f00970` for XMODEM argument parsing.

## Procedure

1. Keep the router powered at `bootram>`. Exit picocom with `Ctrl+A`, then
   `Ctrl+X`; do not reset the router.
2. From the project root, run:

   ```sh
   python3 analysis/send-xmodem.py \
     openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-en7528_generic-initramfs-kernel.bin \
     0x80020000 --port /dev/ttyUSB0
   ```

   The sender starts `xmdm` itself and reports block progress. At 115200 baud,
   this transfer may take around ten minutes.
3. Reopen picocom at 115200 8N1 and inspect the bootloader's transfer result.
   Do not issue `jump` until the transfer result and RAM contents are checked.

No command in this procedure writes flash.
