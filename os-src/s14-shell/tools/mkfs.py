#!/usr/bin/env python3
"""Build a 0xFS disk image on the host: mkfs.py disk.img rootdir [size_mib]
Copies the contents of rootdir into the image. Layout must match fs.h."""
import os, struct, sys

BLOCK, NDIRECT, NINODE, NAME_MAX = 1024, 12, 256, 27
MAGIC = 0x3058465A
IBMAP, BBMAP, ITABLE = 1, 2, 3
DATA = ITABLE + NINODE * 64 // BLOCK      # 19
T_FILE, T_DIR = 1, 2

class Img:
    def __init__(self, mib):
        self.nblocks = mib * 1024 * 1024 // BLOCK
        assert self.nblocks <= 8192, "one bitmap block covers 8 MiB"
        self.b = bytearray(self.nblocks * BLOCK)
        self.ibits = bytearray(BLOCK); self.bbits = bytearray(BLOCK)
        for i in range(DATA): self.setbit(self.bbits, i)
        self.setbit(self.ibits, 0)
        self.next_data = DATA
        self.next_ino = 1
        self.inodes = {}
    @staticmethod
    def setbit(bm, i): bm[i >> 3] |= 1 << (i & 7)
    def alloc_block(self):
        n = self.next_data; self.next_data += 1
        assert n < self.nblocks, "image full"
        self.setbit(self.bbits, n); return n
    def alloc_inode(self, typ):
        ino = self.next_ino; self.next_ino += 1
        assert ino < NINODE, "too many inodes"
        self.setbit(self.ibits, ino)
        self.inodes[ino] = {"type": typ, "size": 0, "direct": [0] * NDIRECT, "indirect": 0}
        return ino
    def write_data(self, ino, data):
        d = self.inodes[ino]; d["size"] = len(data)
        nb = (len(data) + BLOCK - 1) // BLOCK
        assert nb <= NDIRECT + BLOCK // 4, "file too large"
        tbl = []
        for i in range(nb):
            blk = self.alloc_block()
            self.b[blk * BLOCK: blk * BLOCK + BLOCK] = data[i * BLOCK:(i + 1) * BLOCK].ljust(BLOCK, b"\0")
            if i < NDIRECT: d["direct"][i] = blk
            else: tbl.append(blk)
        if tbl:
            ib = self.alloc_block(); d["indirect"] = ib
            self.b[ib * BLOCK: ib * BLOCK + BLOCK] = struct.pack("<256I", *(tbl + [0] * (256 - len(tbl))))
    def add_tree(self, path):
        ino = self.alloc_inode(T_DIR)
        ents = b""
        for name in sorted(os.listdir(path)):
            assert len(name) <= NAME_MAX, name
            p = os.path.join(path, name)
            if os.path.isdir(p): child = self.add_tree(p)
            else:
                child = self.alloc_inode(T_FILE)
                self.write_data(child, open(p, "rb").read())
            ents += struct.pack("<I28s", child, name.encode())
        self.write_data(ino, ents)
        return ino
    def finish(self):
        for ino, d in self.inodes.items():
            raw = struct.pack("<HHI12III", d["type"], 1, d["size"], *d["direct"], d["indirect"], 0)
            off = ITABLE * BLOCK + ino * 64
            self.b[off:off + 64] = raw
        self.b[0:28] = struct.pack("<7I", MAGIC, self.nblocks, NINODE, IBMAP, BBMAP, ITABLE, DATA)
        self.b[IBMAP * BLOCK:(IBMAP + 1) * BLOCK] = self.ibits
        self.b[BBMAP * BLOCK:(BBMAP + 1) * BLOCK] = self.bbits
        return bytes(self.b)

if __name__ == "__main__":
    out, root = sys.argv[1], sys.argv[2]
    mib = int(sys.argv[3]) if len(sys.argv) > 3 else 8
    img = Img(mib)
    # root must be inode 1: add_tree allocates the first inode for the root directory
    img.add_tree(root)
    assert 1 in img.inodes
    open(out, "wb").write(img.finish())
    print(f"{out}: {mib} MiB, {img.next_ino - 1} inodes, {img.next_data - DATA} data blocks")
