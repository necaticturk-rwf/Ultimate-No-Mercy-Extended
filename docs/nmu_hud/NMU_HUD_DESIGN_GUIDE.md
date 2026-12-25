# Recent Form design guide

![1920 × 1080 design mockup on a synthetic arena](mockup_1920x1080.png)

The reference is a broadcast lower third with a machined silhouette, cold brushed
steel, recessed slots, a red centre wedge and a small silver logo insert. The arena
is an illustration. No gameplay image or broadcast feed was used.

![Placement, result skins and anchors](placement.png)

| Layer | Specification |
|---|---|
| Panel | 1600×220 RGBA at (160,806) in a 1920×1080 picture. Bottom margin 54. [Transparent composite](recent_form.png). |
| Header | Barlow Condensed Bold. Fixed title, trim and logo on [the bare plate](../../exe/WWFNoMercyRecomp/assets/nmu_hud/plate.png). |
| Branding | Unmodified [1536×1024 PNG](../../tools/nmu_hud/art/nmu_logo.png) from the owner, SHA-256 `5c24a661bca72237f377812a3a0b4ac3f0ae8470e928f15a12108d5343358513`. Uniform 111×74 placement at (38,3), using source alpha. |
| Names and record | Roboto Condensed Bold, 55 and 31 px, anchors x=46 and 1554. Keep the centre clear. |
| Results | Five 60×74 skins per side, x=433 or 843, pitch 66, y=97. Dynamic 44 px letters. Read both sides left to right. |
| Palette | Black #0A0A0A, charcoal #151515, gunmetal #26282C, steel #343840. Red #C40000, highlight #E11A1A, dark red #5A0A0A. Text #F2F2F2, #C8C8C8 and muted #8A8A8A. |
| Entry | 250 ms cubic ease-out over 32 design pixels with opacity rising from zero. Immediate dismissal. |

W uses red, L steel, D medium grey, NC muted dark red. Leave missing positions
empty. The letters distinguish the states independently of colour.

## Rebuild the artwork

Use Python 3 with Pillow (FreeType variable fonts) and NumPy. From the repository
root, after building the test executable as described in [the test plan](NMU_HUD_TEST_PLAN.md), run

```sh
python3 tools/nmu_hud/export.py
/tmp/nmu_test exe/WWFNoMercyRecomp/assets/nmu_hud docs/nmu_hud/recent_form.png
python3 -B tools/nmu_hud/previews.py
```

The first script exports only static assets, using seeded noise and polygon masks.
The second command invokes the actual C++ compositor with the sample data. The
last script places that composite on the mockup and makes the placement guide.
Only the contents of `assets/nmu_hud` go into the integrated game.

Font sources in `tools/nmu_hud/art` are [Barlow Condensed](https://github.com/google/fonts/tree/main/ofl/barlowcondensed)
and [Roboto Condensed](https://github.com/google/fonts/tree/main/ofl/robotocondensed)
from Google Fonts. RobotoCondensed.ttf is the variable font at weight 700 during
export. Both SIL Open Font License 1.1 notices ship in `assets/nmu_hud`. Keep both
notices when redistributing. The NMU brand artwork remains the supplied original.
