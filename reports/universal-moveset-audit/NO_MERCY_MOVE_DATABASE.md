# No Mercy move database (Phase 1, 2026-12-24)

**Status: Source verified** (read from the real WWF No Mercy USA Rev 1 ROM by the importer's own converter).

## How it is made

`WmHackMoveConverter::move_index()` (new, read-only, `exe/WWFNoMercyRecomp/src/romimport/ri_wmmoves.cpp`) dumps the tables the
converter already uses to choose target moves:

- file 0x1F1 (record index per move), file 0x1EF (36-byte move records) and file 0x1F0 (animation file per move);
- the move names of file 0x94..0x97;
- the animation headers (first 4 bytes of each animation file) and animation records (file 0x2BF);
- the stock packer's slot layouts (`0x800442DC`, both layout kinds) through the emulated No Mercy packer, the same way
  the import validates every packed moveset.

The published copy, `data/no_mercy_move_index.json`, keeps only derived fields: no raw record bytes and no animation bytes.

## Fields

| Field | Meaning | Basis |
| --- | --- | --- |
| `move`, `base` | move ID and its base (ID − ID mod 10; the name belongs to the base) | file 0x1F1 |
| `name` | No Mercy's own name of the base | files 0x94–0x97 |
| `record_type` | byte 3 of the move record (the converter's compatibility key) | file 0x1EF |
| `flags` | record word at +0x20 | file 0x1EF |
| `submission` | flags & 0x0400 | `mod/src/movex.c` (qa_fsub) |
| `continues` | flags & 0x1E00: the move has a continuation entry (hold, pin, follow-up) | `mod/src/movex.c` |
| `special_mark` | flags & 0x8000 as the game marks a special (set per slot at runtime, so 0 in the static table) | `mod/src/movex.c` |
| `slot_flags` | flags & 0xE000, the bits the moveset slot can carry | `ri_wmmoves.cpp` MOVE_SLOT_FLAGS |
| `damage_bytes` | bytes 6, 7, 8 of the record (`moves.json` "records" documents 6/7/8 as damage) | `arcade_wrestlers.cpp` |
| `animations[]` | attacker and defender files: frame count, end-pose kind (header >> 10), end level (record byte 0 & 15) | animation header and file 0x2BF |
| `slots_by_layout` | every moveset slot the stock packer accepts the move in, for layout kinds 0 and 1 | emulated packer |

Contact timing, impact frames, required orientation and ring or corner requirements are inside the record and animation
data, but their exact bit meanings are not established in this repository. They are **not** published as named fields.
Unverified metadata is not invented.

## Counts

| Item | Count |
| --- | ---: |
| Moves with a record | 2,875 |
| Bases (named moves) | 1,681 |
| Distinct names | 1,220 |
| Moves with an animation pair | 2,785 |
| Moves a moveset slot can hold (either layout) | 1,644 |
| Moves with the submission bit | 421 |
| Moves with a continuation entry | 771 |

Names repeat (1,681 bases, 1,220 names), so matching by name alone is unsafe. The importer matches by byte-identical
animation files plus record type, continuation shape and non-slot flags. Names are used only as a tie-breaker and in reports.
