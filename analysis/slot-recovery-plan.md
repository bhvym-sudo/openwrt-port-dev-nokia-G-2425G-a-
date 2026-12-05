# Stock slot selection trial before an OpenWrt NAND write

Status: automatic stock-to-stock failover observed; manual `switchImage`
trial remains untested.

Important live finding: the current RAM boot's `flag` and `flagback` copies
both read `(commit=0, next_active=0, image0_valid=1, image1_valid=0,
boot_fail_num=8)`. They are saved privately and match each other byte for
byte. The first stage increments the counter at each boot and flips slots
when it exceeds eight. The following uninterrupted UART boot confirmed
selection of stock image1 and counter reset; stock Linux reached its CLI and
ran its success script. See `stock-failover-2026-12-05.log`. A raw flag reread
and current image0 integrity check are the next read-only gates.

## Purpose

The first persistent OpenWrt trial would replace image0. Before that, verify
that the bootloader can select image0 and return to image1 while both slots
still contain the stock firmware. A full read of the current `stock_fallback`
(image1) partition matches `stock-backup/mtd3-linux.bin` exactly. The saved
stock image0 and image1 backups were byte-identical at capture time, but the
current image0 has not yet been fully read under the corrected flash profile.

The bootloader's `switchImage` command was inspected statically and appears
to toggle selection by writing both `flag` and `flagback`. The first stage
also writes boot metadata on startup. A successful RAM boot and fallback
readback do not prove that the selector or rollback works. Since this trial
modifies NAND metadata, do not issue `switchImage` until its baseline and
recovery path have been checked.

## Preconditions to establish

1. Keep working UART access and the proven RAM boot path available. Confirm
   the exact current firmware image hash and retain the stock backups outside
   the router. Never use dynamic `/dev/mtdN` numbers without checking
   `/proc/mtd` in that boot.
2. The full current kernel log was captured. It has no NAND/ECC/remap errors;
   see `analysis/flash-layout.md` for other recorded driver messages.
3. Both current flag partitions were captured and decoded. Before any later
   switch trial, recapture and decode at least the first five
   little-endian 32-bit fields: `commit`, `next_active`, `image0_is_valid`,
   `image1_is_valid`, and `boot_fail_num`. Preserve exact raw copies and
   hashes. The saved stock baseline was `(1, 1, 0, 1, 0)` in both copies;
   current values after the expected automatic fallback and stock boot.
4. Verify current image0 integrity and reconcile any difference with its
   stock backup. The BMT driver is configured to remap the image0 kernel and
   flag ranges on some read errors, so reads through the current flash
   profile may themselves change NAND metadata. Choose a diagnostic route
   deliberately; do not describe such reads as guaranteed no-write.
5. Write down the exact expected post-switch flag state and a restore path
   for a partial flag write before testing selection. A safe restore command
   has not yet been validated on this hardware.

## Controlled selection trial, once preconditions pass

Enter `bootram>` over UART, record the current selection, then use the
bootloader's selector to choose image0. Boot stock firmware and verify the
first-stage `active` value and normal startup. Return to `bootram>`, select
image1, boot again, and confirm `active = 1`. Compare both flag copies after
each transition. Do not assume two invocations of `switchImage` always restore
the initial state if an earlier write or boot fails. Stop at any checksum,
read, flag-copy, or boot discrepancy; preserve the UART log.

Only after the stock-to-stock selection and return are demonstrated should
the team prepare a first image0 write plan. That separate plan must include
the exact image, write boundary, verification, boot counter behavior, and
fallback steps. This file does not authorize a NAND write.
