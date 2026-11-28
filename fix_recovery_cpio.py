#!/usr/bin/env python3
"""Make the TWRP recovery /sbin tree traversable by the adb shell user.

TWRP's cpio ships these entries as 0750 root:root. applyBuiltinRootfs()
recreates ramdisk-recovery.cpio after every staging change, so patch the final
archive rather than the staging tree.
"""
import sys

path = sys.argv[1]
data = bytearray(open(path, "rb").read())
i = 0
patched = 0
while i + 110 <= len(data):
    if data[i:i + 6] != b"070701":
        raise SystemExit("bad cpio magic at %d" % i)

    def field(offset):
        return int(data[i + offset:i + offset + 8], 16)

    mode = field(14)
    size = field(54)
    namesize = field(94)
    name = data[i + 110:i + 110 + namesize - 1].decode("latin1")
    if name == "sbin" or name.startswith("sbin/"):
        if (mode & 0o170000) in (0o040000, 0o100000, 0o120000):
            newmode = mode | 0o055
            if newmode != mode:
                data[i + 14:i + 22] = b"%08X" % newmode
                patched += 1
    hdr = 110 + namesize
    i += hdr + ((4 - (hdr % 4)) % 4) + size + ((4 - (size % 4)) % 4)
    if name == "TRAILER!!!":
        break
open(path, "wb").write(data)
print("patched %d /sbin cpio entries" % patched)
