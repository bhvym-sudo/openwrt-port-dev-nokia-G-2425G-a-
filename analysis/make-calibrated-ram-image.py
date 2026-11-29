#!/usr/bin/env python3
"""Make a device-local RAM test image with the backed-up MT7663 EEPROM.

This embeds unique factory data in the DTB appended to the existing initramfs.
Keep the resulting image private; do not publish it as a firmware release.
"""

import argparse
import struct
from pathlib import Path

U32 = struct.Struct(">I")
HEADER = struct.Struct(">10I")
BEGIN_NODE, END_NODE, PROP, NOP, END = 1, 2, 3, 4, 9
MAGIC = 0xD00DFEED
TARGET = "/pcie@1fb83000/pcie@1,0"
WIFI_TARGET = TARGET + "/wifi@0,0"


def align4(value):
    return (value + 3) & ~3


def word(value):
    return U32.pack(value)


def padded(data):
    return data + b"\0" * (align4(len(data)) - len(data))


def property_blob(name_offset, data):
    return word(PROP) + word(len(data)) + word(name_offset) + padded(data)


def find_node_end(blob, struct_off, struct_size, target):
    section = blob[struct_off : struct_off + struct_size]
    offset = 0
    stack = []
    found = None
    while offset < len(section):
        token_at = offset
        token = U32.unpack_from(section, offset)[0]
        offset += 4
        if token == BEGIN_NODE:
            end = section.index(b"\0", offset)
            name = section[offset:end].decode("ascii")
            stack.append(name)
            offset = align4(end + 1)
        elif token == END_NODE:
            path = "/" + "/".join(part for part in stack if part)
            if path == target:
                if found is not None:
                    raise ValueError(f"duplicate {target} node in DTB")
                found = token_at
            stack.pop()
        elif token == PROP:
            length = U32.unpack_from(section, offset)[0]
            offset = align4(offset + 8 + length)
        elif token == NOP:
            continue
        elif token == END:
            break
        else:
            raise ValueError(f"invalid DTB token {token} at {token_at:#x}")
    return found


def build_image(image, eeprom):
    if len(eeprom) != 1536 or eeprom[:2] != b"\x63\x76":
        raise ValueError("expected a 1536-byte MT7663 EEPROM with 63 76 header")
    if eeprom[0x245] == 0 or eeprom[0x2B5] == 0:
        raise ValueError("5 GHz calibration power fields are empty")

    dtb_at = image.rfind(word(MAGIC))
    if dtb_at < 0:
        raise ValueError("appended DTB not found")
    dtb = image[dtb_at:]
    fields = list(HEADER.unpack_from(dtb))
    magic, total, struct_off, strings_off, _, _, _, _, strings_size, struct_size = fields
    if magic != MAGIC or total != len(dtb):
        raise ValueError("DTB must be at the end of the RAM image")
    if strings_off + strings_size > len(dtb) or struct_off + struct_size > len(dtb):
        raise ValueError("invalid DTB section sizes")

    slot_end = find_node_end(dtb, struct_off, struct_size, TARGET)
    if slot_end is None:
        raise ValueError(f"PCIe slot {TARGET} not found in DTB")
    wifi_end = find_node_end(dtb, struct_off, struct_size, WIFI_TARGET)
    if wifi_end is None:
        insert_at = struct_off + slot_end
        strings = b"compatible\0reg\0mediatek,eeprom-data\0"
        compatible_at = strings_size
        reg_at = compatible_at + len(b"compatible\0")
        eeprom_at = reg_at + len(b"reg\0")
        node = (
            word(BEGIN_NODE)
            + padded(b"wifi@0,0\0")
            + property_blob(compatible_at, b"mediatek,mt76\0")
            + property_blob(reg_at, struct.pack(">5I", 0, 0, 0, 0, 0))
            + property_blob(eeprom_at, eeprom)
            + word(END_NODE)
        )
    else:
        insert_at = struct_off + wifi_end
        strings = b"mediatek,eeprom-data\0"
        node = property_blob(strings_size, eeprom)
    new_dtb = bytearray(dtb[:insert_at] + node + dtb[insert_at:])
    strings_at = strings_off + len(node)
    new_dtb[strings_at + strings_size : strings_at + strings_size] = strings
    fields[1] = len(new_dtb)
    fields[3] = strings_at
    fields[8] = strings_size + len(strings)
    fields[9] = struct_size + len(node)
    HEADER.pack_into(new_dtb, 0, *fields)
    return image[:dtb_at] + new_dtb


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stock_eeprom", type=Path)
    parser.add_argument("stock_ram_image", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.output.resolve() == args.stock_ram_image.resolve():
        parser.error("output must be a new file")
    result = build_image(args.stock_ram_image.read_bytes(), args.stock_eeprom.read_bytes())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(result)
    print(f"Wrote private RAM test image: {args.output} ({len(result)} bytes)")
    print("Contains device-unique EEPROM data; do not publish this image.")


if __name__ == "__main__":
    main()
