"""Tiny, reproducible JPEGs without external image tools."""

import base64
import struct

JPEG = base64.b64decode(
    "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAMCAgICAgMCAgIDAwMDBAYEBAQEBAgGBgUGCQgK"
    "CgkICQkKDA8MCgsOCwkJDRENDg8QEBEQCgwSExIQEw8QEBD/wAALCAABAAEBAREA/8QAFAAB"
    "AAAAAAAAAAAAAAAAAAAAA//EABQQAQAAAAAAAAAAAAAAAAAAAAD/2gAIAQEAAD8AJ//Z"
)


def dated_photo(date="2024:02:29 12:34:56"):
    # One little-endian TIFF IFD with a single ASCII Exif.Image.DateTime tag.
    value = date.encode("ascii") + b"\0"
    entry = struct.pack("<HHHIII", 1, 0x132, 2, len(value), 26, 0)
    exif = b"Exif\0\0II*\0\x08\0\0\0" + entry + value
    return JPEG[:2] + b"\xff\xe1" + struct.pack(">H", len(exif) + 2) + exif + JPEG[2:]
