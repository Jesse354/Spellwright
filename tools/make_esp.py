#!/usr/bin/env python3
"""Builds Spellwright.esp: an ESL-flagged plugin holding the spell slot pool.

Each slot is an empty placeholder spell with a fixed FormID. The SKSE plugin
rewrites a slot's name, cost and effects at runtime from the saved recipe, so
the FormIDs never change between loads.

Usage: python3 make_esp.py [output path]
"""
import struct
import sys

SLOT_COUNT = 128
FIRST_FORMID = 0x800          # lowest ID an ESL-flagged plugin may use
NEXT_OBJECT_ID = 0x880        # new records made in the Creation Kit start here
ESL_FLAG = 0x200
MASTER = b"Skyrim.esm"
EITHER_HAND = 0x00013F44      # Skyrim.esm: "EitherHand" equip type


def sub(tag: bytes, data: bytes) -> bytes:
    return tag + struct.pack("<H", len(data)) + data


def zstr(text: str) -> bytes:
    return text.encode("cp1252") + b"\x00"


def record(rtype: bytes, form_id: int, flags: int, body: bytes) -> bytes:
    # type, data size, flags, formID, version-control info, form version, vc info 2
    return rtype + struct.pack("<IIIIHH", len(body), flags, form_id, 0, 44, 0) + body


def group(label: bytes, contents: bytes) -> bytes:
    # GRUP, size (includes this 24-byte header), label, group type 0 (top),
    # timestamp, unknown, version, unknown
    return b"GRUP" + struct.pack("<I4sIHHHH", len(contents) + 24, label, 0, 0, 0, 0, 0) + contents


def slot_record(index: int) -> bytes:
    # The file has one master (Skyrim.esm, index 0), so this plugin's own
    # records carry load-order index 1 in the top byte of the FormID.
    form_id = (1 << 24) | (FIRST_FORMID + index)
    body = b"".join([
        sub(b"EDID", zstr(f"SPW_Slot{index + 1:03d}")),
        sub(b"OBND", struct.pack("<6h", 0, 0, 0, 0, 0, 0)),
        sub(b"FULL", zstr(f"Spellwright Slot {index + 1:03d}")),
        sub(b"ETYP", struct.pack("<I", EITHER_HAND)),
        sub(b"DESC", zstr("")),
        # base cost, flags (1 = manual cost), type 0 (spell), charge time,
        # cast type 1 (fire and forget), delivery 0 (self), cast duration,
        # range, half-cost perk (none)
        sub(b"SPIT", struct.pack("<IIIfIIffI", 0, 1, 0, 0.0, 1, 0, 0.0, 0.0, 0)),
    ])
    return record(b"SPEL", form_id, 0, body)


def build() -> bytes:
    spells = b"".join(slot_record(i) for i in range(SLOT_COUNT))
    spel_group = group(b"SPEL", spells)

    record_count = SLOT_COUNT + 1   # the records plus the one group
    tes4_body = b"".join([
        sub(b"HEDR", struct.pack("<fII", 1.7, record_count, NEXT_OBJECT_ID)),
        sub(b"CNAM", zstr("Spellwright")),
        sub(b"SNAM", zstr("Spell slot pool for Spellwright. Do not edit the slot records.")),
        sub(b"MAST", MASTER + b"\x00"),
        sub(b"DATA", struct.pack("<Q", 0)),
    ])
    tes4 = record(b"TES4", 0, ESL_FLAG, tes4_body)
    return tes4 + spel_group


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "Spellwright.esp"
    data = build()
    with open(out, "wb") as f:
        f.write(data)
    print(f"Wrote {out}: {len(data)} bytes, {SLOT_COUNT} slots "
          f"(FormIDs 0x{FIRST_FORMID:03X} to 0x{FIRST_FORMID + SLOT_COUNT - 1:03X}).")
