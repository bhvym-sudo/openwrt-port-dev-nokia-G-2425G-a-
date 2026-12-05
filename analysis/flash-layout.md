# Nokia G-2425G-A flash bring-up

This is the layout for a persistent OpenWrt image. The first OpenWrt candidate
was written to image0 and verified on 2026-12-05, then booted twice from NAND.
The boot-success helper needed a live overlay fix; see
`first-nand-boot-2026-12-05.log`.
The normal RAM profile remains
the recovery environment with a read-only `all_flash` view.

The first flash-profile build produced
`openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx`
(35,603,142 bytes; SHA-256
`5e51d276df3b8d0e1eec04c613984f2eba2631fb55c89a4eee30708395c7337d`). Local
checks confirmed its 280-byte header, valid JAMCRC, 4 MiB kernel boundary,
Nokia flash-DTS strings in the kernel, UBI magic at slot offset `0x400000`,
and bootram at `0x21e0000`. It predates the boot-success counter handling and
must not be used for a flash trial.

After adding that handling, the profile was rebuilt on 2026-12-02. The new
TRX is the same size, 35,603,142 bytes, with SHA-256
`d062e318f0e7a9d8525c2f6e11c8d0c40f86ff9a581e539b2b2d76d1fc48e523`.
Independent local checks passed for its HDR2 header and component lengths,
JAMCRC, UBI magic at `0x400000`, stock bootram at `0x21e0000`, decompression
of the kernel and bootram, and the flash DTS markers. The helper is present in
the staged root filesystem. These checks validate packaging, not hardware
flash behavior. At that stage, no image had been written to NAND. The later
2026-12-05 write is recorded in `image0-first-write-2026-12-05.log`; the later
NAND boot is recorded in `first-nand-boot-2026-12-05.log`.

On 2026-12-05, the 250-entry BBT setting was added and the profile was rebuilt
again. The TRX first flashed to image0 was 35,603,142 bytes with SHA-256
`c17df15d9d28c5deea207eebfc8fdc99c22e2de34fcdff1a1d8e0f71d5f3c2f3`.
The new flash-profile initramfs SHA-256 is
`36573ee1c3fd773218786da9837402437a1985e0f7171d81379886746f54402b`.
Offline checks confirmed the 250-entry property in both embedded device
trees; the TRX passed header/JAMCRC validation, has UBI magic at `0x400000`,
and has an exact copy of the stock bootram at `0x21e0000`. Neither image has
been boot-tested at that point, and the TRX has not been written to NAND.

The corrected flash-profile initramfs was subsequently RAM-booted on
2026-12-05. The live driver reported BMT at block 2047 and BBT at block 1885,
then `BBT & BMT found`. Its summary was 2048 total blocks, 1885 user blocks,
zero factory-bad and worn blocks, and 163 reserve blocks. `/proc/mtd` showed
the expected image0 kernel, UBI, reserved bootram, stock fallback, and flag
partitions. No `/rom` mount appeared in `/proc/mounts`, and the delayed helper
printed `skipping boot counter reset: persistent UBI root not mounted` on UART.
The 250-entry setting therefore fixes the observed BBT initialization failure.
This is a RAM boot
check; image0 reads, NAND writes, and flash boot remain unvalidated. The owner
subsequently read all 272 eraseblocks of `/dev/mtd7` (`stock_fallback`), and
the SHA-256 exactly matched the saved stock image1 backup:
`b8ed3639fc0296ded26f740307c5629087e9b3860215e0cc163245d735c1e4f8`.
This verifies fallback partition read integrity under the current flash
profile. Automatic stock-to-stock selection of image1 was subsequently
observed on UART; see `stock-failover-2026-12-05.log`. A later manual
`switchImage` selected image0 and OpenWrt booted from it.

Read-only SSH reconnaissance of the same RAM boot saved both 256 KiB flag
partitions privately. They are byte-identical and decode to
`(commit=0, next_active=0, image0_valid=1, image1_valid=0, boot_fail_num=8)`.
This differs from the original stock backup `(1, 1, 0, 1, 0)`. The first-stage
bootloader updates flag metadata on each boot, including RAM boots. The
OpenWrt helper's observed `skipping boot counter reset` message only proves
that the helper did not itself write the flags. Based on the first-stage code,
the next boot increments eight to nine, flips selection to image1, and resets
the counter. The subsequent UART boot confirmed this transition and stock
startup on image1. Manual `switchImage` was subsequently tested once to select
image0 for the first OpenWrt NAND boot.

The full private RAM-boot `dmesg` is saved at
`analysis/flash-profile-ram-dmesg-2026-12-05.log`. It has no NAND read/ECC
errors, but does report no valid UBI magic in `mtd5` because image0 still
contains the stock format, plus the known MT7663 EEPROM and PHY LED pinctrl
issues. Keep these errors in the release evidence; the UBI message should be
rechecked after a persistent OpenWrt image is eventually installed.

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

Static analysis of the extracted **first-stage** bootbase clarifies startup.
Its `selectImage` routine reads the flags, increments `boot_fail_num`, and
selects `next_active` when `commit` agrees with it. It does not reject a slot
merely because `image0_is_valid` is currently zero. When the recorded boot
counter exceeds eight, it changes selection and validity flags to the other
slot. The counter is incremented on each attempt; a successful boot must
reset it somewhere later.
The observed stock state (`commit=1`, `next_active=1`, `active=1`,
`image0_is_valid=0`, `image1_is_valid=1`) therefore does not by itself prevent
one trial boot of image0. The routine writes both flag copies on each start,
so even a trial boot changes stock metadata. This is code analysis, not a
tested recovery procedure. Relevant first-stage routines are at `0x83fb825c`
(selection), `0x83fb8520` (bootram loading), and `0x83fb689c` (HDR2 CRC check)
in `bootbase-stage1-analysis.elf`.

The stock flag backup shows the first five little-endian fields in order:
`commit`, `next_active`, `image0_is_valid`, `image1_is_valid`, and
`boot_fail_num`. The first stage increments the last field on each attempt.
The stock rootfs shows the success marker: `rcS` starts
`/usr/exe/clean_boot_fail_counter.sh`, which waits 70 seconds and runs
`Imagetool update`. Static inspection of that MIPS utility's
`Image_flag_update` routine shows `update` clears the 32-bit counter at offset
16 and writes both flags partitions while preserving the other flag fields.
The flash profile now includes `flag` and `flagback` MTD partitions and a
Nokia-only startup helper that follows this behavior and verifies each write.
It refuses to run unless `/proc/mounts` shows the persistent `ubiN:rootfs`
volume mounted as squashfs on `/rom`; this prevents a RAM initramfs boot from
changing the NAND flags. The helper has been built but still needs hardware
validation of the persistent root mount and flag writes.

## 2026-12-02 — Flash-profile initramfs BMT finding

The flash-profile initramfs was transferred and booted from RAM. Its MTD map
has the expected image0 layout: `tclinux` at `0x00080000`, a 4 MiB kernel
subpartition, UBI at `0x00480000` with size `0x01de0000`, and the reserved
`nokia_bootram` eraseblock at `0x02260000`. It also exposes the stock fallback,
flag copies, RI/backups, and other stock data ranges. `/proc/mounts` confirms
that persistent `ubiN:rootfs` is not mounted, so this boot did not run the
boot-counter reset helper and did not write the flags.

The NAND driver found the existing BMT at block 2047 and installed the
requested remap ranges, but then logged:
`BBT not found and econet,can-write-factory-bbt is unset, giving up`. The
driver source confirms that missing BBT causes BMT initialization to return
`-EIO` unless factory-BBT writing/reconstruction is explicitly enabled. The
MTD partitions still appeared in `/proc/mtd`, but that does not prove the
mapping layer initialized successfully or that writes are safe. Do not write
the candidate or boot-counter flags until this is resolved.

The driver supports different factory BBT table sizes (250 or 1000 entries;
default 1000), so a format/table-size mismatch is one possibility, not a
confirmed cause. Enabling `econet,can-write-factory-bbt` is not a casual fix:
the driver warns that rebuilding the factory BBT can cause data loss. Next
session: inspect the stock reserve blocks and bootloader BBT format read-only,
compare it with the driver's parser/table-size settings, and choose a
non-destructive way to initialize BMT support before any NAND write.

## 2026-12-05 — Factory BBT format identified read-only

The normal RAM profile's read-only `all_flash` view was used to copy physical
blocks 1885–2047 (163 eraseblocks, 21,364,736 bytes) into the ignored private
file `analysis/nand-reserve-2026-12-05.bin`. The file's SHA-256 is
`fc902b26a56ffbde3cf55e6e21df242a0971540095156f96f62daba0e7be5f7c`.
Block 1885 begins with `RAWB`; block 2047 begins with `BMT`.

The `RAWB` header is version 1 with zero entries and stored checksum 1. The
driver's checksum is version + entry count + all table bytes. With 250
entries, all table bytes are zero and the computed checksum is 1. With the
driver's default 1000 entries, the computed checksum is 54821 because bytes
beyond the 250-entry table are `0xff`. The flash DTS now requests
`econet,bbt-table-size = <250>`. This explains the prior parser failure. The
corrected profile has been built and checked offline but has not yet been
boot-tested. Keep factory-BBT
reconstruction disabled.

The first stage reads bootram, kernel, and rootfs lengths from header offsets
`0x9c`, `0x50`, and `0x54`. It locates bootram at
`slot_start + 0x118 + kernel_len + rootfs_len`. The candidate packer places
that address at the start of image0's reserved last eraseblock. The same
first-stage CRC routine starts at header offset `0x118`; this confirms why a
generic 256-byte HDR2 cannot serve as the Nokia factory image.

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

1. The current candidate's header, CRC, UBI/bootram offsets, stock bootram,
   and embedded Nokia flash DTS have passed local checks. Keep this TRX local
   because it contains the stock bootram.
2. The rebuilt flash-profile initramfs has now RAM-booted and recognized both
   factory tables. The delayed helper skipped NAND flag writes as intended.
   The full stock fallback read matches its backup. Next verify image0 read
   integrity and design a testable recovery path before a first flash trial.
3. Confirm the flash boot mounts `ubiN:rootfs` on `/rom`, then test counter
   reset and image0 selection/recovery using stock image1 and the backed-up
   bootloader. The helper's NAND flag writes have not been run on hardware.
   Automatic stock-to-stock fallback is observed; manual selection and
   recovery from a damaged image0 remain untested.
4. Resolve factory 5 GHz calibration for the flash image. The present private
   RAM test image embeds device-specific EEPROM in its DTB; the flash
   candidate does not yet do this.
5. Prove UBI rootfs mounts and settings persist, then implement and test a
   Nokia-specific `sysupgrade` path. The generic EcoNet upgrade handler does
   not include this board and would not preserve the appended bootram.

Do not use the existing initramfs `.bin` as a flash image. Do not write the
candidate until the remaining checks and recovery procedure are complete.
The planned stock-to-stock selector check and its preconditions are in
[`slot-recovery-plan.md`](slot-recovery-plan.md).
