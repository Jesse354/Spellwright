#!/usr/bin/env python3
"""Replaces the DESC (book text) of one BOOK record and fixes the record and group sizes.

Usage: python3 set_book_text.py in.esp out.esp 0x01000DE3 text.txt
"""
import struct
import sys

sys.path.insert(0, __file__.rsplit("/", 1)[0] if "/" in __file__ else ".")
from strip_records import parse, emit  # noqa: E402


def patch(node, fid, text):
    if node[0] == "rec":
        if node[2] != fid:
            return node
        raw = node[1]
        head, body = bytearray(raw[:24]), raw[24:]
        out, pos, found = b"", 0, False
        while pos < len(body):
            tag = body[pos:pos + 4]
            (n,) = struct.unpack_from("<H", body, pos + 4)
            data = body[pos + 6:pos + 6 + n]
            if tag == b"DESC":
                data, found = text.encode("cp1252") + b"\x00", True
            out += tag + struct.pack("<H", len(data)) + data
            pos += 6 + n
        if not found:
            sys.exit("record has no DESC subrecord")
        struct.pack_into("<I", head, 4, len(out))
        return ("rec", bytes(head) + out, fid)
    return ("grp", node[1], [patch(c, fid, text) for c in node[2]])


def main():
    src, dst, fid, text_path = sys.argv[1], sys.argv[2], int(sys.argv[3], 16), sys.argv[4]
    text = open(text_path, encoding="cp1252").read().strip()
    data = open(src, "rb").read()
    tes4_size = struct.unpack_from("<I", data, 4)[0]
    nodes = parse(data, 24 + tes4_size, len(data))
    nodes = [patch(n, fid, text) for n in nodes]
    open(dst, "wb").write(data[:24 + tes4_size] + emit(nodes))
    print(f"Wrote {dst}: book text replaced ({len(text)} characters).")


if __name__ == "__main__":
    main()
