"""Extract the active image1 bootram from the stock MTD backup."""

import lzma
from pathlib import Path


HERE = Path(__file__).resolve().parent
source = HERE.parent / "stock-backup" / "mtd3-linux.bin"
offset = 0x1AF00F9
compressed_size = 82630

with source.open("rb") as handle:
    handle.seek(offset)
    compressed = handle.read(compressed_size)

bootram = lzma.decompress(compressed, format=lzma.FORMAT_ALONE)
target = HERE / "bootram-image1.bin"
target.write_bytes(bootram)
print(f"{target}: {len(bootram)} bytes")
