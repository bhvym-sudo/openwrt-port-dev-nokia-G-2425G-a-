# Nokia G-2425G-A flash bring-up

This is a candidate layout for a persistent OpenWrt image. No OpenWrt image
has been written to NAND or booted from it yet. The normal RAM profile remains
the recovery environment with a read-only `all_flash` view.

## Evidence from this unit

The stock `/proc/mtd` backup and read-only `/dev/mtd0` reads from the RAM boot
agree on these physical offsets (128 KiB eraseblocks):

| Region | Start | Size | Evidence |
| --- | ---: | ---: | --- |
| Bootloader | `0x00000000` | `0x00040000` | First eraseblock SHA-256 matches `mtd0-bootloader.bin` |
| Romfile | `0x00040000` | `0x00040000` | First eraseblock matches `mtd1-romfile.bin` |
| Image0 | `0x00080000` | `0x02200000` | First eraseblock matches `mtd2-image0.bin` |
| Image1, currently selected | `0x02280000` | `0x02200000` | First eraseblock matches `mtd3-linux.bin` |
| Image OFLT | `0x04480000` | `0x00f00000` | First eraseblock matches `mtd5-image_oflt.bin` |
| Config | `0x05380000` | `0x00800000` | First eraseblock matches `mtd6-config.bin` |
| RI | `0x06e40000` | `0x00040000` | Raw NAND and backup previously compared |

The complete `mtd2-image0.bin` and `mtd3-linux.bin` backups have the same
SHA-256 (`b8ed3639fc0296ded26f740307c5629087e9b3860215e0cc163245d735c1e4f8`).
The boot log reports `active = 1`, so image0 is the candidate slot and image1
is the stock fallback. The `bootram> switchImage` handler was inspected
statically: it toggles the selected image and writes flag and flagback at
`0x06dc0000` and `0x06e00000`. This has **not** been executed for the candidate.

The stock image is `HDR2` with a **280-byte** header. Its kernel starts at
`0x118`, and the header reports compressed kernel size `4,098,754`, rootfs
size `24,147,231`, and second-stage bootram size `82,630` bytes. The total
length `28,328,895` and JAMCRC match the backup. The appended bootram
decompresses to 267,136 bytes. The generic OpenWrt TRX uses a 256-byte
header, so it cannot be written unchanged to this device.

The local-only image packer converts that header to 280 bytes, retains a 4 MiB
kernel boundary, places UBI at `0x400000` within image0, pads the UBI region
to the last eraseblock, copies bootram from the owner's stock backup, and
updates all lengths and JAMCRC. It rejects a kernel without the Nokia flash
device tree. A format-only dry run using an existing OpenWrt UBI TRX confirmed
the converted header, LZMA kernel at `0x118`, UBI at `0x400000`, and bootram at
`0x21e0000`. That dry run used a different board's kernel and was deleted.

The flash DTS reserves image0's final eraseblock for bootram. The region
`0x00480000`–`0x02260000` is named `ubi`; image1 and stock data partitions
remain read-only. The original Nokia RAM DTS is unchanged.

To build this candidate, select the `nokia_g2425ga_flash` target profile in
OpenWrt's configuration and run the normal build from `openwrt/`. The builder
reads the owner's `stock-backup/mtd3-linux.bin` by default; it fails if that
backup or the Nokia flash device tree is missing. The output name ends in
`nokia_g2425ga_flash-squashfs-tclinux.trx`. It is private because it includes
the stock bootram. Keep it out of public releases. Keep the original
`nokia_g2425ga` profile available for read-only RAM recovery.

## Validation still required before any write

1. Build the Nokia flash candidate and inspect its header, UBI and bootram
   offsets. The output contains the stock bootram and is local-only.
2. Verify the BMT mapping and exact MTD layout on the router with read-only
   probes. The flash DTS enables the EcoNet BMT used by the stock bootloader;
   current RAM boots did not enable it.
3. Establish and test the image0 selection and recovery path using the backed
   up image1 and bootloader. Do not change flags before the candidate is ready.
4. Resolve factory 5 GHz calibration for the flash image. The present private
   RAM test image embeds device-specific EEPROM in its DTB; the flash
   candidate does not yet do this.
5. Prove UBI rootfs mounts and settings persist, then implement and test a
   Nokia-specific `sysupgrade` path. The generic EcoNet upgrade handler does
   not include this board and would not preserve the appended bootram.

Do not use the existing initramfs `.bin` as a flash image. Do not write the
candidate until the remaining checks and recovery procedure are complete.
