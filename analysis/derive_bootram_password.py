"""Derive the stock bootram fallback password from backed-up RI data.

Based on static analysis of bootram-image1.bin (load address 0x81f00000).
The corrected result was validated at the live second-stage bootloader prompt.
No data is sent to the router and no firmware is modified.
"""

import base64
import hashlib
import struct
from pathlib import Path


HERE = Path(__file__).resolve().parent
RI = HERE.parent / "stock-backup" / "mtd12-ri.bin"

# RI stores the 4 binary bytes of G984Serial at offset 0x58 in this firmware.
serial_bytes = RI.read_bytes()[0x58:0x5C]
if len(serial_bytes) != 4:
    raise ValueError("G984Serial is missing from the RI backup")
serial_hex = serial_bytes.hex().encode("ascii")

# The bootram initializes these 8 little-endian words, then XORs their
# 32 bytes with 0x20, 0x1f, ... 0x01 respectively.
words = (
    0xD506D116, 0x2ACF48FE, 0x0CA25E72, 0xE4170A26,
    0xAACB873A, 0x5248C767, 0xD18A1BB0, 0x790F35D6,
)
key = bytearray(struct.pack("<8I", *words))
for index in range(32):
    key[index] ^= 32 - index

digest = hashlib.sha256(serial_hex + key).digest()
encoded = base64.b64encode(digest).decode("ascii")
filtered = "".join(c for c in encoded if c not in "oO01lI+/=")

# The firmware examines at most the first 12 bytes for character classes.
# A digit later in the Base64 output does not count here.
prefix = filtered[:12]
if not (any(c.isdigit() for c in prefix)
        and any(c.isupper() for c in prefix)
        and any(c.islower() for c in prefix)):
    chars = list(filtered)
    chars[8] = "23456789"[(8 * 8 * 8) & 7]
    chars[0] = "ABCDEFGHJKLMNPQRSTUVWXYZ"[8 % 24]
    chars[4] = "abcdefghijkmnpqrstuvwxyz"[(8 * 8) % 24]
    filtered = "".join(chars)

if len(filtered) < 12:
    filtered += "sjQ51klIdOga3poSzDpIar8epo9U1o2s"[:12 - len(filtered)]

print(filtered[:12])
