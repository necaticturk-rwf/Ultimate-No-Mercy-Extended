# Runtime carrier investigation (Phase 1, 2026-12-24)

## The question

The importer gives a source move with no identical No Mercy animation an **own animation**. The source animation is copied into
`moves/` and declared in `moves/movex.json`. `moves.json` names it as `own:<name>` and plays it on a stock No Mercy move,
the **carrier**, which supplies the record (damage, timing). When the own animation runs, the carrier is not seen. When it does
not run, the carrier's own animation plays instead. The user saw Kurt Angle's kneeling taunt ("Angle 01", move 14160) on many
wrestlers.

## Static trace (Source verified)

| Step | Code | Finding |
| --- | --- | --- |
| Folder load | `arcade_wrestlers.cpp` `read_files` → `read_own_moves` (movex.json) → `read_slots` (moves.json) | An error in movex.json drops **all** own moves of that wrestler (log: `moves\movex.json …: no moves of his own`). An `own:` name that is not found keeps the packed carrier for that slot (log: `moves.json names N moves no built-in or folder library has yet`). |
| Library check | `mod/src/movex.c` `lib_ok()` | Own moves are numbered after the built-in libraries. If the exe's first library count or stamp differs from the mod's (`MOVELIB_N`, `MOVELIB_STAMP`), **every library and own move is switched off** (log: `[moves] the mod's built-in move library has … no library moves`). The exe falls back to shipped numbers when Revenge's library file is missing (`move_library_numbers_only`, log line `its N moves' numbers kept from …`). |
| Match unpack | `movex.c` `movex_post` → `lib_on` → `lib_put` → `put_file` | Sets `mx_file[slot][entry]` for every entry whose list names an own move (requires the shipping build's `-DARCADE_MOVEX`, set in `build_mod.ps1`). |
| File numbers | `arcade_wrestlers.cpp` `move_own` | A wrestler's own animations get numbers from the shared pool. If none are free: log `[moves] …: no game file numbers free … played with its No Mercy move's`. Imported wrestlers need 60–168 files each (median: SN 118, ECW 83, Hulkamania 128), which is small next to the pool. |
| Taunt playback | `lifted.cpp` `wrestler_state_27_taunt` | Calls `start_moveset_entry(record, slot, 0xE3..0xEB)` (sets the entry at +0x308) and then `move_animation(record, 0)`. |
| Animation choice | `hooks_recomp.c`: `func_80130878` → `movex_anim` | Returns `mx_file[owner][entry]` when set, else the move's stock file. |

**Conclusion of the static trace:**
- The taunt path, like the grapple path, does support own animations.
- No code path was found that skips own animations for taunts only.
- The carrier the user saw is therefore explained by one of the logged runtime conditions above: a library check mismatch, a
  rejected movex.json, or no free file numbers.
- Which of them applies in the user's installation is **Unknown**. Wine does not run in this environment, and no full-game
  build or run was made.

## Evidence needed (no development tools)

The game writes `NoMercyRecompiled.log` to `%LOCALAPPDATA%\NoMercyRecompiled\`, or to the game folder when `portable.txt` is
present. One match with an imported wrestler is enough. The lines `[moves]` and `[wrestlers]` answer the question:

| Log line | Meaning |
| --- | --- |
| `… N moves of his own (moves\movex.json) …` | own moves loaded for that wrestler |
| `[moves] numbers: <folder>'s own moves: …` | own animations were given numbers in a match (they play) |
| `[moves] the mod's built-in move library has … no library moves` | library check failed: **no own move plays anywhere** |
| `moves\movex.json … no moves of his own` | that wrestler's own moves were rejected |
| `no game file numbers free` | pool exhausted in that match |

## Exposure (how much depends on own animations)

From the per-slot audit (`UNIVERSAL_MOVESET_AUDIT.md`):

| Source | Primary slots on a carrier | In-match taunt slots (227–235) on a carrier | of them "Angle 01" | Entrance slots (224–226) on a carrier | Special (finisher) slots on a carrier |
| --- | ---: | ---: | ---: | ---: | ---: |
| Saturday Night | 3,013 | 391 of 522 | 194 | 162 of 174 | 205 |
| ECW House Party | 2,285 | 167 of 576 | 22 | 163 of 192 | 112 |
| Hulkamania 64 Beta 2 (2.0 mapping) | 3,876 | 0 of 711 | 0 | 192 of 237 | 194 |

- The most common non-taunt carriers are Austin Punch, Stomp, Chyna Handspring Elbow, Elbow Drop 01, Doomsday Device and
  Super Back Drop.
- If own animations fail, these generic moves replace many different source moves.
- The carrier is also what stock Edit Mode always shows. This is a separate, known limitation: Edit Mode cannot show own
  animations.

## Safest verified approach

1. Taunts:
   - use No Mercy's own animations first: an identical one, else the closest by motion.
   - This is the Hulkamania 2.0 method, which the user accepted in game. It plays whatever the library state is.
   - It is not yet applied to Saturday Night, Monday Night Raw or ECW.
2. Other moves:
   - keep a working own animation (Tier B).
   - Choose its carrier as the closest compatible No Mercy motion instead of the first ranked one. Edit Mode and any fallback
     then show a similar move.
   - Whether own animations run in the user's installation decides if more Tier B moves must become native substitutes. That
     waits for the log.

No engine change is proposed.

## Log analysis, prepared (Phase 2)

`tools/romimport/audit/movelog_check.py <NoMercyRecompiled.log>` reads the game's own `[moves]` and `[wrestlers]` lines
(formats from `arcade_wrestlers.cpp` and `movex.c` note 7). It prints one of these verdicts:
- own animations off everywhere: library mismatch, or no library at all;
- per-folder `movex.json` rejected;
- own move names not found;
- file-number pool exhausted;
- own animations numbered in a match (they play);
- no evidence.

It has a self-test (`--selftest`, synthetic lines, passes).

The static trace also found a fourth candidate, besides the three listed above:
- Without WCW/nWo Revenge content (`content\movelib_revenge.bin`), the exe falls back to the shipped library numbers
  (`firstrun\romimport\handlers\revenge\library_index.json`).
- If that fallback also fails, the exe logs `no built-in library moves`, and its library count is 0. The mod's `lib_ok()`
  then fails as well, and no own move of any wrestler plays.

**Which one applies to the user is still Unknown. No fix is claimed.** The smallest correction for each case is proposed
only once the log shows it.
