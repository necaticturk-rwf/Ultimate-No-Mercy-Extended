# Regression test report (Phase 1, 2026-12-24)

Phase 1 is read-only and adds one read-only function (`WmHackMoveConverter::move_index`). No import output changes.

| Check | Environment | Result |
| --- | --- | --- |
| `move_index()` compiles with the engine | Linux (g++) | Build verified |
| Move index dumped from the three real source ROMs | Linux, real ROMs | 2,875 target moves each; identical target part across sources |
| Saturday Night 58 and ECW 64 imported with the current converter | Linux, real ROMs | 122 records, all with conversion reports |
| Audit over 201 records (SN, ECW, Hulkamania) | Linux | 38,262 slot rows; every class is the converter's own value |
| User installations | — | not read, not changed |
| Windows build | — | not run (no product change in Phase 1) |

Phase 2 and 3 add byte-identity checks:
- every Tier A row unchanged;
- legacy outputs reproducible for the three-way repair;
- no invalid move ID;
- every packed moveset round-trips through the stock packer.

The Windows-native suites of 2.0.1 are extended for the new repair.
