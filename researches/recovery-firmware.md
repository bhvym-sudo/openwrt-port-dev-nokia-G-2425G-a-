# Minimal RAM recovery and firmware updater

## Goal

Maintain a small, stable Nokia G-2425G-A initramfs that boots from `bootram>`
into RAM and provides a dependable recovery and image0 update environment.
Normal feature development goes into the persistent image0 TRX. Rebuild the
recovery initramfs only when its own kernel, drivers, network, storage, or
recovery tools need to change, or when a RAM-only hardware test is needed.

This is a separate build artifact from the full image0 TRX. Both come from the
OpenWrt source tree, but the initramfs is not converted from the TRX (or vice
versa). The intended routine is:

1. Send the small initramfs to RAM over UART/XMODEM and boot it.
2. Transfer the candidate image0 TRX from the development computer over wired
   Ethernet into router RAM (for example, `/tmp`).
3. Check its checksum, format, size, target partition, and current NAND/UBI
   state before making any flash change.
4. Write the TRX to image0's `tclinux` partition, verify it, then reboot.

The initramfs is a temporary installer/recovery environment; the full TRX is
the firmware that persists in image0. Keep the current known-good recovery
image unchanged while developing its replacement.

## Recovery-tool capabilities to build

- UART console and wired Ethernet/SSH, with an explicit password setup step.
- Small footprint: only the kernel, board support, NAND/UBI inspection and
  required network/transfer tools, checksum utilities, and flash verification
  tools. Radio research packages belong in the persistent image unless a
  specific RAM test requires them.
- A preflight command that prints the board, `/proc/mtd`, image slot, NAND
  BBT/BMT status, UBI attachments and mounts, candidate image size/hash, and
  exact target partition.
- A guarded update command that refuses unknown image formats, a size beyond
  the image0 partition, a checksum mismatch, an unexpected MTD map, or a
  target filesystem that is mounted or still attached to UBI. Never silently
  detach or erase a live filesystem; the safe detach/rewrite sequence must be
  established and tested on this board first.
- Explicit confirmation of the image0 target, NAND write, readback
  verification, and a saved operation log. No automatic slot changes, flag
  edits, BBT/BMT writes, or writes to calibration/identity partitions.
- Optional USB image source and diagnostic-log export after the wired update
  path is reliable.

The currently observed RAM-boot device tree exposes image0's `ubi` partition.
On 2026-12-06, RAM boot auto-attached `mtd5` as `ubi0`, discovered the `rootfs`
and `rootfs_data` volumes, and created `ubiblock0_0`. Read-only SSH recon showed
only tmpfs/proc/sysfs mounts, with no UBIFS volume mounted. The updater must
remove the ubiblock and cleanly detach UBI before writing the parent `tclinux`
partition, then confirm the detach succeeded. On 2026-12-07, the minimal
recovery image booted, `ubiblock --remove /dev/ubi0_0` and
`ubidetach -d 0 /dev/ubi_ctrl` succeeded, and the image0 write passed `mtd
verify`. See [FLASHING-BETA2.md](../FLASHING-BETA2.md). The owner did not
provide a post-detach path listing; the first persistent boot later mounted
`/rom` and `/overlay` and found both new packages.

## Development and validation plan

1. Record the known-good current UART initramfs artifact, exact byte size,
   XMODEM block count, SHA-256, build config, and successful boot evidence.
2. Create a dedicated minimal initramfs profile/config while preserving the
   current recovery image as a fallback. Keep the Nokia flash profile and
   required BBT/BMT support. **Implemented on 2026-12-06** as
   `nokia_g2425ga_flash_recovery`; its exact build config is saved at
   `analysis/nokia-g2425ga-recovery.config`.
3. Remove research and general-purpose packages from this recovery image only
   after confirming UART console, Ethernet, SSH/file transfer, NAND map,
   checksum, `mtd write`, and `mtd verify` tools remain available. The built
   root contains wired networking/Dropbear, `mtd`, NAND/UBI utilities, and no
   Aircrack-ng, `iw`, radio drivers, packet-capture tools, or radio firmware.
4. Measure the new image and compare its XMODEM block count with the current
   image. **Built and RAM-booted:** the new image is 6,851,979 bytes
   (6,692 1-KiB XMODEM blocks), SHA-256
   `e8a3b0f958ea4aa5a017db60e11cdb023c2254d43d7b9365b2dc1d857079fe0c`.
   The existing tested UART image is 10,369,163 bytes (10,127 blocks), so the
   new artifact cuts the transfer by 3,517,184 bytes / 3,435 blocks (33.9%).
   The 2026-12-07 trial confirmed UART boot, partition map, BBT/BMT, wired
   SSH transfer, checksum, and flash tools.
5. Test updater preflight against the real image0 UBI attachment. The manual
   remove/detach sequence succeeded; encode the same checks in a guarded
   updater before automating another write.
6. Validate a complete update cycle with a known image, exact partition
   boundaries, successful readback verification, and reboot into image0. The
   write and verification passed; first persistent boot is pending.
7. Keep the recovery image and UART instructions versioned alongside each
   release. Publish the generic recovery tool separately from device-specific
   boot images; a bootable image still requires board-specific support.

## Status

The dedicated recovery profile and image are built and RAM-booted. It was
used for a verified image0 update on 2026-12-07. No guarded updater script
exists yet. The beta 2 image completed its first persistent boot; monitor
injection and boot-counter readback are pending.

Build notes and the configuration mistakes encountered during this build are
recorded in `PROGRESS.md`. In brief: the first recovery profile reused the
shared initramfs and was byte-identical to the old image; per-device rootfs
configuration was then enabled, and the clean recovery config produced the
smaller image. The old recovery manifest was stale after that build and was
regenerated from the built root's APK database.
