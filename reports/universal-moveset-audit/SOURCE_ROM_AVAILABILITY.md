# Source ROM availability (Phase 1, 2026-12-24)

Checked against the private release assets of `necaticturk-rwf/VPW-ROM-Data` and the fingerprints the importer accepts
(`ri_roms.cpp`, `project-memory/ROM_ADAPTERS.md`). Every ROM was downloaded only into the session's temporary scratch folder.
None is in this repository or in any artifact.

| Source | Release asset | SHA-256 (big-endian) | Adapter accepts it | Audit |
| --- | --- | --- | --- | --- |
| WWF No Mercy USA Rev 1 (target) | `nomercy-rev1` | `4ccd0a9a…5cac` | yes (target and packer reference) | used |
| WCW Saturday Night Remastered USA v1.0 | `wcw-saturday-night-v1` | `53e9f548…063d` | yes | **audited, real ROM** |
| ECW House Party Mixtape SK Edition USA v1.2 | `ecw-house-party-sk-v1.2` | `817bbb62…b901` | yes | **audited, real ROM** |
| Hulkamania 64 Beta 2 | `hulkamania64-beta2` | `5b6eeb41…f720` | yes | **audited, real ROM** |
| Monday Night Raw 1.1 | **not in the private repository** | expected `89bb8a56…89db` | — | **Blocked** |

Other assets in the private repository (`WCW-nWo.Revenge.U`, `WWF.WrestleMania.2000.USA`, `Virtual.Pro.Wrestling.64.Deluxe`)
are not sources of this milestone.

## Monday Night Raw: what is blocked

- No real-ROM move table for its 67 records: no per-slot audit, no corrected mappings, no repair preview.
- The converter is shared (`WmHackMoveConverter`). A Monday Night Raw source therefore receives the same general corrections
  as the other three sources once its ROM is available, but **no Monday Night Raw result is claimed here**.
- Needed: the authorised Monday Night Raw 1.1 ROM with the fingerprint above, added to the private repository's releases.

## Supported versus installed records

| Source | Supported by the importer (installable) | Reported installed by the user |
| --- | ---: | ---: |
| Saturday Night | 58 | 58 |
| Monday Night Raw | 67 | 67 |
| ECW House Party | 64 | 64 |
| Hulkamania 64 Beta 2 | 79 | 34 |

These are records (stable IDs), not unique people. Alternative gimmicks of one person are separate records with their own
movesets; the audit treats every record separately.
