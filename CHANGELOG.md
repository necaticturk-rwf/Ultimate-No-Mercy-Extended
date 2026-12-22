# Ultimate No Mercy Extended changelog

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
