"""Wrap the extracted EN7528 bootram image in an ELF for static analysis.

This does not alter the bootloader bytes or produce a flashable image.
The load address comes from the bootloader entry stub's jump to 0x81f00290.
"""

from pathlib import Path
import struct


HERE = Path(__file__).resolve().parent
raw = (HERE / "bootram-image1.bin").read_bytes()
load_address = 0x81F00000
entry_offset = next(i for i, value in enumerate(raw) if value)
segment_offset = 0x100

ident = b"\x7fELF" + bytes([1, 1, 1, 0]) + bytes(8)
header = struct.pack(
    "<16sHHIIIIIHHHHHH",
    ident,
    2,  # ET_EXEC
    8,  # EM_MIPS
    1,
    load_address + entry_offset,
    52,  # program header offset
    0,  # section header offset
    0,  # flags unknown
    52,
    32,
    1,
    0,
    0,
    0,
)
segment = struct.pack(
    "<IIIIIIII",
    1,  # PT_LOAD
    segment_offset,
    load_address,
    load_address,
    len(raw),
    len(raw),
    5,  # read and execute
    0x100,
)
out = HERE / "bootram-image1-analysis.elf"
out.write_bytes(header + segment + bytes(segment_offset - len(header) - len(segment)) + raw)
print(f"{out}: entry=0x{load_address + entry_offset:08x}, raw size={len(raw)}")
