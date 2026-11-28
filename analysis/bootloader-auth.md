# Nokia G-2425G-A bootloader authorization

## Artifacts

- `bootram-image1.bin` is the 267,136-byte second-stage bootloader extracted
  from `../stock-backup/mtd3-linux.bin`, LZMA stream at offset `0x1af00f9`,
  compressed length 82,630 bytes. SHA-256:
  `659edca13f9c91fbff3e771a562fb0f9705e54b9843ce2e07651a794834f68b3`.
- `extract_bootram.py` reproduces that extraction.
- `bootram-image1-analysis.elf` is a **static analysis wrapper**, not a
  bootable or flashable image. The original bootloader bytes are intact in its
  load segment. `wrap_bootram_elf.py` creates it at the bootloader's linked
  address, `0x81f00000` (entry stub `0x81f00280`).
- `derive_bootram_password.py` models the fallback password path from the
  backed-up RI field. Its corrected output was **validated live** at the
  second-stage `bootram>` prompt.
- `bootram-help.txt` records the command list shown by `help` at that prompt.
- `bootram-mtd.txt` records the bootloader's partition report and identifies
  invalid derived ranges from the inactive image.

## Observed behavior and code path

The serial log shows two boot stages. At the **second** stage's “Press any key
in 3 secs” prompt, one key enters an authorization routine. Its input has no
echo; a carriage return completes one attempt. Three failed attempts print
`login without authorization.` and reset the board. Repeated Enter therefore
causes a reset loop.

Static analysis of the extracted image with Ghidra 12.2 found:

- The boot prompt caller at `0x81f0b2c4` calls the authorization routine at
  `0x81f042e4` before entering the command shell at `0x81f04098`.
- `0x81f042e4` reads `G984Serial` from RI and `SECURITY` from extfs, then reads
  up to three hidden input lines. On success it sets a global authorization
  flag; after three failures it calls the reset routine.
- This router's serial log reports that `SECURITY` has zero data length, so
  the fallback branch in `0x81f1d5c4` appears to apply. It derives a
  12-character password from the four binary G984 serial bytes. The RI field
  descriptor specifies offset `0x2c` in two-byte units, giving byte offset
  `0x58` in this unit's backed-up `mtd12-ri.bin`.
- The fallback lowercases the serial bytes' eight hex characters, appends a
  32-byte constant after a descending-byte XOR, hashes the 40 bytes with
  SHA-256, Base64-encodes the digest, and removes ambiguous characters. It
  checks for upper case, lower case, and digit characters **within the first
  12 bytes only**. If a class is missing there, it overwrites positions 8,
  0, and 4 with a digit, upper case, and lower case character respectively.
  It compares the resulting first 12 bytes with the input.

Evidence IDs from the REA static analysis session:
`ev_26688e7d580a9c0667abcc780225cbab73c3e36376450e22910862f1f53557ec`
(authorization routine),
`ev_79c4220399c66b412929713a664cf5205dd5e3bf5cf2` (comparison),
`ev_274bfef01049558e9460511b4cb45351df24fd3f8b1aff7c98016a3d` (input),
`ev_b7c2e565918b229cf92dba88afc88fdb1064f1ff0f21de626b45f884daff5`
(boot prompt), and
`ev_cdae63eb7f7ed70604641aa4b82481bf7d9a1860fca458adf8600bec7ad75b7c`
(command shell).

## Limits

The initial candidate was entered twice at the second-stage
bootloader prompt and rejected. The initial script incorrectly checked the
whole filtered Base64 output for character classes; a digit occurs later than
the first 12 bytes, so the bootloader's three forced character replacements
apply. The corrected candidate was entered and the user reported the
`bootram>` command prompt. The unit-specific password is kept separately in
the local, ignored `../bootpasswd.txt`. Three failed attempts reset the board.

## Command inspection

At `bootram>`, `imginfo` prints `os1:` and `os2:` strings from image header
fields. The first was readable (`3FE49362JJIJ50`); the second contained
unreadable bytes. `ImageInfo` returned no visible output in the user's test.
This output alone does not establish image validity.

The `mtd` command handler at `0x81f22b80` only iterates the bootloader's
partition table and prints each partition's start, end, and name. Calling
`mtd` with no arguments is therefore a read-only way to inspect the actual
flash layout. The `xmdm` handler at `0x81f00970` parses a RAM address and
length as hexadecimal arguments and calls the XMODEM receiver; it does not
write flash itself. The `go` handler at `0x81f021a8` invokes the stock boot
routine; its behavior has not yet been characterized for RAM images.
