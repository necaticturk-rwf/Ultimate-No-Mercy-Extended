# Hulkamania 64 Beta 2 — arena extraction report

Date: 2026-12-22. Status: **Blocked**. No Hulkamania arena is installed by this release. The importer says so in the
arena list: each note starts with "Bu sürümde oyuna EKLENMEZ". The task's fallback rule applies: the wrestler corrections
ship now, and this report records the blocker.

## Why the two selected arenas did not appear

The importer has no arena converter for any source: SN, MNR and ECW never installed arenas either. A selected arena was
reported as `unsupported` and nothing was written. The user's import report confirms this ("Arena verisi ... aktarılmıyor").
Nothing was hidden or lost.

## What a No Mercy arena needs

- Game arenas come from the built-in WM2000/Revenge arena packs.
- The supported folder-arena format (`mod/arenas/README.txt`) only **reskins a base arena by pack file ID**. Collision,
  the number of parts and select previews cannot change.
- A real Hulkamania arena would need converted ring, entrance stage, crowd/set geometry, textures, collision, camera
  data and a select preview. None of these converters exists.

## Source evidence

| Measure | Result |
| --- | --- |
| Arena slots | 16 (names Source verified) |
| Slots 2–6 | use WrestleMania 2000's static venue tables |
| Slots 0, 1, 7–15 | use the hack's runtime (Expansion Pak) venue data |
| Hulkamania vs WM2000 files 1..5640 | 3009 same, 2412 different, 219 missing |
| Animation range 5641..10311 | 4306 same, 365 different |
| Files 10312..11776 | not present in Hulkamania |

Even for slots 2–6, many referenced files differ from WM2000, so "use the WM2000 arena" would not be the Hulkamania
arena. Reskinning a No Mercy arena from these files would need a verified mapping from each WM2000/Hulkamania venue part
to a No Mercy pack part. That mapping does not exist yet.

| Slot | Name | Source ID | Extraction | Geometry | Texture | Conversion | Registration | Runtime | Blocker |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | SNME | `hulkamania64_beta2_arena_00` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data; no arena converter |
| 1 | Prime Time | `hulkamania64_beta2_arena_01` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data; no arena converter |
| 2 | Royal Rumble | `hulkamania64_beta2_arena_02` | Partially (table found) | Unsupported | Unsupported | Unsupported | Not registered | Not tested | WM2000 static table; files differ; no converter |
| 3 | King of the Ring | `hulkamania64_beta2_arena_03` | Partially (table found) | Unsupported | Unsupported | Unsupported | Not registered | Not tested | same as 2 |
| 4 | Survivor Series | `hulkamania64_beta2_arena_04` | Partially (table found) | Unsupported | Unsupported | Unsupported | Not registered | Not tested | same as 2 |
| 5 | WrestleMania | `hulkamania64_beta2_arena_05` | Partially (table found) | Unsupported | Unsupported | Unsupported | Not registered | Not tested | same as 2 |
| 6 | SummerSlam | `hulkamania64_beta2_arena_06` | Partially (table found) | Unsupported | Unsupported | Unsupported | Not registered | Not tested | same as 2 |
| 7 | SUPERSTARS | `hulkamania64_beta2_arena_07` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 8 | Manhattan Center | `hulkamania64_beta2_arena_08` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 9 | WRESTLEMANIA IX | `hulkamania64_beta2_arena_09` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 10 | In Your House | `hulkamania64_beta2_arena_10` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data; no arena converter |
| 11 | SummerSlam 92 | `hulkamania64_beta2_arena_11` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 12 | Monday Night RAW | `hulkamania64_beta2_arena_12` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 13 | WRESTLEFEST | `hulkamania64_beta2_arena_13` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 14 | WRESTLEMANIA III | `hulkamania64_beta2_arena_14` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |
| 15 | WRESTLEMANIA VI | `hulkamania64_beta2_arena_15` | Unsupported | Unsupported | Unsupported | Unsupported | Not registered | Not tested | runtime venue data |

The stable IDs are fixed and will be reused when a converter exists. Existing WCW/ECW arenas and arena selection are
untouched: this release writes no arena file.

## Next steps (Planned, separate milestone)

1. Decode the runtime venue tables of SNME (0) and In Your House (10): part list, file IDs, camera block.
2. Map the venue parts to a No Mercy arena pack's parts (ring, apron, stage, crowd), with a collision-compatible base.
3. Build a reskin-level converter (textures only) first, then geometry if the folder-arena format is extended.
