# User customization protection (design for Phase 3, 2026-12-24)

**Status: Planned.** Phase 1 read no user installation and changed nothing.

The moveset and taunt repair reuses the Hulkamania 2.0.1 repair architecture. That architecture was verified on the Windows
runner (72/72 repair checks, 14/14 window checks) and accepted by the user in game.

## How a user edit is told apart from importer output

For each installed record, the repair regenerates both:
- the output of the build that installed it (the legacy fix flags of each profile);
- the corrected output.

Then each `moves.json` slot, `records` entry and `moves/movex.json` entry is compared:

| Installed value equals | Action |
| --- | --- |
| the corrected output | nothing to do |
| the earlier importer output | proposed update |
| neither | **user customization: kept**, shown as a conflict; overwritten only if the user ticks it |

## Never touched by a moveset repair

- stable IDs, names, short names, nicknames, statistics, abilities, AI fields and stance;
- models, textures, palettes, portraits and costumes, including the Hulkamania skin corrections;
- entrance music, Titantron videos, saves, Story Mode, arenas, championships, `select_pages.json` and other settings;
- `wrestler.override.json`: it is read. If it overrides `moveset` or `moves`, the preview says the correction would not
  appear and offers no automatic change.

Only `moves.json`, `moves/movex.json` and the own animation files the corrected mapping needs are written. A field-level
merge keeps every slot the user changed. Old unreferenced animation files are left in place, as in 2.0, because nothing is
deleted without approval.

## Transaction

The transaction is the same as the roster polish and Hulkamania repair:
- read-only preview;
- staging in `%TEMP%`;
- backup in `.unm-roster-polish-backups`;
- journal, write, read-back and complete marker;
- automatic rollback on failure, and recovery of an interrupted run;
- an idempotent repeat;
- the GUI's "Son rötuşu geri al";
- diagnostics in `import-reports\diagnostics\`, with the defensive preview text from 2.0.1.
