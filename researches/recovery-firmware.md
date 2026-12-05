# Dedicated recovery firmware in image1

## Idea

After the main OpenWrt system is reliable in image0, replace stock image1
with a small recovery system. Keep image1 independently bootable so the
bootloader's automatic failover can start it when image0 repeatedly fails.

## Useful functions

- UART and wired LAN access with authentication.
- Read-only hardware diagnostics: NAND health, boot flags, kernel log,
  Ethernet, USB, radio detection, and factory-data checks.
- Verify a candidate image and its destination before repairing image0.
- Back up or restore image0 while leaving the bootloader, calibration, RI,
  flags, BBT/BMT, and other device-specific data alone.
- Record a diagnostic report on a USB drive or send it over the LAN.
- A deliberate way to select image0 after a verified repair, plus an option
  to stay in recovery.

## Portability and constraints

The diagnostic tools and user interface could be shared across many router
models. The bootable firmware itself needs a build for each device or board
family: this Nokia needs its own boot header, bootram arrangement, kernel,
device tree, NAND layout, radio data handling, and slot flag logic. A single
raw image cannot safely boot on arbitrary devices.

The current image1 partition is 34 MiB and marked read-only in the OpenWrt
flash profile. Before replacing it, build and test the recovery system from
RAM, prove it can boot from its intended slot, and validate image0 repair and
boot selection on hardware. Keep the current stock image1 until those checks
pass. Preserve external backups and the UART RAM boot path as independent
recovery options.

## Status

Research idea only. No recovery image has been built or written to NAND.
