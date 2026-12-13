# Roadmap

Nothing below is implied to exist. Each item needs its own audit of the current Ultimate No Mercy features first: do not
rebuild what the 0.87.0 baseline already has. Each new source needs its own technical research and a verified adapter.

## Near term (Hulkamania 64 Beta 2 continuation)

1. **Blocked.** Reconstruct the Expansion Pak hook bodies used by select/costume and match model loading (starting
   with 0x8041E9D0), then capture real Hulkamania models, costumes and portraits.
2. **Planned.** Enable the moveset conversion together with real models (no folder without a real model).
3. **Planned.** Verify a stance-6 mapping (Sherri) before enabling her moveset.
4. **Blocked.** Resolve arena tables. Arenas 2–6 use WrestleMania 2000 venue tables; the others use runtime data.
   Decide the achievable level: Full / Geometry+Texture / Texture-only / Partial.
5. **Planned.** Add GUI rollback of a whole import session from its report (only files that session created).
6. **Planned.** Run Windows user tests and in-game tests of the selective importer.

## Content import

Planned / ideas:

- Modular AKI Content Importer (extension of the current importer)
- Selective Wrestler Importer: Partially supported (Saturday Night, MNR, ECW install; Hulkamania catalog only)
- Selective Arena Importer: Implemented as a catalog for Hulkamania; no arena install yet
- Championship Belt Importer
- Custom Model, Texture and Attire Import
- Moveset Import
- Animation Import
- Entrance Music Import and Entrance Video Import

## Source families (none assumed supported unless listed in ROM_ADAPTERS.md)

- WWF WrestleMania 2000, WWF No Mercy, WCW/nWo Revenge, WCW vs nWo World Tour
- Virtual Pro Wrestling 64, Virtual Pro Wrestling 2, VPW2 Freem Edition
- Hulkamania 64, WCW Saturday Night Remastered, Monday Night Raw, ECW House Party
- Other AKI ROM hacks

## Gameplay and presentation

- Expandable roster
- Independent arenas
- Independent championship belts
- Custom entrance nameplates
- Custom broadcast graphics
- Expert CPU vs CPU spectator mode
- Advanced multi-man match types
- Six-man and eight-man tag team
- Extended Battle Royal and Royal Rumble
- Survivor Series enhancements

## Story and universe

- Advanced JSON Story Mode
- Custom cutscenes and camera controls (NMU Cutscene Lab is a separate track)
- Custom animations
- Story Mode tools
- VPW2 Universe external application integration
- Persistent roster IDs and arena IDs
- Match result exchange
- Championship history integration
