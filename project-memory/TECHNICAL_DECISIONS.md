# Technical decisions

Each entry: date, decision, reason, consequences.

## 2026-12-22 — Hulkamania repair by regenerating the earlier build's output

**Decision.** User edits are told apart from importer values by regenerating, per wrestler, both this build's output
and the earlier build's output (legacy switches `set_legacy_image`, `WM_HACK_LEGACY_TAUNTS`). Then each installed
file or field is compared with both: new → current, old → update, other → conflict (kept unless overwrite). The
roster polish transaction is reused (journal kind `hulkamania_repair`). No separate repair engine.

**Reason.** Model files have content-hash names and wrestler.json carries no per-field provenance. Regeneration is the
only exact way to know what the importer wrote. The polish transaction already provides backups, read-back,
automatic rollback, recovery and the GUI rollback.

## 2026-12-22 — Hulkamania taunts: native No Mercy animations first

**Decision.** For slots 227–235, an exact native animation, else the closest native motion of the same kind. Own source
animations on a stock carrier are only the last fallback. Character-specific manual picks are reserved for slots where
both fail; none did.

**Reason.** The carrier ("Angle 01") is what players see whenever own animations do not play. Native animations play
regardless of the move library state.

## 2026-12-13 — Hulkamania 64 Beta 2 is a separate, versioned adapter

**Decision.** `HulkamaniaBeta2Rom` implements `WmHackRom` from verified Hulkamania offsets. It is not a WrestleMania 2000
or Monday Night Raw adapter with a different hash.

**Reason.**
- Hulkamania moves the primary file table to 0x03FA0000.
- It adds two relocation tables and runtime routes.
- It replaces the 0x4C-entry roster with a 0xD9-entry runtime table.

## 2026-12-13 — Catalog-only until real models exist

**Decision.** Hulkamania wrestlers and arenas are listed as `unsupported` / `importable=false`. `write()` refuses.

**Reason.**
- Model and costume capture needs Expansion Pak code that is not reconstructed.
- The user's rules forbid placeholder models or movesets.
- A moveset-only folder would show a wrong model.

**Consequence.** Import review and reports work, but no folder is written. The moveset pilot exists only in staging
(`ri_cli hulkamania-pilot`).

## 2026-12-13 — Explicit-selection-only sources

**Decision.** `SourceAdapter::explicit_selection_only()` is true for Hulkamania. Bulk CLI imports with no IDs skip it.

**Reason.** Adding the ROM to `roms/` must never import a whole roster.

## 2026-12-13 — Runtime roster table in the RAM image

**Decision.** `ram_image()` builds the 0xD9-entry table at 0x80400000.
- Entries 0–0x4B point at the static records. This is Inferred from the ordinals.
- Entries 0x4C–0xD8 point at 0x80402004 + 0x40·i. This is verified from the boot loop.

All other Expansion Pak words are MIPS `break`.

**Reason.** Unreconstructed code must stop the emulation instead of producing wrong data.

## 2026-12-13 — Persistent IDs from source ID, not name

**Decision.** Wrestler IDs are `hulkamania64_beta2_<source id>`; arena IDs are `hulkamania64_beta2_arena_<slot>`.
Same-name wrestlers from other collections are shown as variants and kept.

## 2026-12-13 — Shared arena data model in the importer

**Decision.**
- `importer::Arena` and `Scan.arenas` were added to the existing `roster_import` layer.
- Already-imported detection reads `arenas/*/arena.json` `id` fields.
- No new arena engine was added.

**Reason.** The UNM arena folder format is `arenas/<folder>/arena.json` + `label.bin` + `files/XXXX.bin`. Hulkamania
cannot install arenas yet, so only catalog and detection are needed.

## 2026-12-13 — Import review and per-import reports

**Decision.** `review_import()` produces the summary shown before any write. `save_import_report()` writes
`<game>/import-reports/import-<stamp>.json` and `.txt` after every GUI import.

**Note on disk estimate.** The estimate averages existing imported folders that have a `conversion.json`. It is labelled
as an estimate.

## Earlier decisions (from previous branches, summarised)

- Standalone importer writes folder wrestlers (`wrestlers/Other/<collection>/`).
  - Each has `wrestler.json`, `moves.json`, models, portraits, entrance audio and `conversion.json`.
  - The game EXE is unchanged.
- Installation is transactional:
  - `StagedFolder` + `MoveFileExW` publish;
  - `.unm-roster-import.lock`;
  - existing IDs are skipped;
  - `select_pages.json` is backed up before an append.
  - The stock limits are 9 entries per page and 32 named pages.
- Two move profiles:
  - Original ROM Accurate (default);
  - Enhanced Wrestler Authenticity (opt-in, with confirmation).
- The combined polish preview applies only previewed changes, with backups.

## 2026-12-23 — Importer 2.0.1: test hooks in the product, diagnostics location

- **Decision:** the shipped importer contains test-only switches, so the Windows CI can drive the real packaged exe
  without ROM data. They are never set in normal use. Each is documented in REPAIR_CRASH_2_0_1.md.
  - `--fixture` (CLI) and `UNM_IMPORTER_TEST_REPAIR_FIXTURE` (window) read regenerated outputs from a synthetic folder.
  - `UNM_IMPORTER_TEST_FAIL_AFTER_FILES` and `UNM_IMPORTER_TEST_EXIT_AFTER_FILES` fail the apply, or end the process,
    in the middle of an update.
  - Alternative considered: a separate test exe. Rejected: it would not test the packaged files, which is what failed.
- **Decision:** diagnostics go to `<game>\import-reports\diagnostics\<kind>-<timestamp>.log`.
  - Each line is flushed with `fflush`, so the log survives the process ending.
  - With no game folder known, the crash note goes to `importer-crash.log` beside the exe.
  - Logs hold no ROM bytes, credentials or personal data beyond the user's own game path.
- **Decision:** the window's preview text is built by a pure function (`preview_text.cpp`) with non-throwing reads, and
  `dispatch()` catches every exception. A report shape the text does not expect must never end the process again.

