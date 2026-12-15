# ROM adapters

## Revenge USA

Use the original 16 MiB image and existing ri_roms.cpp byte-order normalization. Verify both normalized hashes, read the six entrance scene lists, extract complete CI4 TEX records including their TLUTs and validate each profile digest. [Source catalog](../reports/revenge-nameplates/NAMEPLATE_DATABASE.json). WM2000 arena content remains independent.

## ECW House Party

Keep ECW’s exact 1.2 bank profile and EcwHousePartyRom. Pass ECW RomFiles and the verified overlay to wm_venue. Resolve WM target files by installed symbols. See [ROM evidence](../reports/ecw-house-party-arenas/ROM_ANALYSIS.md) and [metadata](../reports/ecw-house-party-arenas/ARENA_DATABASE.json).
