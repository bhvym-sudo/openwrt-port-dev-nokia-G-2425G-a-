# Nokia G-2425G-A: upstream submission and release handoff

Last reviewed: 2026-12-07. Read this file, `README.md`, `PROGRESS.md`, and
`analysis/flash-layout.md` at the start of a new chat. This file is a durable
handoff, not a claim that the firmware is ready to publish. Recheck upstream
contribution rules before submitting because they can change.

## Goal and recognition

The owner wants to finish and document this port, discuss it on the OpenWrt
forum, and submit the source changes for official OpenWrt device support.
There is no OpenWrt contributor certificate or approval certificate identified
in the project guidance reviewed below. `Signed-off-by` is a Developer's
Certificate of Origin statement by the contributor, not an award. Public
recognition can come from the author credit on an accepted commit and the
public review trail; inclusion in official builds or release notes depends on
the project and release timing. OpenWrt's project rules say frequent
contributors may separately be approved for project membership; one device
submission does not confer membership.

The forum is useful for feedback and for a clearly labeled experimental
community build. It does not approve a firmware image. Official support is
proposed through a reviewed source patch series or GitHub pull request to the
OpenWrt source tree. Maintainers decide whether to merge it. Do not call a
self-built binary an official OpenWrt image.

## Where the work stands

- Device: Nokia G-2425G-A, EcoNet EN7528, 256 MiB RAM, 256 MiB Micron SPI
  NAND, MT7603 2.4 GHz and MT7663 5 GHz PCIe radios. GPON and stock optical
  services use proprietary components and are outside the verified OpenWrt
  feature set.
- The normal read-only initramfs has booted from RAM. Serial console, wired
  lan4/DHCP/SSH, both Wi-Fi APs, factory MAC extraction, and USB storage have
  some live test evidence. See `README.md` for exact scope and gaps.
- The persistent flash candidate passed offline header, CRC, DTB, and layout
  checks. An earlier version was written and verified in image0 on 2026-12-05
  and booted twice from NAND. Stock image1 remains intact. The corrected
  boot-success helper is in source and the prior overlay. The beta 2 TRX
  containing the fix was written and verified on 2026-12-07, then booted with
  `/rom` and `/overlay` mounted. The owner restored the private 5 GHz
  calibration to the new overlay and confirmed 20 dBm on channel 36 after
  reboot. A private-package build fix has been prepared but not yet built or
  flashed. See [FLASHING-BETA2.md](FLASHING-BETA2.md).
- A 2026-12-07 flash rebuild adds a quilt-generated mac80211 monitor-injection
  adaptation plus `mdk4` and `wireless-tools` to the feature profiles. The
  source already had the sole-chanctx fallback; the local patch adds the
  same-channel VIF for 5 GHz regulatory validation. The rebuild and rootfs
  checks passed offline; the TRX was written and verified on the router, but
  first boot and package checks passed; injection tests remain pending. The minimal wired recovery
  image was rebuilt separately and RAM-booted. See the latest `PROGRESS.md`
  entry for sizes and hashes.
- A full read of `stock_fallback` (`/dev/mtd7` in the corrected RAM boot)
  matched the saved image1 backup SHA-256
  `b8ed3639fc0296ded26f740307c5629087e9b3860215e0cc163245d735c1e4f8`.
  Automatic stock-to-stock fallback was then observed; manual switching and
  recovery from a damaged slot remain untested.
- Read-only SSH reconnaissance found both current flag copies equal at
  `(commit=0, next_active=0, image0_valid=1, image1_valid=0,
  boot_fail_num=8)`. The stock bootloader increments this counter even when
  OpenWrt RAM boots. The next uninterrupted boot selected verified stock
  image1, reset the counter, and reached stock Linux. Keep raw flag backups
  private and consult `analysis/slot-recovery-plan.md` before any manual
  slot-switch command.
- Previous flash-profile RAM boot found BMT but rejected the factory BBT.
  A read-only NAND reserve backup showed a 250-entry BBT. The flash DTS now
  contains `econet,bbt-table-size = <250>`. The corrected initramfs was
  RAM-booted on 2026-12-05 and reported BMT at block 2047, BBT at block
  1885, and `BBT & BMT found`; the prior initialization failure is resolved.
  This does not establish safe NAND writes or a bootable flash image.
- Current minimal RAM recovery image SHA-256:
  `e8a3b0f958ea4aa5a017db60e11cdb023c2254d43d7b9365b2dc1d857079fe0c`.
  Current private beta 2 TRX SHA-256:
  `61593760faeab9b4433d06adf894eb469c37135a97ba7e9106bdff46796343cb`.
  Recalculate hashes if files change.
- `openwrt/` is a separate Git checkout ignored by the parent repository.
  The parent `patches/` directory exports project changes; patch 0007 adds
  the BBT-size setting and patch 0008 fixes the boot-success helper. Verify the patch series against the current checkout
  before proposing upstream work. Existing local commits are development
  history, not yet a review-ready upstream series.

## Latest hardware gate

The corrected RAM boot supplied these read-only checks:

```sh
dmesg | grep -E 'en75_bmt|BBT|BMT'
cat /proc/mtd
cat /proc/mounts | grep ' /rom '
```

The BBT/BMT messages were observed, `/proc/mtd` showed the expected partitions,
and no `/rom` mount was present. The delayed boot-counter helper printed
`skipping boot counter reset: persistent UBI root not mounted` on UART, so
its RAM-boot no-write branch ran. Verify partition read integrity before
designing a flash trial. The flash
profile exposes writable image0/flag partitions;
do not issue erase, `mtd write`, `nandwrite`, `ubiformat`, or `sysupgrade`
commands during this diagnostic boot.

The sender/console logs under `analysis/` are private. A file named
`analysis/bbt-transfer-2026-12-05.lo` appeared during transfer; inspect the
actual file name before relying on it as a complete log.

## Evidence inventory for a future submission

| Evidence | Current state | Needed before claiming support |
| --- | --- | --- |
| Hardware specification | `analysis/hardware-summary.md`, stock inventory, boot logs; SoC/RAM/NAND/radios known | Confirm Ethernet port speeds/switch, LED/button count and mapping, UART header pinout, power rating from board/label |
| Boot and storage map | `analysis/flash-layout.md`, stock partition backups, bootloader notes, private reserve dump; corrected BBT/BMT RAM boot and full fallback readback passed | Validate image0 reads and bad-block mapping without changing stock data |
| Install and recovery | RAM XMODEM boot tested; stock image1 retained; flash format checked offline | Repeatable install path on hardware, first persistent boot, explicit fallback and revert-to-stock procedure, recovery after failed boot |
| Runtime functions | LAN4/DHCP/SSH, 2.4/5 GHz AP, USB have partial tests | Test all LAN ports, sustained wired/Wi-Fi traffic, reboot persistence, buttons/LEDs, correct radio calibration, power and MAC identity after reboot |
| Upgrade | No Nokia-specific sysupgrade path | Implement and test safe upgrade preserving bootram, fallback, calibration, and device-specific data |
| Build and review | Local build and standalone patches 0001–0007 | Clean build against current OpenWrt main, focused signed-off commits, relevant static/style checks, no private files in diff |
| Public documentation | README, PROGRESS, flash notes | Concise board commit message, install/recovery instructions, feature limits, public test log with secrets removed |

The current private image builder reads `stock-backup/mtd3-linux.bin` to copy
the owner's stock second-stage bootram. That backup and the resulting TRX
cannot be placed in a public patch, public release, or forum attachment as-is.
Resolve whether an upstream-acceptable, reproducible install method can
extract bootram from each user's own stock firmware, or another lawful and
maintainable design. Likewise, the private MT7663 calibration blob embedded
in a RAM test image is unit-specific. Public support needs a method to read
each unit's calibration from its own flash or an installation step that does
not distribute private calibration data. Confirm licensing and redistribution
rights for all included firmware and assets. The proprietary GPON stack does
not become supported simply because Linux boots.

## OpenWrt contribution path

1. Finish hardware validation and recovery first. Keep measured results,
   image hashes, device version, commands, and exact failures in `PROGRESS.md`.
2. Inspect current OpenWrt main and nearby EN7528 device submissions. Rebase
   the board work, split it into logical commits, and remove experiment-only
   hacks, device-specific blobs, redundant code, and private paths. Document
   any dependencies on other target or driver changes. Refresh quilt-managed
   kernel/package patches using OpenWrt's refresh targets.
3. Prepare a new-device commit message with the sections currently checked
   by OpenWrt's repository review rules: **hardware specification**, **fully
   described flash and revert instructions**, and **MAC address layout for
   each interface**. Include actual UART header/pinout/baud and power rating
   once verified. Use masked example MACs, not this unit's addresses.
4. Run a clean build and applicable style/patch checks. Keep a test summary
   that tells reviewers exactly what passed, what failed, what was not tested,
   and whether GPON works (currently not supported). Ensure the patch applies
   to current main and can be built without the owner's local backup.
5. Create signed-off commits with the contributor's real identity (`git
   commit --signoff` after setting name/email). Ask for review through a
   GitHub PR or the OpenWrt development patch mailing list. Do not publish
   anything externally without the owner's instruction. Respond to review
   and retest changed images. Forum discussion can happen earlier as an
   explicitly experimental report, with private details removed.
6. Once merged, verify the device appears in the official build manifests
   and eventually the supported-device documentation. A merge is the
   meaningful project acceptance point; a forum thread or successful local
   build is not.

## Logging rule for the next assistant

Keep `PROGRESS.md` chronological. Record small and large changes and all
meaningful errors: date, exact command/image hash, observed output, diagnosis,
fix, and retest status. Update `README.md`'s current status and this handoff
when a gate changes. Keep raw logs and stock backups private; publish only
redacted, relevant excerpts. Never turn a pending or offline-only check into
a claimed hardware pass.

## Official sources checked on 2026-12-05

- [OpenWrt: Working with GitHub](https://openwrt.org/docs/guide-developer/working-with-github-pr) — fork, branch, PR, signed-off commits.
- [OpenWrt: How do I send PRs?](https://openwrt.org/faq/how_do_i_send_prs_pull_requests) — patch mailing list and quality/format expectations.
- [OpenWrt repository review rules](https://github.com/openwrt/openwrt/blob/main/.github/llm-review-rules.md) — current new-device commit-message sections and patch refresh guidance.
- [OpenWrt: Working with patches](https://openwrt.org/docs/guide-developer/toolchain/use-patches-with-buildsystem) — quilt patch format and refresh workflow.
- [OpenWrt: How can I contribute?](https://openwrt.org/faq/how_can_i_help_or_contribute) — development, testing, and forum feedback.
- [OpenWrt Project Rules](https://openwrt.org/rules) — membership is separate from a contribution.
- [OpenWrt: Supported devices](https://openwrt.org/supported_devices) — general hardware support guidance.
