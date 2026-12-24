# Hulkamania 64 - Beta 2 Release: ROM analysis

Status labels follow `project-memory/DEVELOPMENT_STATUS.md`: **Source verified** means read from the exact ROM below
with a tool; **Inferred** means consistent with the data but not traced instruction by instruction; **Blocked** means it
needs work that has not been done. No ROM bytes, extracted models, textures, animations or audio are stored in this
repository; only offsets, hashes, counts and names.

Analysis date: 2026-12-13. Tools: capstone (MIPS disassembly), unicorn (boot-stage emulation), the importer's own
`ri::Emu` MIPS interpreter, the versioned C++ adapter `tools/romimport/native/hulkamania_rom.cpp` and scratch probes
(not committed) compiled natively on Linux against the real ROM.

## 1. Source file and access

| Item | Value | Status |
| --- | --- | --- |
| Location | private repository `VPW-ROM-Data`, release tag `hulkamania64-beta2` (prerelease) | Source verified |
| Asset name | `Hulkamania.64.-.Beta.2.Release.z64` | Source verified |
| Size | 67,108,864 bytes (64 MiB, no padding beyond the 64 MiB cartridge space) | Source verified |
| Format | plain ROM (not a patch), big-endian `.z64` (`80 37 12 40`) | Source verified |
| SHA-1 | `2cf6cebe8cd9acbccda811e02cfbe4944ae9ead2` | Source verified |
| SHA-256 | `5b6eeb41579640f02ed43c0d6445a5a6049ee96b6631737a76e659d9f16bf720` (matches the release digest) | Source verified |

The cloud session downloaded the asset with the session's GitHub authorization into a temporary scratch folder only.
The importer itself never downloads anything: it reads the player's local ROM.

## 2. Header and base game

| Field | Value |
| --- | --- |
| Clock rate / entry point | `0x0000000F` / `0x80000400` |
| Release | `0x0000144B` |
| CRC1 / CRC2 | `861C5894` / `B2C4D5D0` |
| Internal name (0x20) | `HULKAMANIA 64 BETA 2` |
| Media / ID / region / version (0x3B..0x3F) | `N`, `ED`, `E`, `0x80` |
| IPL3 | identical to WrestleMania 2000 (USA) and No Mercy (CIC-6102 family) |

Base game: **WWF WrestleMania 2000 (USA)** (SHA-1 `442d417a…e27a`). 92 % of the words in ROM 0x1000–0x50000 and 95.5 %
in 0x50000–0x144AA0 are identical to WrestleMania 2000; only ~1 % match No Mercy. 4,590 words of the main segment differ
(hooks and patched constants). Status: Source verified. Hulkamania Beta 1 data was not used.

## 3. File loader and file table

* The loader at RAM `0x80003CE8` (ROM `0x48E8`) loads the table address with `lui a0,0x03FA; addiu a0,a0,0`
  (`3C0403FA 24840000`): the primary table is at **ROM 0x03FA0000**. A slightly different copy sits at ROM 0x0206F350.
* Init loop bound `sltiu v0,s2,0x4688` at RAM `0x80003D9C` (ROM `0x499C`): **0x4689 boundaries, files 1..0x4688**
  (18,056 files). Data base **0x144AA0** (WrestleMania 2000's). Read size 0x11A2C.
* AKI rules unchanged: u32 offsets, bit 0 = LZSS packed, packed files start with their u32 unpacked size. The loader
  reads `min(next - start, 2 * size + 8)` packed bytes (RAM 0x80003E68). Uncompressed-size helper RAM 0x8003B810:
  file IDs 0x3FFE and 0x3FFF have size 0.
* The table stops being monotonic after index 10,688 (67 breaks: relocated runs not resolved).
* The file-info routine (RAM 0x80003DD4) jumps to RAM 0x80003EF0, which routes IDs:

| IDs | Route | Adapter behaviour | Status |
| --- | --- | --- | --- |
| 0x1DF3..0x281B | (ROM offset, size) pairs at ROM 0x03F60000 + 8 × (id − 0x1DF3), stored unpacked (code uses 0xB3F61310 with a −0x262 index bias) | read | Source verified |
| 0x2831..0x2833 | pairs at ROM 0x036B00E0 + 8 × (id − 0x2831) | read | Source verified |
| 0x43D4..0x43F4 | `j 0x8046C500` (Expansion Pak code) | refused | Blocked |
| ≥ 0x4689 (< 0x49BE) | `j 0x80463DC0` (Expansion Pak handler; a candidate copy at ROM 0x325C0EC subtracts 0x3F4 for t1 < 0x148) | refused | Blocked |
| others 1..0x4688 | primary table | read | Source verified |

Counts over IDs 1..0x49BD: table 15,419, relocation A 2,601, relocation B 3, runtime override 854; 971 IDs are
refused before decoding (runtime routes, non-monotonic or out-of-range entries). Of the readable IDs, 17,545 decode and
361 table entries do not follow the AKI rule (odd offsets or data that does not start with an unpacked size, e.g.
files 48–56, 513–927 in runs, 14019–15463 alternating): they are reported as unresolved, never guessed. Compared with
WrestleMania 2000's same file numbers, 7,315 decoded files are byte-identical and 2,777 differ.

More expansion hooks exist in ROM (0x1FC8000, 0x1FCE4DC, 0x1FD00EC, 0x36B01C0: special ID 0x27BD → ROM 0x2099400
size 0x30A2; ranges 0x32D6.. and 0x32FF..0x3303 → table 0xB36B00B8; tables 0xB1224114 / 0xB1223568). Whether they are
active was not established (Unknown).

## 4. Boot and Expansion Pak code

* RAM 0x800004A0 jumps to 0x8004A3C0, which DMAs ROM 0x02010000 → RAM 0x8040C000 (0x4000 bytes), requires 8 MB RAM
  (byte at 0x80000319) and calls 0x8040C4D8. That stage copies ROM 0x016E000 → 0x80614000 (0xA00) and ROM 0x2014000 →
  0x80520000 (0xB00) and returns to 0x800004A8 (traced with unicorn). Source verified.
* The routine at ROM 0x1FD0138 copies ROM 0x1F00000 → RAM 0x80402000 (0x2456 words = 0x9158 bytes), writes 0x8D
  pointers 0x80402004 + 0x40 × i at RAM 0x80400130 and calls 0x8043E6BC. ROM 0x1FD01C8 copies ROM 0x1F04EAC → RAM
  0x8043E000 (0x60 words); ROM 0x1FCE4A0 copies ROM 0x1FC8D20 → RAM 0x8046D000 (0x250 words). Source verified (code
  read); the moment they run is Inferred.
* **257 jump/jal hooks** lead from WrestleMania 2000 code into 0x8040_0000–0x807F_FFFF: 160 in the main segment, 88 in
  the select overlay (ROM 0x4C180 → 0x800E1BB0), 9 in the match overlay (ROM 0xD2730 → 0x800E1BA0).
* **Superseded (2026-12-22):** the earlier statement that "each body has to be located individually" and that only the
  move-unpacker body (0x8041F408 ← ROM 0x325C1D0) was known. ROM 0x325C1D0 is actually RAM 0x8041EB10 (it lies in the
  0x8041E280 ← 0x325B940 copy below); the true 0x8041F408 body also handles moves 0xE0 and 0xE2.
* **Expansion Pak image, Source verified (2026-12-22).** The bodies are placed by explicit copy loops and DMA calls,
  found by scanning the hack code for `lui 0xB0xx`/`lui 0x804x` word-copy loops and `jal 0x80000660` calls. The adapter
  (`EXPANSION_COPIES` in `hulkamania_rom.cpp`) rebuilds RAM from these copies, each with its evidence:

  | RAM | ROM | Size | Placed by |
  | --- | --- | --- | --- |
  | 0x80402000 | 0x01F00000 | 0x9158 | loader 0x8043E2B8 (roster block) |
  | 0x8040B200 | 0x01FB8000 | 0x03D0 | loader 0x8043E6BC |
  | 0x8040C000 | 0x02010000 | 0x4000 | boot stage, main 0x8004A3C0 |
  | 0x80410000 | 0x0004EE80 | 0x3520 | main 0x80020844, DMA 0x80000660 during game init |
  | 0x80416800 | 0x01F09158 | 0x5F10 | loader 0x8043ECBC |
  | 0x8041E280 | 0x0325B940 | 0x152C | loader 0x8043EC50 (select and move hook bodies) |
  | 0x80420000 | 0x01F10000 | 0xA000 | loader 0x8043E614 |
  | 0x8042A000 | 0x020A8A90 | 0x0800 | copy loop at ROM 0x1F123C4 |
  | 0x8043E000 | 0x01F04EAC | 0x0180 | copy loop at ROM 0x1F05200 |
  | 0x8043E180 | 0x01FD0000 | 0x0C90 | main 0x800335D0 (hook library / loader) |
  | 0x8045E000 | 0x01FC0000 | 0xEA40 | main 0x8004A1AC |
  | 0x8046D000 | 0x01FC8D20 | 0x0940 | copy loop at ROM 0x1FCE4A4 |
  | 0x80520000 | 0x02014000 | 0x0B00 | boot stage 0x8040CF70 |
  | 0x80614000 | 0x0016E000 | 0x0A00 | boot stage |
  | 0x80614A00 | 0x0034DB00 | 0x0500 | boot stage 0x8040FF34 |

  Of 208 checked hooks, 196 now land inside these regions (161 on plausible code); before, 1 was resolved.
* **Runtime file routes.** Files whose descriptor the hack computes at runtime (IDs ≥ 0x4689 and the 0x43D4–0x43F4
  override) are resolved by running the game's own file-info routine 0x80003DD4 on this image with the cartridge mapped
  read-only and the game DMA 0x80000660 served from the ROM with bounds checks. The resulting descriptor
  {start, end, size, packed length} is accepted only if it lies inside the ROM and the sizes agree. Examples: 18390 →
  ROM 0x020C6276–0x020C6320, 0xB8 bytes from 0xAA packed; 17366 → ROM 0x01223528–0x01223548, 0x20 bytes unpacked.
* **Other relocations found.** The costume workspace moved from 0x80090320 to 0x80450000 (`lui 0x8045` at RAM
  0x8000A5F4, 0x8000A6C0, 0x8000ADB4, 0x8000AFC8). Hack code at 0x80614000–0x80614F00 overlaps the importer's emulated
  heap, so Hulkamania captures start the heap at 0x80615000.

Words outside the copies stay MIPS `break`, so a source routine that reaches unreconstructed code still stops instead
of producing data.

## 5. Roster

Every select and match routine walks a **runtime roster table at RAM 0x80400000 with 0xD9 (217) entries**
(`slti …,0xD9` at RAM 0x80009F28, 0x8000AC58 and 13 more places; WrestleMania 2000 uses 0x800411B0 with 0x4C).

* Entries 0..0x4B: WrestleMania 2000's static table at 0x800411B0 (records in the main segment, names and looks in
  the 0x80402000 copy). That these are the runtime table's first 76 entries is Inferred from the ordinals (0..75 static,
  76..216 expansion, contiguous) — the code that writes them (0x8043E6BC) is not reconstructed.
* Entries 0x4C..0xD8: **141 expansion records** at RAM 0x80402004 + 0x40 × i (= ROM 0x1F00004 + 0x40 × i): the 0x24-byte
  WrestleMania 2000 record followed by a 28-byte default label ("EXPANSION n" or a name). Source verified.

Classification (Source verified):

| Group | Count | Notes |
| --- | --- | --- |
| Static named wrestlers | 55 | slots 1–50 and 67–73 except the managers |
| Static managers | 2 | Jimmy Hart (0x010B) and Bobby Heenan (0x0A06) share moveset file 978 / abilities 977 |
| Static woman | 1 | Sherri (0x0A08), look byte 7 |
| Static edit placeholders | 16 | 0x0C01–0x0C10 "ORIGINAL 1..16", no moveset |
| Static dummies | 2 | slot 0 (id 0, empty name) and 0x0A09 "DUMMY" |
| Expansion named wrestlers | 24 | 0x0D01–0x0D18, name and looks resolve inside the verified 0x80402000 copy |
| Expansion placeholders | 84 | the template's height 36 / weight 500, 180-byte movesets |
| Expansion unresolved | 33 | name or look pointers into 0x8041xxxx runtime data that is not verified |

**82 named candidates** (58 static + 24 expansion). Every one has a 200-byte moveset file and a 30-byte abilities file
that decode with the table rules. Expansion named wrestlers: Owen Hart, Texas Tornado, Tito Santana, Rick Martel,
Bad News Brown, Dusty Rhodes, Dino Bravo, Bam Bam Bigelow, Paul Orndorff, Jimmy Snuka, Nikolai Volkov, Jim Brunzell,
Brian Blair, Mr. USA Tony Atlas, Rocky Johnson, Hillbilly Jim, Afa, Sika, Adrian Adonis, Junk Yard Dog, Don Muraco,
Cowboy Bob Orton, Ron Bass, Harley Race. Persistent IDs: `hulkamania64_beta2_<source id hex>` (e.g.
`hulkamania64_beta2_0002` for Hulk Hogan), independent of the displayed name.

The full per-slot catalog (names, roles, heights, weights, moveset/ability files, music/video slots, look pointers,
distinct costumes) is printed by `ri_cli hulkamania-scan <rom>`.

## 6. Arenas

Arena name pointer table at RAM 0x80422260 (16 entries; the 17th word is text). Names 0, 1 and 7–15 resolve in the
hack's data block (ROM 0x1F00000 mapped at 0x80410000 — Inferred from 16 clean strings), names 2–6 in the select
overlay (WrestleMania 2000 strings).

| Slot | Name | Venue data | Status |
| --- | --- | --- | --- |
| 0 | SNME | Expansion runtime data | Blocked |
| 1 | Prime Time | Expansion runtime data | Blocked |
| 2 | Royal Rumble | WrestleMania 2000 static venue table | Catalog only |
| 3 | King of the Ring | WrestleMania 2000 static venue table | Catalog only |
| 4 | Survivor Series | WrestleMania 2000 static venue table | Catalog only |
| 5 | WrestleMania | WrestleMania 2000 static venue table | Catalog only |
| 6 | SummerSlam | WrestleMania 2000 static venue table | Catalog only |
| 7 | SUPERSTARS | Expansion runtime data | Blocked |
| 8 | Manhattan Center | Expansion runtime data | Blocked |
| 9 | WRESTLEMANIA IX | Expansion runtime data | Blocked |
| 10 | In Your House | Expansion runtime data | Blocked |
| 11 | SummerSlam 92 | Expansion runtime data | Blocked |
| 12 | Monday Night RAW | Expansion runtime data | Blocked |
| 13 | WRESTLEFEST | Expansion runtime data | Blocked |
| 14 | WRESTLEMANIA III | Expansion runtime data | Blocked |
| 15 | WRESTLEMANIA VI | Expansion runtime data | Blocked |

The main-segment venue tables v0–v6 keep WrestleMania 2000's layout; the v1/v2 mat palette pointers moved to
0x80422FD4 / 0x80422FEA with the same contents. Ring, entrance, environment geometry, textures, collision and camera
references of the 16 arenas were not resolved: every arena is **Unsupported Arena** for import. No arena preview image
is produced (the GUI says "Önizleme yok").

## 7. Conversion pilots

### Wrestlers (Phase 3/5) — Implemented, staging verified, not in-game verified (2026-12-22)

With the image above, the shared WrestleMania 2000-family writer (`WmHackSource` in `saturday_night_model.cpp`, the
same one used for Monday Night Raw and ECW) runs the hack's own select and match code and writes complete wrestler
folders. Full run over the 82 named wrestlers in a cloud staging folder:

* **79 converted**: model (20 body parts), face texture and palette, 4 costume descriptors, 4 portraits (64×64 CI4),
  `moves.json` + own source animations, `wrestler.json`, `conversion.json`. Portraits were rendered and inspected: each
  shows the expected wrestler, no portrait repeats across wrestlers, and costumes differ where the source differs
  (distinct portraits per wrestler: 4 → 23, 3 → 11, 2 → 26, 1 → 19).
* **Moveset**: 14,293 of 14,993 occupied source slots converted (≈ 95.3 %; was 90.6 % with the wrong 0x8041F408 body).
* **Entrance**: music is not converted (no music bank known for this source; the folder keeps stock music 0); video:
  50 records have a video slot without a source frame list, 29 have none.
* **3 blocked** and listed as unsupported:
  * 0x0106 Road Warrior Animal and 0x0D0D Brian Blair: in the match loader at 0x80019020 Hulkamania replaced
    WrestleMania 2000's `sll/sra` of the music index with `jal 0x8045F190`. That body returns
    `lbu 0x22(s4)`-derived data (0x8045FF80) which for these two is 0x4A / 0x64 shifted left 16 bits and is then used as
    a byte index (`lb -0x59F0(0x80410000 + v0)`), reading outside RAM. The capture is refused rather than guessed.
  * 0x0A08 Sherri: stance 6, as before.

Moveset stance mapping reuses the Monday Night Raw (WrestleMania 2000 family) table: Experimental, not in-game verified.

### Moveset pilot (superseded 2026-12-22)

The earlier moveset-only pilot below used the wrong 0x8041F408 body and is kept for the record.

### Moveset (Phase 3, partial) — Implemented, staging only

With the one reconstructed hook body, the existing `WmHackMoveConverter` (source unpacker 0x80004D0C, No Mercy Rev 1
packer) converts **81 of the 82** named movesets (`ri_cli hulkamania-pilot`). Totals: 11,075 occupied source slots,
1,042 not mapped (≈ 90.6 % mapped). Example Owen Hart: 77 primary identical motions, 52 primary source animations,
35 derived identical motions, 9 derived source animations, 13 unconverted slots. Sherri fails: source stance 6 has no
verified mapping for this source (the WrestleMania 2000-family table covers 0–5). The pilot writes only
`moveset_pilot.json` into a new test folder, never a wrestler folder. Stance mapping reuses the Monday Night Raw
(WrestleMania 2000 family) table: Experimental, not in-game verified.

### Model and costumes (Phase 3) — superseded 2026-12-22 (see "Wrestlers" above)

The source select emulation (`0x800F6180`) runs to completion with the RAM image, and the record lookup works once the
runtime roster table is present, but the costume/model path executes the select hook at 0x800F6460 → 0x8041E9D0, whose
body is not reconstructed (it replaces an epilogue, so it has no jump back to search for). The match loader has nine
more hooks. No model, texture, portrait or costume of any Hulkamania wrestler was produced. Without a real model the
importer does not create wrestler folders (no placeholder models or movesets).

### Arena (Phase 4) — Blocked

No arena component was converted (see section 6).

## 8. What is needed next

1. In-game test of a few imported wrestlers by the user (select screen, appearance, costumes, match, moves, Edit Mode).
2. Music: locate Hulkamania's music bank so entrance themes can be converted.
3. Road Warrior Animal / Brian Blair: find what state 0x8045FF80 expects in `s4` + 0x22 at match load.
4. Sherri: verify a stance-6 mapping.
5. Arenas: resolve the venue tables (2–6 against WrestleMania 2000; the runtime arenas through the image above).

Earlier plan (superseded 2026-12-22):

1. Locate the hook bodies reached by the select costume path (0x8041E9D0 first, then the match loader's nine): list
   the hooks by scanning the three segments for `j`/`jal` targets in 0x80400000–0x807FFFFF, find each body's code by
   the instruction it replaced and its exit, add it to `HOOK_BODIES` with its evidence, re-run the model capture
   (`WmHackSource::capture` needs a variant that reads the runtime roster table instead of 0x800411B0).
2. Alternatively trace the boot sequence further (0x8043E6BC and the loaders that fill 0x80410000+) to obtain the full
   Expansion Pak image the hack builds, then verify it against the hooks.
3. With models captured, reuse `wm_like_model`/`write_models` exactly as for ECW and Monday Night Raw.
4. Verify a stance-6 (women's) mapping before enabling Sherri's moveset.
5. Resolve the arena tables (venue lists for 2–6 against WrestleMania 2000's files; the runtime arenas after step 2).
