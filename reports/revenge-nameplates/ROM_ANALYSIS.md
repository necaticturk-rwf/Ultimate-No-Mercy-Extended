# Entrance caption trace · 0.87.0 / USA

Direct reads of the authorized files, local normalization and hashes were used. Offsets below are for these releases only. No game assets are stored here.

| Image | Bytes | Header | Original SHA-256 | Normalized SHA-1 |
|---|---:|---|---|---|
| WCW-nWo.Revenge.U.z64 | 16777216 | 80371240 | 66c137d326565c6f31f992daba8f67c0aee7f025a142dd249d27019708014b60 | e1711a2511394b9357b5f1ac8ca5cc17bd674836 |
| WWF.No.Mercy.USA.Rev.A.n64 | 33554432 | 37804012 | 4ccd0a9ae43844d904bf0651c281173b8c7819ca31ba28c40e5e2810a81d5cac | 91cee3d096f4a76644d8b35b9aead6448909abd1 |

No Mercy has byte pairs swapped despite the extension. Its normalized SHA-256 is fc561fce443010b114cc8ea41226772b7b2a2d33055be163fad91ac9c3b096cb. The adapter reuses ri_roms.cpp byte-order detection, ZIP reader and RomFiles. The portable game has already materialized wwf.nomercy.us.z64.

## No Mercy Rev 1

ovl_b maps ROM 0x81210 to VA 0x80106760. See src/game/lifted.cpp in the port. init_scene_layer_bones allocates the layer lists. draw_scene_front_layer (0x801075DC) consumes the low byte of entrant_word (0x80106260), keeping the entrant slot above it and passing additional partner flags. draw_entrance_caption (0x80108038) selects a pointer at 0x801254AC + venue × 4. The 18-byte records end at a zero file number. Halfwords +0xA/+0xC of the terminal record locate text. The observed frame data is big-endian AKI TEX with a 16-entry RGBA5551 TLUT at +16 and packed CI4 pixels at +48.

| Venue | File IDs in draw order with TEX dimensions |
|---|---|
| 0 | 4674 64×64 three times, 4673 64×64 |
| 1 | 4679 128×32, 4678 64×64 |
| 2 | 467B 128×32, 467A 64×64 |
| 3 | 467C 96×32, 467D 128×32 |
| 4 | 467F 128×32 |
| 5 | 4681 128×32, 4680 64×64 |
| 6 | 4683 128×32 |
| 7 | 4686 128×32 horizontal frame, 4685 64×64 WWF mark |
| 8 | 4689 128×32, 4688 128×32 |
| 9 | 468C 128×32, 468B 64×64 |

Extra arenas share venue 7. The native single name appears at (270,195) for this frame. draw_entrance_caption_texts (0x80107D84) uses menu_text_picture and draw_text_picture_fitted, width 160, height 16 for the main line. Partner flags 0x100/0x200, title and nickname logic remain native. Font loading uses 0x8000A470, the table at 0x80045980 and mod/src/arena.c arena_font_tab. Venue 7 uses 4481. Style 0x30 normally, 0x500 on venue 4. Text uses the shared palette at 0x80045860. The caption level is timer-derived, including an initial 8-per-tick ramp. The scene may cut away before the nominal end and owns skip, camera and teardown. 0x80109DA8 is a separate request path.

## Revenge USA

The entrance overlay maps ROM 0x3C790 to 0x80090020. ROM 0x3FE50 selects a 52-byte scene record at 0x800C8E84 (ROM 0x755F4) using the source venue. State is at 0x800DB680, venue at 0x800DB688 and the +2 picture bank is loaded at 0x800DB69C. ROM 0x4BE20 calls 0x80095884 (ROM 0x41FF4). The routine consumes the entrance timer (0x800E7BEF) and two live text arguments. The +16 pointer at ROM 0x42060 leads to the following draw records. These references come from the live entrance path, independent of the selection preview.

| Slot | Show | List ROM | AKI bank hex | Subentries decimal | Target |
|---:|---|---|---|---|---:|
| 0 | Monday Nitro | 75518 | 3F | 18, 19, 20 | 10 |
| 1 | Souled Out | 75548 | 43 | 22, 23 | 14 |
| 2 | SuperBrawl | 7556C | 45 | 10 | 15 |
| 3 | Bash at the Beach | 75584 | 3D | 48 twice | 12 |
| 4 | Halloween Havoc | 755A8 | 47 | 22 | 11 |
| 5 | Starrcade | 755C0 | 41 | 24 twice | 16 |

Rows are 12 bytes, big endian. u16 subentry, u8 log2 width, u8 log2 height, signed halfword x and y, unsigned halfword displayed width and height. A zero index terminates the list. Apply relative placement around (160,200) and scale x by 1.5 in the 480-wide coordinate system. ROM 0x422BC uses the bank lookup at 0x800B64EC. 0x4273C loads an embedded TLUT from TEX +0x10 and CI4 data from +0x30. High nibble first. 0x42998 emits the quad. The database records exact tile sizes, rectangles and both raw and preview digests. Starrcade's first tile is 16×16 in the display list even though the referenced TEX is 64×64. ROM 0x42604 uses vertex shading and half alpha for its full-width band.

For slots 0, 1 and 5, alpha increases by 8 per tick through tick 31. The source fades after 128 through 144. Slot 2 flips, drops from tick 30 and bounces the name. Slot 3 slides mirrored palms and raises text. Slot 4 rotates and moves the mark from the right before the name slides in. See motion.h for timer equations. ROM 0x42C78 selects 0x500 for Nitro, 8 otherwise, and uses 0x8000 on the primary string style. 0x42C98 sets primitive alpha, 0x42CBC sets environment 0xFFFFFF00. 0x800B600C supplies text pictures. The single line at 0x42DB0 is fitted to 192×24 about (240,202), with separate partner offsets and heights. Source glyphs, final text palette and rasterization have not been ported. Source runtime video was unavailable. Verification uses ROM control flow, decoded layers and actual target frames.

## Release-specific integration

The shipped 0.87.0 executable SHA-256 is 0f525303ba8b23db7f2afbb52ca5c83534b971a8d585b12994b86dcffb5adf9b. First-run mod_syms.bin SHA-256 is 4ca1f822d07fe57fe619a0de0eacd40bd559f1c7662671b186923e59da44eb78. Direct caption hooks did not fire in this optimized build. The native extension uses queue_frame_draw_passes (0x80002730). The observed scene pointer at 0x80133AB0 alternates between 0x8015CDA8 and 0x80164DA8. The hook checks bounds, complete caption signature, count and text preamble before redirecting the background and relocating text vertices. It reuses the native text display list and keeps two private graphics buffers. Missing or invalid data leaves the list unmodified.

mod/gen/arenas.py reserves 13 for RAW IS WAR WM 2000. The 0.87.0 nomercy_arcade section's arena reader at +0x11FF18 reads a_in at +0x3973E0. Zero means the venue byte, otherwise add 9. The folder array at +0x3973E8 has 36-byte records. Folder index is arena minus 23. The reader checks the folder count at +0x175B0C and opt-in metadata before inheritance. Runtime offsets are version-specific. Other mods that relocate or replace these structures require a separate audit.
