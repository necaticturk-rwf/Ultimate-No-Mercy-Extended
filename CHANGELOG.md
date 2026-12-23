# Ultimate No Mercy Extended changelog

## Hulkamania 64 Beta 2 importer 2.0.1 — repair crash hotfix

- Fixed: "Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle" closed the importer without a message after the scan.
  - Cause: the repair report had no `profile` in its pack rows. The window read it with `at()`; the exception left the
    window procedure and ended the process.
  - No file was changed: the preview writes nothing to the game folder.
  - [Root cause](reports/hulkamania64-beta2/REPAIR_CRASH_2_0_1.md).
- The preview text is now built by `preview_text.cpp`, which tolerates missing fields. The window procedure, the worker
  threads and the process catch every exception and show a Turkish message; the importer no longer closes silently.
- Diagnostics: one timestamped log per repair attempt in `import-reports\diagnostics`. Every line is flushed as written.
  A crash handler writes `importer-crash.log` when no log is open.
- The repair scan shows progress (n/total, wrestler, phase, %) and can be stopped before anything is written.
- The preview lists every file with its installed and corrected SHA-256, and warns about `wrestler.override.json` or
  `hd.bin` that could hide the corrected values.
- Safer reads of the generated move sets (no `const operator[]` on a missing key or index).
- `ri_cli` reads paths given to `fs::u8path` as UTF-8, so Turkish and other letters in paths work.
- New Windows CI tests on the packaged importer:
  - `test_repair_windows.ps1`: synthetic installation, Unicode path, locked and read-only files, failed and interrupted
    updates, rollback;
  - `test_importer_gui.ps1`: the repair driven through the window with Win32 messages;
  - `test_wndproc_exception.ps1`.
- The skin, hair, face and taunt corrections of 2.0 are unchanged.

## Hulkamania 64 Beta 2 importer 2.0 — accuracy update

- Skin, hair and face fields: the Expansion Pak RAM image now sets the boot flag at 0x8004A050 that the hack's costume
  unpacker tests. Without it the base-7 appearance fields were read raw: dark-skinned wrestlers came out light,
  attires mixed skin sets, hand meshes were wrong in 10 attires. 231 of 316 attires corrected. General fix, no
  per-wrestler override. [Root cause](reports/hulkamania64-beta2/SKIN_PALETTE_ROOT_CAUSE.md).
- Taunts (slots 227–235): native No Mercy animations first, exact (444) then closest motion (235). The source animation
  on a stock carrier ("Angle 01" in 272 slots) is gone. Other moves unchanged.
  [Audit](reports/hulkamania64-beta2/TAUNT_MAPPING_AUDIT.md).
- New "Hulkamania 64 — Mevcut Güreşçileri Onar / Güncelle". Earlier imports are updated field by field: user edits
  are kept unless the user chooses to overwrite them. Every change is backed up, read back and can be rolled back.
  Also available as CLI `hulkamania-repair-preview` / `-apply`.
  [Repair](reports/hulkamania64-beta2/EXISTING_INSTALLATION_REPAIR.md).
- Arena notes now say plainly that Hulkamania arenas are not added in this version.
  [Blocker](reports/hulkamania64-beta2/ARENA_EXTRACTION_REPORT.md).
- Saturday Night and ECW conversions are byte-identical to the previous build.

## Hulkamania 64 Beta 2 wrestler import

- Rebuilt Hulkamania's Expansion Pak RAM image from the hack's own copy loops and resolved its runtime file routes.
- 79 of the 82 named Hulkamania wrestlers can now be selected and imported with their source model, costumes,
  portraits and moveset (reported as partial: entrance music is not converted yet). Road Warrior Animal, Brian Blair
  and Sherri remain unsupported. Arenas remain catalog-only. Not yet tested in game.
- Import reports no longer claim a verified conversion when nothing was converted.

## Hulkamania 64 Beta 2 selective catalog (preview)

- Added a versioned Hulkamania 64 - Beta 2 Release source adapter (`hulkamania_rom.cpp`, `hulkamania_source.cpp`).
  It accepts only the exact 64 MiB ROM (SHA-256 `5b6eeb41…f720`) in z64/v64/n64 order, reads its relocated file
  tables, its 217-entry runtime roster and its 16 arena names. It lists 82 named wrestlers and 16 arenas with
  persistent source-based IDs. Placeholders, edit slots, dummies and runtime-only records are not listed.
- Extended the importer GUI with Wrestlers/Arenas tabs, search, view filters, "Select compatible only",
  per-tab selection that survives tab switches, a source ROM browse button, an import review before any write,
  per-import JSON/TXT reports in `import-reports/`, and "open report" / "open output folder" buttons.
- Hulkamania content is catalog-only: model, costume and arena data depend on Expansion Pak hack code that is not
  reconstructed, so every entry is reported as unsupported and nothing is written. Bulk CLI imports skip the source.
  A staging-only moveset pilot (`ri_cli hulkamania-pilot`) converts 81 of 82 movesets for research.
- Added ROM-free CI tests for wrong fingerprints, byte orders, truncated files and untouched user folders.
  Findings are in the [ROM analysis](importer-research/hulkamania-beta2/ROM_ANALYSIS.md) and the
  [Turkish guide](docs/HULKAMANIA_64_BETA2.md).

## Saturday Night roster importer

- Generalized the `edb0ffa` Pillman pilot to the 58 named WCW Saturday Night Remastered USA v1.0 roster records.
  Each wrestler keeps a source-specific ID. Pillman retains his pilot ID.
- Added the portable Windows x64 graphical importer. It scans the installation’s ROM folder, supports individual and bulk
  selection, and reports conversion results. One Actions artifact contains the GUI, CLI, documentation and licenses.
- Added an automatic `SATURDAY NIGHT` select category. Shared select configuration is backed up before replacement.
  Repeated imports preserve installed wrestler folders and user edits, including folders moved by the player.
- Added one-session source model, animation and entrance-audio conversion with per-wrestler validation and diagnostics.
  Known stock packing limits and setup instructions are in the [Saturday Night guide](docs/SATURDAY_NIGHT.md).
