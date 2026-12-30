"""Explicit initial save record; exact membership unchanged."""

import struct
from .resume_setup_candidate import encode_setup as original


def encode_setup(*, target=1, **kwargs):
    if type(target) is not int or not 0 <= target < 100:
        raise ValueError("Invalid initial save record index")
    payload = bytearray(original(target=1, **kwargs))
    struct.pack_into("<I", payload, 116, target)
    return bytes(payload)
