"""Wrap the extracted first-stage bootbase as an ELF for static analysis.

The stub at raw offset 0x280 loads 0x83fb0290 and jumps there. This wrapper
does not alter the bootloader or make a bootable image.
"""

from pathlib import Path
import struct

here = Path(__file__).resolve().parent
raw = (here / "bootbase-stage1.bin").read_bytes()
load = 0x83FB0000
entry = load + 0x280
assert raw[0x280:0x28c] == bytes.fromhex("fb831a3c90025a2708004003")
offset = 0x100
ident = b"\x7fELF" + bytes([1, 1, 1, 0]) + bytes(8)
header = struct.pack("<16sHHIIIIIHHHHHH", ident, 2, 8, 1, entry,
                     52, 0, 0, 52, 32, 1, 0, 0, 0)
segment = struct.pack("<IIIIIIII", 1, offset, load, load,
                      len(raw), len(raw), 5, 0x100)
path = here / "bootbase-stage1-analysis.elf"
path.write_bytes(header + segment + bytes(offset - len(header) - len(segment)) + raw)
print(f"{path}: entry={entry:#x}, raw size={len(raw)}")
