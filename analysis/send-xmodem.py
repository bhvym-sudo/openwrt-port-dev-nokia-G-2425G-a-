#!/usr/bin/env python3
"""Send an image to bootram RAM via its XMODEM-CRC receiver.

Close picocom first. This opens the serial port directly and, by default,
starts `xmdm` at the given RAM address. It never issues a flash command.
"""

import argparse
import os
import select
import sys
import termios
import time
from pathlib import Path

SOH, STX, EOT, ACK, NAK, CAN = 1, 2, 4, 6, 21, 24
BLOCK_SIZE = 1024


def crc16(data: bytes) -> int:
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ (0x1021 if crc & 0x8000 else 0)) & 0xFFFF
    return crc


def read_byte(fd: int, timeout: float) -> int | None:
    ready, _, _ = select.select([fd], [], [], timeout)
    if not ready:
        return None
    data = os.read(fd, 1)
    return data[0] if data else None


def write_all(fd: int, data: bytes) -> None:
    while data:
        _, ready, _ = select.select([], [fd], [], 10)
        if not ready:
            raise TimeoutError("serial write timed out")
        data = data[os.write(fd, data):]


def configure_serial(fd: int) -> None:
    settings = termios.tcgetattr(fd)
    settings[0] = 0  # input flags, including XON/XOFF
    settings[1] = 0  # output flags
    settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    settings[3] = 0  # local flags
    settings[4] = termios.B115200  # input speed
    settings[5] = termios.B115200  # output speed
    settings[6][termios.VMIN] = 0
    settings[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, settings)


def wait_for_crc_request(fd: int, timeout: float) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        byte = read_byte(fd, min(1.0, deadline - time.monotonic()))
        if byte == ord("C"):
            return
        if byte == CAN:
            raise RuntimeError("receiver cancelled transfer")
    raise TimeoutError("no XMODEM CRC request ('C') from bootram")


def send_blocks(fd: int, image: bytes) -> None:
    total = (len(image) + BLOCK_SIZE - 1) // BLOCK_SIZE
    for index in range(total):
        block = image[index * BLOCK_SIZE:(index + 1) * BLOCK_SIZE]
        block = block.ljust(BLOCK_SIZE, b"\x1a")
        sequence = (index + 1) & 0xFF
        frame = bytes((STX, sequence, sequence ^ 0xFF)) + block + crc16(block).to_bytes(2, "big")
        for attempt in range(10):
            write_all(fd, frame)
            reply = read_byte(fd, 15)
            if reply == ACK:
                break
            if reply == CAN:
                raise RuntimeError("receiver cancelled transfer")
            if reply not in (None, NAK, ord("C")):
                raise RuntimeError(f"unexpected receiver byte 0x{reply:02x}")
        else:
            raise TimeoutError(f"block {index + 1} not acknowledged")
        if (index + 1) % 64 == 0 or index + 1 == total:
            print(f"sent {index + 1}/{total} blocks", file=sys.stderr)
    for _ in range(10):
        write_all(fd, bytes((EOT,)))
        reply = read_byte(fd, 15)
        if reply == ACK:
            return
        if reply == CAN:
            raise RuntimeError("receiver cancelled transfer")
    raise TimeoutError("EOT not acknowledged")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("address", help="RAM address, e.g. 0x80020000")
    parser.add_argument("--port", default="/dev/ttyUSB0")
    parser.add_argument("--wait", type=float, default=20.0,
                        help="seconds to wait for bootram's CRC request")
    parser.add_argument("--no-start", action="store_true",
                        help="wait for an already started xmdm command")
    args = parser.parse_args()
    address = int(args.address, 0)
    if address < 0x80000000 or address >= 0x90000000:
        parser.error("address must be a MIPS KSEG0 RAM address")
    image = args.image.read_bytes()
    if not image:
        parser.error("image is empty")
    fd = os.open(args.port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        configure_serial(fd)
        termios.tcflush(fd, termios.TCIFLUSH)
        if not args.no_start:
            command = f"xmdm {address:08x} {len(image):x}\r".encode()
            write_all(fd, command)
        wait_for_crc_request(fd, args.wait)
        send_blocks(fd, image)
        print("transfer acknowledged; inspect bootram output before jumping", file=sys.stderr)
    finally:
        os.close(fd)


if __name__ == "__main__":
    main()
