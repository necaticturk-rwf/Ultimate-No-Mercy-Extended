"""The close-scene tables of No Mercy (RAM 0x80050000 + offset, one entry per scene index i = stage - 10).

The backstage sets are stages 20..24 = indices 10..14 (hall 20, pool hall 21, parking lot 22, boiler room 23,
locker room 24). The table offsets and what the scene builder reads from them are from
  mod/src/arena.c            close_entries[]
  mod/src/arena_entrance.c   O_CLOSE_*
  lifted_changed.inc         build_closeup_scene_mod_copy (the mod's copy of func_8001F2D8)
Every field carries a tag: V = read from the builder's source, P = the builder reads it but the meaning of the
table's inner layout is only partly known (the tool validates it against the files and says which reading fitted),
U = not understood (dumped raw only).

Two memory sources, same addresses: the ROM's main segment (the tables are initialised data: ROM = RAM - 0x80000400
+ 0x1000) or a RAM snapshot (nmu_extract's .rdram.bin: 8 MB, 32-bit words, byte at A is at (A - 0x80000000) ^ 3)."""
import struct
from . import romfs

TBL = 0x80050000
PLACE = 0x80050690            # float[4] per index: x, y, z, turn
ROOMS = {                      # name -> (stage, close-scene index)
    "Locker_Room": (24, 14),
    "Pool_Hall": (21, 11),
    "Hallway": (20, 10),
    "Parking_Lot": (22, 12),
    "Boiler_Room": (23, 13),
}
NATIVE_NAMES = {"Locker_Room": "Locker Room", "Pool_Hall": "Bar / Pool Hall", "Hallway": "Hallway"}


class RomImage:
    """RAM addresses of the main segment read from the ROM"""
    kind = "rom"
    def __init__(self, rom): self.rom = rom
    def ok(self, a, n=1):
        o = a - romfs.MAIN_VRAM + romfs.MAIN_ROM
        return a >= romfs.MAIN_VRAM and 0 <= o and o + n <= len(self.rom)
    def u8(self, a): return self.rom[a - romfs.MAIN_VRAM + romfs.MAIN_ROM] if self.ok(a) else 0


class SnapshotImage:
    """a RAM snapshot (.rdram.bin) written by the game (qa/pages_dump.py, nmu_extract.c)"""
    kind = "snapshot"
    def __init__(self, data): self.d = data
    def ok(self, a, n=1): return 0x80000000 <= a and a - 0x80000000 + n <= 0x800000 and a - 0x80000000 + n <= len(self.d)
    def u8(self, a): return self.d[(a - 0x80000000) ^ 3] if self.ok(a) else 0


class Mem:
    def __init__(self, image): self.im = image; self.kind = image.kind
    def ok(self, a, n=1): return self.im.ok(a, n)
    def u8(self, a): return self.im.u8(a)
    def u16(self, a): return (self.u8(a) << 8) | self.u8(a + 1)
    def s16(self, a): v = self.u16(a); return v - 0x10000 if v & 0x8000 else v
    def u32(self, a): return (self.u16(a) << 16) | self.u16(a + 2)
    def f32(self, a): return struct.unpack(">f", struct.pack(">I", self.u32(a)))[0]
    def u16s(self, a, n): return [self.u16(a + 2 * k) for k in range(n)]


def _ent(off, size, i): return TBL + off + size * i


def read_scene(mem, i, plausible_mesh=None, nfiles=19458):
    """-> dict of the scene's tables for index i (see the field comments). plausible_mesh(id) -> bool validates ids."""
    ok_id = lambda v: 1 <= v <= nfiles
    sc = {"index": i, "source": mem.kind, "notes": [], "groups": []}
    sc["place"] = {"address": "0x%08X" % (PLACE + 16 * i), "x_y_z_turn": [mem.f32(PLACE + 16 * i + 4 * k) for k in range(4)], "tag": "V (value); how the turn is applied: U"}

    # main group (V): list A (list B is the cage rule's), palettes, count -> load_model_parts, bone depth value 1000.0
    pa, pb, pp, n = mem.u32(_ent(0x2280, 4, i)), mem.u32(_ent(0x22BC, 4, i)), mem.u32(_ent(0x22F8, 4, i)), mem.s16(_ent(0x2334, 2, i))
    g = {"name": "main", "tag": "V", "draw_depth_value": 1000.0, "count": n, "mesh_list_ptr": pa, "mesh_list_B_ptr": pb, "pal_list_ptr": pp}
    if 0 < n <= 392 and mem.ok(pa, 2 * n) and mem.ok(pp, 2 * n):
        g["pieces"] = [{"order": k, "mesh": mem.u16(pa + 2 * k), "pal": mem.u16(pp + 2 * k)} for k in range(n)]
        if pb != pa and mem.ok(pb, 2 * n): g["mesh_list_B"] = mem.u16s(pb, n)
    else: g["pieces"] = []; sc["notes"].append("main group: count %d / pointers 0x%X 0x%X not readable" % (n, pa, pp))
    sc["groups"].append(g)

    # extra group (V): 0x2354 meshes, 0x2390 palettes, 0x23CC count, 0x23EC float[3] offset; depth value 500.0
    pa, pp, n = mem.u32(_ent(0x2354, 4, i)), mem.u32(_ent(0x2390, 4, i)), mem.s16(_ent(0x23CC, 2, i))
    g = {"name": "extra", "tag": "V", "draw_depth_value": 500.0, "count": n, "mesh_list_ptr": pa, "pal_list_ptr": pp,
         "offset_xyz": [mem.f32(TBL + 0x23EC + 12 * i + 4 * k) for k in range(3)], "pieces": []}
    if pa != 0 and 0 < n <= 392 and mem.ok(pa, 2 * n) and mem.ok(pp, 2 * n):
        g["pieces"] = [{"order": k, "mesh": mem.u16(pa + 2 * k), "pal": mem.u16(pp + 2 * k)} for k in range(n)]
    sc["groups"].append(g)

    # "single" bone parts (tag P): count 0x2518 (s16), mesh ids at *(0x24A0), palette ids at *(0x24DC) (texture = pal + 1)
    pm, pp, n = mem.u32(_ent(0x24A0, 4, i)), mem.u32(_ent(0x24DC, 4, i)), mem.s16(_ent(0x2518, 2, i))
    g = {"name": "single", "tag": "P (builder: set_up_bone_part(.., s16 [k] of *0x24A0) + set_part_picture(u16 [k] of *0x24DC))",
         "draw_depth_value": 20.0, "count": n, "mesh_list_ptr": pm, "pal_list_ptr": pp, "pieces": []}
    if 0 < n <= 61 and mem.ok(pm, 2 * n) and mem.ok(pp, 2 * n):
        g["pieces"] = [{"order": k, "mesh": mem.u16(pm + 2 * k), "pal": mem.u16(pp + 2 * k)} for k in range(n)]
    sc["groups"].append(g)

    # "break" pieces (tag P): the backstage breaks (areas 21 and 24: pieces dropping, swinging or flying)
    pm, pp, n = mem.u32(_ent(0x2538, 4, i)), mem.u32(_ent(0x2574, 4, i)), mem.s16(_ent(0x25B0, 2, i))
    g = {"name": "break", "tag": "P (builder: set_up_bone_part(.., s16 [k] of *0x2538) + picture u16 [k] of *0x2574; rotation float 0x2684)",
         "count": n, "mesh_list_ptr": pm, "pal_list_ptr": pp, "rotation_y_float_0x2684": mem.f32(_ent(0x2684, 4, i)), "pieces": []}
    if 0 < n <= 61 and mem.ok(pm, 2 * n) and mem.ok(pp, 2 * n):
        g["pieces"] = [{"order": k, "mesh": mem.u16(pm + 2 * k), "pal": mem.u16(pp + 2 * k)} for k in range(n)]
    sc["groups"].append(g)

    # animated lists 3 and 4 (tag P): count 0x2738 / 0x27CC, mesh pointer 0x26C0 / 0x2758, palette pointer 0x26FC / 0x2790.
    # Each piece k is loaded by load_model_parts(buf, mesh arg, *(Q + 4k), 1); how the mesh arg depends on k is not clear in the
    # decompiled builder, so two readings are tried and the one whose ids are valid mesh files is used.
    for name, cnt, mo, po in (("animated_a", 0x2738, 0x26C0, 0x26FC), ("animated_b", 0x27CC, 0x2758, 0x2790)):
        n, P, Q = mem.s16(_ent(cnt, 2, i)), mem.u32(_ent(mo, 4, i)), mem.u32(_ent(po, 4, i))
        g = {"name": name, "tag": "P (inner layout tried against the files; see 'reading')", "count": n, "mesh_ptr": P, "pal_ptr": Q,
             "draw_depth_value_u32_0x27EC": mem.u32(_ent(0x27EC, 4, i)), "pieces": [], "reading": None}
        if 0 < n <= 61 and mem.ok(P, 4) and mem.ok(Q, 4 * n):
            cands = {
                "H1: mesh ids u16[k] at P; palette id u16 at *(Q + 4k)":
                    [(mem.u16(P + 2 * k), mem.u16(mem.u32(Q + 4 * k)) if mem.ok(mem.u32(Q + 4 * k), 2) else 0) for k in range(n)] if mem.ok(P, 2 * n) else None,
                "H2: mesh id u16 at *(P + 4k); palette id u16 at *(Q + 4k)":
                    [(mem.u16(mem.u32(P + 4 * k)) if mem.ok(mem.u32(P + 4 * k), 2) else 0, mem.u16(mem.u32(Q + 4 * k)) if mem.ok(mem.u32(Q + 4 * k), 2) else 0) for k in range(n)] if mem.ok(P, 4 * n) else None,
            }
            for label, pairs in cands.items():
                if pairs and all(ok_id(m) and ok_id(p) and (plausible_mesh is None or plausible_mesh(m)) for m, p in pairs):
                    g["reading"] = label
                    g["pieces"] = [{"order": k, "mesh": m, "pal": p} for k, (m, p) in enumerate(pairs)]
                    break
            if g["reading"] is None: sc["notes"].append("%s: neither reading gave valid mesh files (count %d)" % (name, n))
        sc["groups"].append(g)

    sc["animation_rate_u8_0x2828"] = mem.u8(_ent(0x2828, 1, i))
    sc["tag_misc"] = "0x2828 rate: V (steps the animated lists, update_closeup_scene); 0x27EC: V (read as the bone depth value, see builder)"
    return sc


def sanity(mem, nfiles=19458):
    """does the memory look like No Mercy's data? -> (ok, text)"""
    bad = []
    for i in range(15):
        for off in (0x2280, 0x22F8):
            p = mem.u32(_ent(off, 4, i))
            if not (0x80040000 <= p < 0x80080000): bad.append("index %d table 0x%X pointer 0x%08X" % (i, off, p))
        n = mem.s16(_ent(0x2334, 2, i))
        if not 0 <= n <= 392: bad.append("index %d count %d" % (i, n))
    return (not bad), ("tables look valid (15 scene indices, pointers in the data segment, counts in range)" if not bad else "; ".join(bad[:6]))
