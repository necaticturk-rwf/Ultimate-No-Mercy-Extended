# Ultimate No Mercy Extended changelog

## Revenge Broadcast Graphics · Windows x64 hotfix 0.2.1

- Accept a confirmed Arcade arena selection when the menu venue briefly disagrees.
- Check the installed DLL and NRM from the importer and log the VS hook’s first rejection on request.
- Upgrade and roll back the published v0.2.0 pair. The physical Windows acceptance test is pending.

## Revenge Broadcast Graphics · Windows x64 preview 0.2.0

- Add nameplate-backed singles VS graphics for six Revenge arenas and existing arena assignments.
- Upgrade the published 0.1.1 DLL and NRM in place and roll back to the previous pair.

## Revenge Nameplates · Windows x64 hotfix 0.1.1

- Fit each native caption line independently, including the WITH line, nickname and title. Preserve the source Havoc panel and Starrcade shading.
- Replay native graphics setup without drawing the stock plate. Handle early scene fades and the first tick before frame textures arrive.
- Add an in-place, reversible upgrade from the published 0.1.0 and opt-in observation logs. The reported physical Windows Titantron corruption remains open.
- See [Turkish upgrade instructions](docs/REVENGE_NAMEPLATES.md) and the [visual audit](reports/revenge-nameplates/V0_1_1_VISUAL_HOTFIX.md).

## Revenge arena entrance nameplates · Windows x64 preview 0.1.0

- Add the İsimlikler tab with verified previews, explicit installation, arena overrides and reversible transactions.
- Load six locally extracted Revenge profiles via a native 0.87.0 mod. Keep original No Mercy text and unassigned arena branding. No game EXE replacement.
- See the [Turkish guide](docs/REVENGE_NAMEPLATES.md) and [coverage](reports/revenge-nameplates/COMPATIBILITY_REPORT.md).

## ECW House Party SK v1.2 arenas · Windows x64 prerelease

- Added the Turkish Arenalar tab to the existing standalone importer. Seven selector slots have independent folder IDs, rendered model previews, explicit selection, batch review and undo.
- Converted ECW stage, entrance, ring and crowd assets against verified 0.87.0 WM2000 extra rows. Installation requires active WM2000 USA arenas. Collision, cameras, entrance paths and game menu photos remain inherited.
- Added installation locking, pack validation, staged publishing, SHA-256 ownership checks and transaction recovery. Arena operations leave wrestler and save files alone.
- See [installation and rollback](docs/ECW_HOUSE_PARTY_ARENAS.md) and [verification limits](reports/ecw-house-party-arenas/COMPATIBILITY_REPORT.md).

## Saturday Night roster importer

- Generalized the `edb0ffa` Pillman pilot to the 58 named WCW Saturday Night Remastered USA v1.0 roster records.
  Each wrestler keeps a source-specific ID. Pillman retains his pilot ID.
- Added the portable Windows x64 graphical importer. It scans the installation’s ROM folder, supports individual and bulk
  selection, and reports conversion results. One Actions artifact contains the GUI, CLI, documentation and licenses.
- Added an automatic `SATURDAY NIGHT` select category. Shared select configuration is backed up before replacement.
  Repeated imports preserve installed wrestler folders and user edits, including folders moved by the player.
- Added one-session source model, animation and entrance-audio conversion with per-wrestler validation and diagnostics.
  Known stock packing limits and setup instructions are in the [Saturday Night guide](docs/SATURDAY_NIGHT.md).
