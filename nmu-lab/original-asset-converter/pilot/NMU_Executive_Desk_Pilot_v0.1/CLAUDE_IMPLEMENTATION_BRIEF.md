# M5.2.2 — Original Asset Converter / Desk Pilot

## Context and approved baseline
- M5.2.0 REAL-ROM VERIFIED / APPROVED, branch claude/quirky-bohr-9nsxch, documentation commit 8ce6fc72. Reference archive remains local, not in GitHub.
- Approved M5.1 R1 / Directing 0.7.0 baseline, existing 93 stories, M4R2/M4.5/M4.6 demos and save data must be preserved.
- Attached ZIP is entirely original geometry and textures. Read README, manifest and scene layout first. Included source validator passed 92 checks; it validates OBJ/PNG structure, not native conversion or engine behavior.
- Extracted native reference statistics, if needed for docs: Locker Room 30, Pool Hall 49, Hallway 10 unique texture/palette pairs. All CI4/clamp; counts from user manifests. Do not add extracted data into Git.

## Objective and order
1. **M5.2.2 converter first.** Reuse proven source code/writers (ri_wmmesh.cpp, rr_model.py, texture/palette tools, AKI_MESH_FORMAT_FINDINGS.md) after reading actual code. Implement a small standalone original OBJ/MTL/indexed PNG-to-AKI path, or adapt an existing one. Do not modify unrelated components.
2. Encode first models/desk_left_pedestal.obj (24 verts / 12 tris), then each of the other 6 parts separately. Do not encode the combined OBJ as a native part. Use explicit one-material-per-part, s8 geometry and palette checks. Fail on unsupported input, invalid indices, quantization errors, or missing textures. Do not invent native header/flag/vertex color values; identify from applicable existing writer and actual renderer code. If ambiguous, report what is unverified and the minimal safe diagnostic.
3. Decode original generated binary outputs with existing reader and compare counts, positions (exact for scale 6 candidate), triangle winding/index mapping, texel UV convention/quarter bias, palette entries/indices and opacity. Note any deliberate quantization or vertex-byte decision. Test with synthetic data and our supplied original files. No real ROM/native data upload. Never commit binary game assets.
4. **Gate:** report static converter results and exact files/candidate limitations. If reliable, propose a small M5.2.3 temporary loader smoke test rather than full room replacement. Do not claim game verification from static round-trip.
5. For loader (only after approval): choose proven M5.1 candidate carrier scene (Locker Room if safe) based on real mark/camera/collision/source. Reversible in-scene injection, no persistent ROM replacement, no writes to save or other stories. Use explicit asset-local world placement once, verify memory and resource budgets, validate inputs and restore original state on completion, abort and repeat. No collision/sit/break/prop interactions in initial pilot. No guessed ID. Source/scene safety guards must log actual state. Test first one part then all 7 pieces; if draw order or texture issue, isolate before progressing. Keep baseline unchanged. Use native scene placement and known stable cameras, safe actor paths, ambient audio and existing fixed 2-second closing shot standard. Test after cleanup and repeat, then ordinary match/normal Locker Room and M4R2 regression. Stop first crash: request log/crash report/dump as appropriate.
6. Keep CI and documentation clear: static vs real in-game, branch/commit, regression scope. User will run Windows game tests locally. Give direct GitHub release ZIP link only when a test-ready release exists. Do not merge main or start other milestones.

## Constraints
- 7 independent meshes. 24 source positions and 12 faces each, 168/84 total. Texture: 4 unique 64×64 CI4-target atlas/palette pairs, one texture per mesh. 16 opaque RGBA5551 candidates. Vertices authored on 6-unit grid; source coordinate system Y up, visitor +Z, owner −Z. Do not silently rotate or rescale.
- UV mapping: normal OBJ bottom-up V; target texel = (u×64, (1−v)×64), exact integer values before native bias. Texture atlas clamp. Preserve ordering and seam duplication.
- Documented limit ≤127 verts/mesh, ≤255 triangles/mesh; not a scene capacity guarantee. Combined OBJ is for editing/preview only.
- No persistent change to original locations, game, ROM, saves, existing Directing behavior; no native assets committed. New generator source/tests and technical docs only when converter scope allows.
- All visual previews are external Blender renders, not game evidence. Do not copy native furniture assets. This is a bounded, quota-conscious milestone; no manager/attire, SOUND, six-eight wrestlers, or full office until pilot validation.

Please implement only the converter phase now and report its source round-trip results. Wait for approval before the temporary runtime loader phase.
