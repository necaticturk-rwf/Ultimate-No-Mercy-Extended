# ROM adapters

All adapters live in `tools/romimport/native/` and share the engine in `exe/WWFNoMercyRecomp/src/romimport/`.
Each adapter recognises only exact fingerprints, which are listed in `ri_roms.cpp`. Every adapter needs the
authorised WWF No Mercy (USA) (Rev 1) ROM as the target and packer reference.

| Source | Adapter files | Game key | Fingerprint (SHA-256, big-endian) | Status |
| --- | --- | --- | --- | --- |
| WCW Saturday Night Remastered USA v1.0 | `ri_saturdaynight.cpp`, `saturday_night_model.cpp`, `roster_import.cpp` | `saturday_night_usa_1_0` | `53e9f548…063d` | In-game verified (2026-12-08 reports, Wine headless) — 58 named records |
| Monday Night Raw 1.1 | `monday_night_raw_rom.*` | `monday_night_raw_1_1` | `89bb8a56…89db` | In-game verified per earlier reports (Wine headless) — 67/67, partial per wrestler |
| ECW House Party Mixtape SK Edition USA v1.2 | `ecw_house_party_rom.*` | `ecw_house_party_sk_1_2` | `817bbb62…b901` | In-game verified per earlier reports (Wine headless) — 64 of 76 records, partial per wrestler |
| Hulkamania 64 - Beta 2 Release | `hulkamania_rom.*`, `hulkamania_source.cpp` | `hulkamania64_beta2` | `5b6eeb41579640f02ed43c0d6445a5a6049ee96b6631737a76e659d9f16bf720` | Catalog Source verified; wrestler install Implemented (79/82; 2.0 accuracy fix: boot flag, native taunts, repair; not in-game verified); arena install Blocked |
| VPW2 Freem Edition | `importer-research/legacy-freem/` | — | — | Experimental research only |
| Stock AKI sources (WM2000 etc.) used by the game's own first-run importer | `exe/.../romimport/` | various | `ri_roms.cpp` | Upstream feature, unchanged |

## Common interface

- `ri::WmHackRom` (`ri_wmhack.h`) provides:
  - `game()`, `title()`, `bytes()`;
  - `file(id)`, `ram_image()`, `roster()`;
  - `role(slot)` (wrestler / woman / manager / valet / edit / dummy) and `id(slot)`.
  `installable()` excludes edit and dummy.
- `importer::SourceAdapter` (`roster_import.h`) provides:
  - `wrestlers()`, `arenas()`, `write()`;
  - `explicit_selection_only()` and `profile()`.
  The registry is `find_sources()` and the entry points are `scan_game()`, `import_game()` and `review_import()`.
- `WmHackMoveConverter` (`ri_wmmoves.cpp`) runs the source unpacker in `ram_image()` and packs for Rev 1.
- `WmHackSource` (`saturday_night_model.cpp`) emulates the source select/match code and captures models.

## Hulkamania 64 Beta 2 adapter details

Full details are in `importer-research/hulkamania-beta2/ROM_ANALYSIS.md`.

- File: 64 MiB. Internal name `HULKAMANIA 64 BETA 2`. Based on WWF WrestleMania 2000 (USA).
- File table:
  - primary table at ROM 0x03FA0000, base 0x144AA0, 0x4689 boundaries;
  - relocation table A at 0x03F60000 (IDs 0x1DF3–0x281B);
  - relocation table B at 0x036B00E0 (IDs 0x2831–0x2833);
  - runtime routes (IDs ≥ 0x4689, override 0x43D4–0x43F4) are resolved by emulating the hack's file-info routine
    0x80003DD4 on the rebuilt image, with bounds-checked results (2026-12-22).
- Roster: a runtime table at 0x80400000 with 0xD9 entries.
  - 76 static entries plus 141 expansion entries.
  - Expansion records are at ROM 0x1F00004 + 0x40·i.
- Catalog: 82 named wrestlers (58 base + 24 expansion) and 16 arenas.
- IDs:
  - wrestlers: `hulkamania64_beta2_<source id hex4>`;
  - arenas: `hulkamania64_beta2_arena_<slot hex2>`.
- Expansion Pak image: 15 verified copies (`EXPANSION_COPIES`); 196 of 208 checked hooks land in them.
- Wrestlers (2026-12-22): written by the shared `WmHackSource` writer (`hulkamania_beta2_writer`); runtime roster
  0x80400000, costume workspace 0x80450000, heap 0x80615000, cartridge mapped at 0xB0000000. 79/82 convert in
  staging; 0x0106, 0x0D0D (match-loader hook 0x8045F190) and 0x0A08 Sherri (stance 6) are unsupported. Profile:
  Original only. Not in-game verified.
- Moveset (superseded figure): the old pilot's 81/82 and 90.6 % used a wrong 0x8041F408 body; now ≈ 95.3 %.
- Arenas: Blocked (catalog only).

## Adding a new source

1. Verify the exact ROM. Record its size, SHA-1, SHA-256 and header.
2. Find the base game. Trace the file loader and the roster tables in the real code. Never copy offsets from another
   hack.
3. Implement a versioned `WmHackRom`. Reuse the shared parsers only where the format is proven identical.
4. Add it to `ri_roms.cpp` (GAMES, ALL_GAMES) and `find_sources()`. Add a ROM-free `test_*.ps1` and update CI.
5. Document it in `importer-research/` and `docs/`, and update this file.
