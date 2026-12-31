#!/usr/bin/env python3
"""Backport the sdcard.cpp "mount runtime views directly" fix to the v3 sdcard binary.

sdcardfs_setup_secondary() is `if (use_esdfs) sdcardfs_setup(...) else bind_remount(...)`.
 0x2892  beq  -> nop      always take the sdcardfs_setup() path
 0x2898  movs r0,#1 -> #0 the compiler had folded use_esdfs=true there; mount "sdcardfs"
"""
import sys, hashlib
SRC = "cc163bb22b58dffdef4e12049915c9808f670dc100c0873176a9a95677d1fbf4"
src, dst = sys.argv[1:]
d = bytearray(open(src, "rb").read())
assert hashlib.sha256(d).hexdigest() == SRC, "unexpected sdcard binary"
for off, old, new in ((0x2892, "20d0", "00bf"), (0x2898, "0120", "0020")):
    assert d[off:off+2].hex() == old
    d[off:off+2] = bytes.fromhex(new)
open(dst, "wb").write(d)
