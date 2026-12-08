# Ultimate No Mercy Extended changelog

## Saturday Night roster importer

- Generalized the `edb0ffa` Pillman pilot to the 58 named WCW Saturday Night Remastered USA v1.0 roster records.
  Each wrestler keeps a source-specific ID. Pillman retains his pilot ID.
- Added the portable Windows x64 graphical importer. It scans the installation’s ROM folder, supports individual and bulk
  selection, and reports conversion results. One Actions artifact contains the GUI, CLI, documentation and licenses.
- Added an automatic `SATURDAY NIGHT` select category. Shared select configuration is backed up before replacement.
  Repeated imports preserve installed wrestler folders and user edits, including folders moved by the player.
- Added one-session source model, animation and entrance-audio conversion with per-wrestler validation and diagnostics.
  Known stock packing limits and setup instructions are in the [Saturday Night guide](docs/SATURDAY_NIGHT.md).
