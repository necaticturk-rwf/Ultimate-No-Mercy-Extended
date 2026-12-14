# Ultimate No Mercy Extended changelog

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
