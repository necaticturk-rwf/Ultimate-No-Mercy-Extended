# Hulkamania 64 Beta 2 — skin tone root cause

Date: 2026-12-22. Status: **Source verified** (traced in the hack's own code with the importer's MIPS interpreter),
fix **Implemented** and **Asset-verified** on all 316 attires. In game: **Awaiting physical Windows gameplay validation**.

## Symptom

Junkyard Dog, Tony Atlas and Rocky Johnson were converted with white skin in every attire. Adrian Adonis was darker in
attires 1–3 than in attire 4. The audit then showed that 231 of 316 attires had the wrong skin set. For most wrestlers
the error was simply less visible: one light set taken for another.

## Candidates checked

| Candidate | Result |
| --- | --- |
| Wrong source palette selection | **Effect, not cause.** The palette table (0x80046538 [1112..1116] → files 4370–4374; 0x80046544 → 4318–4322; 0x80046550) is indexed by the participant's skin field; the field was wrong. |
| CI4/CI8 interpretation, RGBA5551 conversion | Correct. The same palette file converts to the same colours. The colours of the selected file were right; the file was the wrong one. |
| Palette index mapping, material assignment, body-part texture association | Correct. Part ↔ texture/palette pairs match the source descriptor in every attire (20 parts, face with texture and palette). |
| Vertex colours / texture modulation | Not involved. The meshes are unchanged except the hand/forearm parts below. |
| Default No Mercy skin fallback | Not involved. The palettes come from the source ROM. |
| "Looks" byte 9 as the skin field | Ruled out: overriding it changed nothing (`SKIN_OVERRIDE` probe). |
| **Expansion Pak boot state** | **Cause.** See below. |

## Cause

The hack's boot routine (main 0x8004A190) copies ROM 0x1FC0000..+0xEA40 to 0x8045E000, calls 0x8045F700 (save/flash
set-up) and then **sets the word at 0x8004A050 to 1** (0x8004A1F4..0x8004A1FC). Every costume pack/unpack hook tests
that word (`lw t9,-0x5FB0(t9)` at 0x80049FA4, 0x8004A094, 0x8004A0B8 and 0x8004A224):

- the **packer** always encodes the skin, hair and face fields (s[1], s[0x0A], s[0x1B], s[0x27]) in base 7 (0x8043ED68);
- with the word clear, the **unpacker** skips the matching decoder at 0x8045EE00 and reads the raw code.

The importer rebuilt the Expansion Pak RAM image but did not run that last boot step, so the word stayed 0. The skin
field was decoded as `code & 7`; values of 5 and above are clamped to 0 by 0x8001A7C8. Junkyard Dog's code 5 therefore
became 0, the lightest set. Hair, face and hand fields were scrambled the same way. That explains the hand/forearm mesh
changes in 10 attires (Undertaker, Texas Tornado, Paul Orndorff).

## Fix (general, no per-wrestler override)

`tools/romimport/native/hulkamania_rom.cpp`, `ram_image()`: set the word at 0x8004A050 to 1, exactly as the boot
routine does. No wrestler is special-cased and no colour is edited.

Verification:

- Junkyard Dog decodes skin set 3, and Junkyard Dog, Tony Atlas and Rocky Johnson load the dark palettes 4321/4373.
- Hogan and Warrior load 4320/4372 (tanned). Adonis loads 4318/4370 (light) in all four attires.
- Portraits match the expected appearance: dark skin for the three, light skin with blond hair for Adonis in attires
  1–3 and black hair in attire 4.

All 79 wrestlers were regenerated. Each now uses a single skin set across his four attires. Before the fix, 16
wrestlers mixed skin sets between attires. Details: [WRESTLER_APPEARANCE_AUDIT.md](WRESTLER_APPEARANCE_AUDIT.md).

## Other adapters (for the Universal Wrestler Accuracy Audit)

- **Saturday Night Remastered, Monday Night Raw, ECW House Party:** no Expansion Pak boot flag. Their costume decoding
  goes through the stock WM2000/Revenge code paths, and their converted output is byte-identical before and after this
  change ([REGRESSION_TEST_REPORT.md](REGRESSION_TEST_REPORT.md)). This fault cannot occur there in the same form.
- What carries over: any source whose boot code sets state that the importer's RAM image does not reproduce can decode
  appearance fields wrongly without failing a structural check. The universal audit should compare the source loader's
  decoded fields with a boot-complete image for every adapter.
- The **own-animation / move-library check** concern (see [TAUNT_MAPPING_AUDIT.md](TAUNT_MAPPING_AUDIT.md)) applies to
  every adapter that writes own animations (SN, MNR, ECW): if the library check fails in a user's installation, those
  slots show their stock carrier. To be checked in the universal audit, with the game log.
- Reusable tools (cloud staging): the `DUMP_PAL` per-part palette capture, the old/new skin-set comparison
  (`audit.py`), the taunt statistics (`taunts.py`) and the repair scenario runner (`scen.py`). They work from any
  adapter's staging output.
