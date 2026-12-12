#!/usr/bin/env python3
"""Removes records by FormID from a plugin, then fixes group sizes and the HEDR count.

Usage: python3 strip_records.py in.esp out.esp 0x000D50FE 0x01000DE2 ...

Empty groups left behind are dropped too. Use it to remove accidental overrides of
vanilla records that the Creation Kit wrote into the file.
"""
import struct
import sys


def parse(data, pos, end):
    """Returns a list of nodes: ('rec', bytes, formid) or ('grp', header_fields, children)."""
    nodes = []
    while pos < end:
        kind = data[pos:pos + 4]
        if kind == b"GRUP":
            size, label, gtype, stamp, unk1, ver, unk2 = struct.unpack_from("<I4sIHHHH", data, pos + 4)
            children = parse(data, pos + 24, pos + size)
            nodes.append(("grp", (label, gtype, stamp, unk1, ver, unk2), children))
            pos += size
        else:
            size, _flags, fid = struct.unpack_from("<III", data, pos + 4)
            nodes.append(("rec", data[pos:pos + 24 + size], fid))
            pos += 24 + size
    return nodes


def prune(nodes, drop):
    out = []
    for node in nodes:
        if node[0] == "rec":
            if node[2] not in drop:
                out.append(node)
        else:
            kids = prune(node[2], drop)
            if kids:
                out.append(("grp", node[1], kids))
    return out


def count(nodes):
    return sum(1 if n[0] == "rec" else 1 + count(n[2]) for n in nodes)


def emit(nodes):
    out = b""
    for node in nodes:
        if node[0] == "rec":
            out += node[1]
        else:
            body = emit(node[2])
            label, gtype, stamp, unk1, ver, unk2 = node[1]
            out += b"GRUP" + struct.pack("<I4sIHHHH", len(body) + 24, label, gtype, stamp, unk1, ver, unk2) + body
    return out


def main():
    src, dst = sys.argv[1], sys.argv[2]
    drop = {int(x, 16) for x in sys.argv[3:]}
    data = open(src, "rb").read()
    tes4_size = struct.unpack_from("<I", data, 4)[0]
    tes4 = bytearray(data[:24 + tes4_size])
    nodes = prune(parse(data, 24 + tes4_size, len(data)), drop)
    # Fix HEDR record count (records + groups, not counting TES4).
    p = 24
    while p < len(tes4):
        tag = bytes(tes4[p:p + 4])
        (n,) = struct.unpack_from("<H", tes4, p + 4)
        if tag == b"HEDR":
            ver, _old, next_id = struct.unpack_from("<fII", tes4, p + 6)
            struct.pack_into("<fII", tes4, p + 6, ver, count(nodes), next_id)
        p += 6 + n
    open(dst, "wb").write(bytes(tes4) + emit(nodes))
    print(f"Wrote {dst}; removed {sorted(hex(x) for x in drop)}; HEDR count now {count(nodes)}.")


if __name__ == "__main__":
    main()
