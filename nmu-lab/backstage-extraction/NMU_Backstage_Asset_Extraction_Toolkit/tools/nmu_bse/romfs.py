"""ROM access: byte order, fingerprint, AKI file table and AKI LZSS.

Port of exe/WWFNoMercyRecomp/src/romimport/ri_roms.cpp (GAMES table, RomFiles, aki_lzss) and
tools/handlers/handlers/aki/modtables.py (read_rom). Nothing is written to the ROM."""
import hashlib, os, struct, zipfile

NM_REV1_SHA1 = "91cee3d096f4a76644d8b35b9aead6448909abd1"     # WWF No Mercy (USA) (Rev 1), big-endian bytes
NM_V10_SHA1 = "3566d9b5723291937582453ad0453ce517cfc358"      # v1.0 (file table not measured: NOT supported here)
# (ROM offset of the u32 file table, number of entries = files + 1, data base) -- ri_roms.cpp GAMES[]
NM_REV1_TABLE = (0x16C31D8, 19459, 0x1BD150)
ROM_EXT = (".z64", ".n64", ".v64", ".zip")
# the main program segment: ROM 0x1000 <-> RAM 0x80000400 (exe/WWFNoMercyRecomp/syms/dump.toml: "entry", "main_1050")
MAIN_ROM, MAIN_VRAM = 0x1000, 0x80000400


def to_big_endian(b):
    head = b[:4]
    if head == b"\x37\x80\x40\x12":                 # .v64: bytes swapped in pairs
        a = bytearray(b); a[0::2], a[1::2] = b[1::2], b[0::2]; return bytes(a)
    if head == b"\x40\x12\x37\x80":                 # .n64: little-endian words
        a = bytearray(len(b))
        for i in range(4): a[i::4] = b[3 - i::4]
        return bytes(a)
    return b


def read_rom(path):
    """a ROM's bytes in big-endian (.z64) order; a .zip's first ROM is read from the archive in memory"""
    if path.lower().endswith(".zip"):
        z = zipfile.ZipFile(path)
        name = next(n for n in z.namelist() if n.lower().endswith((".z64", ".n64", ".v64")))
        b = z.read(name)
    else:
        with open(path, "rb") as f: b = f.read()
    return to_big_endian(b)


def sha1(b): return hashlib.sha1(b).hexdigest()


def find_rom(folders, want=NM_REV1_SHA1):
    """scans folders for a ROM whose SHA-1 (big-endian) is `want` -> (path, bytes) or (None, None). Also returns
    the list of ROM-like files that were looked at, for the message when nothing matches."""
    seen = []
    for folder in folders:
        if not folder or not os.path.isdir(folder): continue
        for dp, dn, fn in os.walk(folder):
            for f in sorted(fn):
                if not f.lower().endswith(ROM_EXT): continue
                p = os.path.join(dp, f)
                try: b = read_rom(p)
                except Exception: continue
                h = sha1(b); seen.append((p, h))
                if h == want: return p, b, seen
    return None, None, seen


def aki_lzss(src, n):
    """AKI's LZSS: a 4 KB ring from 0xFEE, a flag byte per 8 items (low bit first): 1 = a byte as it is, 0 = a 12-bit
    ring place and a 4-bit length + 3. The packed data starts after its u32 unpacked size (ri_roms.cpp aki_lzss)."""
    out = bytearray(n); ring = bytearray(0x1000); r = 0xFEE; i = 4; o = 0; flags = 0; sn = len(src)
    while o < n and i < sn:
        flags >>= 1
        if not (flags & 0x100):
            flags = src[i] | 0xFF00; i += 1
        if flags & 1:
            if i >= sn: break
            c = src[i]; i += 1
            out[o] = c; o += 1; ring[r] = c; r = (r + 1) & 0xFFF
        else:
            if i + 1 >= sn: break
            lo, hi = src[i], src[i + 1]; i += 2
            pos = lo | ((hi & 0xF0) << 4); ln = (hi & 0xF) + 3
            for k in range(ln):
                c = ring[(pos + k) & 0xFFF]
                if o < n: out[o] = c; o += 1
                ring[r] = c; r = (r + 1) & 0xFFF
    return bytes(out)


class RomFiles:
    """an AKI game's files by number (1-based): a table of u32 offsets from `base`, bit 0 = packed with AKI's LZSS
    (a u32 unpacked size first). The rules of ri_roms.cpp RomFiles::get."""
    def __init__(self, rom, table=NM_REV1_TABLE[0], entries=NM_REV1_TABLE[1], base=NM_REV1_TABLE[2]):
        if table + 4 * entries > len(rom): raise ValueError("the file table is past the ROM's end")
        self.rom, self.n, self.base = rom, entries, base
        self.t = list(struct.unpack_from(">%dI" % entries, rom, table))
        self.cache = {}

    @property
    def count(self): return self.n - 1

    def raw_span(self, i):
        a = (self.t[i - 1] & ~1) + self.base; b = (self.t[i] & ~1) + self.base
        return a, b, bool(self.t[i - 1] & 1)

    def get(self, i):
        """-> bytes, or None for an entry with no bytes"""
        if i < 1 or i >= self.n: return None
        if i in self.cache: return self.cache[i]
        a, b, packed = self.raw_span(i)
        v = None
        if not (b < a or b > len(self.rom)):
            raw = self.rom[a:b]
            if packed and len(raw) >= 4:
                dn = struct.unpack_from(">I", raw)[0]
                v = aki_lzss(raw, dn) if dn < 0x400000 else bytes(raw)
            else: v = bytes(raw)
        self.cache[i] = v
        return v

    def info(self, i):
        a, b, packed = self.raw_span(i)
        return {"rom_start": a, "rom_end": b, "packed": packed}
