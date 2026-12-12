#!/usr/bin/env python3
"""Re-reads a Spellwright.esp and checks its structure."""
import struct
import sys

def fail(msg):
    print("FAIL:", msg)
    sys.exit(1)

def subrecords(body):
    pos, out = 0, []
    while pos < len(body):
        tag = body[pos:pos + 4]
        (size,) = struct.unpack_from("<H", body, pos + 4)
        out.append((tag, body[pos + 6:pos + 6 + size]))
        pos += 6 + size
    if pos != len(body):
        fail("subrecords do not fill the record body")
    return out

data = open(sys.argv[1], "rb").read()
if data[:4] != b"TES4":
    fail("file does not start with TES4")
size, flags, fid, _, ver, _ = struct.unpack_from("<IIIIHH", data, 4)
if not flags & 0x200:
    fail("ESL flag not set")
tes4 = subrecords(data[24:24 + size])
hedr = dict(tes4)[b"HEDR"]
version, count, next_id = struct.unpack("<fII", hedr)
print(f"TES4 ok: version {version:.2f}, count {count}, nextObjectID 0x{next_id:X}, ESL set")
masters = [d.rstrip(b"\0").decode() for t, d in tes4 if t == b"MAST"]
print("masters:", masters)

pos = 24 + size
if data[pos:pos + 4] != b"GRUP":
    fail("expected GRUP after TES4")
gsize, label, gtype = struct.unpack_from("<I4sI", data, pos + 4)
if label != b"SPEL" or gtype != 0:
    fail("unexpected group label/type")
if pos + gsize != len(data):
    fail(f"group size {gsize} does not reach end of file")
pos += 24
end = pos + gsize - 24
ids, names = [], []
while pos < end:
    if data[pos:pos + 4] != b"SPEL":
        fail(f"expected SPEL at offset {pos}")
    rsize, rflags, rid = struct.unpack_from("<III", data, pos + 4)
    subs = subrecords(data[pos + 24:pos + 24 + rsize])
    d = dict(subs)
    if len(d[b"SPIT"]) != 36:
        fail("SPIT is not 36 bytes")
    if len(d[b"OBND"]) != 12:
        fail("OBND is not 12 bytes")
    ids.append(rid)
    names.append(d[b"EDID"].rstrip(b"\0").decode())
    pos += 24 + rsize
if pos != end:
    fail("records overrun the group")
if len(ids) != 128 or len(set(ids)) != 128:
    fail(f"expected 128 unique slots, found {len(ids)}")
if ids != [0x01000000 | i for i in range(0x800, 0x880)]:
    fail("FormIDs are not 01000800..0100087F in order")
if count != len(ids) + 1:
    fail("HEDR record count does not match")
print(f"SPEL group ok: {len(ids)} unique slots, 0x{ids[0]:08X} to 0x{ids[-1]:08X}, {names[0]} .. {names[-1]}")
print("PASS")
