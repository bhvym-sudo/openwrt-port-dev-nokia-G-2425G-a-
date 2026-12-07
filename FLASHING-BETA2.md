# Nokia G-2425G-A beta 2: image0 flash procedure

This records the 2026-12-07 owner-run update of image0. The minimal wired
recovery initramfs booted over UART, the private TRX was transferred over LAN4,
`ubiblock0_0` was removed, `ubi0` was detached from `mtd5`, and `mtd verify`
reported `Success` after writing `tclinux`. First persistent boot and runtime
tests are still pending. Stock image1, flags, BMT settings, and NAND layout were
not intentionally changed by the Linux flash commands.

## Exact artifacts from this trial

| Purpose | Local file | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| RAM recovery | `openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash_recovery-initramfs-kernel.bin` | 6,851,979 | `e8a3b0f958ea4aa5a017db60e11cdb023c2254d43d7b9365b2dc1d857079fe0c` |
| Persistent image0 | `openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx` | 35,603,142 | `61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb` |

The TRX is 48,442 bytes below the 34 MiB `FACTORY_SIZE`. It embeds bootram
copied from this owner's stock NAND backup and **must not be published or used
on another unit**. The minimal recovery image has no Wi-Fi test packages and
is not the persistent firmware.

## Procedure used

1. On UART at 115200 8N1, enter `bootram>` using the already verified access
   method in the private [bootloader notes](analysis/bootloader-auth.md). Close
   picocom with `Ctrl+A`, then `Ctrl+X`. On the computer, from the repository
   root, send the recovery image:

   ```sh
   python3 analysis/send-xmodem.py \
     openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash_recovery-initramfs-kernel.bin \
     0x80020000 --port /dev/ttyUSB0
   ```

   After XMODEM is acknowledged, reopen the console with
   `picocom -b 115200 --flow n /dev/ttyUSB0` and run `jump 80020000` at
   `bootram>`. Set a temporary root password with `passwd` in the RAM system.
   Use LAN4, the verified wired port.

2. In the RAM shell, check the NAND map and mount state:

   ```sh
   cat /proc/mtd
   cat /proc/mounts
   cat /sys/class/ubi/ubi*/mtd_num 2>&1
   ls -l /dev/ubiblock* /dev/ubi* 2>&1
   dmesg | grep -E 'en75_bmt|BBT|BMT|UBI|ubiblock|bad block' | tail -80
   ```

   This trial showed BMT at block 2047, BBT at block 1885, `tclinux` as
   `mtd3: 02200000 00020000`, `ubi` as `mtd5`, `stock_fallback` as `mtd7`,
   and a tmpfs root with no mounted UBI volume. Stop if the map differs, if
   BBT/BMT initialization fails, or if image0 is mounted.

3. Transfer the private TRX over wired SSH into RAM. A fresh RAM boot may
   generate a different Dropbear host key. Verify its fingerprint on UART
   using `dropbearkey -y -f /etc/dropbear/dropbear_ed25519_host_key`, then
   compare it with `ssh-keygen -lf` output for a temporary `ssh-keyscan` file.
   Do not delete the existing persistent-image SSH key from `known_hosts`.
   From the computer:

   ```sh
   ssh-keyscan -t ed25519 192.168.1.1 > /tmp/nokia-recovery-known-hosts
   ssh-keygen -lf /tmp/nokia-recovery-known-hosts
   ssh -T \
     -o UserKnownHostsFile=/tmp/nokia-recovery-known-hosts \
     -o StrictHostKeyChecking=yes \
     root@192.168.1.1 'cat > /tmp/nokia-image0-candidate.trx' \
     < openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx
   ```

4. In the RAM shell, check the exact staged file. For this trial the expected
   values were 35,603,142 bytes and SHA-256
   `61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb`.
   Recalculate them for any future build. Do not substitute an older file
   such as `/tmp/nokia-image0.trx`.

   ```sh
   wc -c /tmp/nokia-image0-candidate.trx
   sha256sum /tmp/nokia-image0-candidate.trx
   cat /proc/mtd | grep '"tclinux"'
   ```

5. The RAM boot auto-attached image0's `mtd5` as `ubi0` and created
   `/dev/ubiblock0_0`. With the root still on tmpfs and no image0 mounts,
   remove the block device and detach UBI. Stop on any error:

   ```sh
   ubiblock --remove /dev/ubi0_0
   ubidetach -d 0 /dev/ubi_ctrl
   ls -d /sys/class/ubi/ubi0 /dev/ubiblock0_0 2>&1
   ```

   Both paths must be absent before writing the parent `tclinux` partition.
   The owner observed `block ubiblock0_0: released` and `ubi0: mtd5 is
   detached`. No force detach or unmount was needed.

6. After all checks pass, write only image0 and read it back. The owner ran:

   ```sh
   mtd write /tmp/nokia-image0-candidate.trx tclinux
   mtd verify /tmp/nokia-image0-candidate.trx tclinux
   ```

   `mtd verify` printed matching MD5
   `9e514f89d951255fa53cfd7a44cbaaa9` for `tclinux` and the source file,
   then `Success`. Do not reboot after an error or mismatch; retain UART
   access and investigate. This procedure does not write `stock_fallback`,
   `flag`, `flagback`, RI, calibration, or other NAND partitions.

## Next boot and beta checks

Keep UART connected and reboot only after successful readback. Confirm that
the first stage selects image0, Linux mounts `/rom` and the UBI overlay, LAN4
comes up, and the boot-success helper resets the failure counter. On the
persistent image, check `/usr/sbin/mdk4`, `/usr/sbin/iwconfig`, `iwpriv`, and
the installed package list. Test AP plus monitor injection separately on both
radios; build and flash verification alone does not establish that the patch
works on the hardware. The factory MT7663 calibration is private and may need
to be restored to the overlay if the new image creates fresh `rootfs_data`.

The beta 2 release must remain marked **unbooted** until the first persistent
boot is observed. Do not publish the tested TRX: it contains stock bootram
from this unit. A public install artifact needs a per-unit bootram extraction
and assembly flow, plus redistribution review for the locally packaged
`mdk4` binary.
