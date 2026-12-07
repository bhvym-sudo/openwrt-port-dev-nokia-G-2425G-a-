# Beta 2 GitHub release draft

The 2026-12-07 image0 write completed its first persistent boot and package
checks. AP plus monitor injection and restored 5 GHz calibration remain to be
tested before presenting this as a feature-tested release. The
current TRX is a **private, device-specific build**: its final eraseblock
contains the owner's stock second-stage bootram. The local `mdk4` package
also contains a copied MIPS binary whose redistribution/source provenance
needs review. A public GitHub release should not attach the current TRX,
the private EEPROM, stock backups, bootloader credentials, or private logs.

## Suggested title and tag after boot validation

- Title: `Nokia G-2425G-A OpenWrt Beta 2 — experimental image0 build`
- Tag: `nokia-g2425ga-beta2`
- Mark as a **pre-release**.

## Suggested description

> Experimental OpenWrt port for the Nokia G-2425G-A (EcoNet EN7528), based on
> OpenWrt SNAPSHOT with Linux 6.18.64. Beta 2 adds a local mac80211 patch for
> monitor injection while an AP VIF is active and includes `mdk4` and
> `wireless-tools` in the persistent flash profile. The wired-only RAM
> recovery image remains minimal.
>
> The owner booted the RAM recovery image, flashed image0 (`tclinux`) after
> removing the unused UBI block device and detaching UBI, and verified the
> written TRX with `mtd verify`. The first NAND boot mounted `/rom` and the
> UBIFS overlay; `mdk4`, `iwconfig`, and `iwpriv` were present. The new overlay
> initially lacked the owner's private MT7663 calibration. It was restored to
> the running overlay and loaded after reboot, with 20 dBm reported on channel
> 36. A future private build packages this calibration in SquashFS; that build
> has not been flashed. AP plus monitor injection behavior has not yet been
> tested on the router.
>
> This is a community development build, not official OpenWrt support. GPON
> and the stock optical services are unsupported. The existing stock image1
> recovery slot was not intentionally changed by this update.
>
> No public flashable TRX is attached. The tested image contains a stock
> bootloader component copied from one owner's device. Public installation
> needs a per-unit bootram extraction/assembly method and a redistribution
> review for the local `mdk4` binary. See `FLASHING-BETA2.md` for the
> owner-run recovery procedure and verified checksums.

## Assets

- **Public release:** no firmware binary from the present build. GitHub's
  automatic source archives are not a substitute for the separate OpenWrt
  checkout and do not produce a directly flashable image. The parent repo
  records a Git link to that checkout; ensure the corresponding source commit
  is publicly available before tagging a public source release.
- **Private owner-only transfer:** the tested file is
  `openwrt/bin/targets/econet/en7528/openwrt-econet-en7528-nokia_g2425ga_flash-squashfs-tclinux.trx`,
  SHA-256
  `61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb`.
  Store or transfer it privately for this unit only. The minimal recovery
  initramfs is a separate RAM boot tool and is not a replacement for the TRX.
