NMU DIRECTING - MILESTONE 1
===========================

An add-on mod for Ultimate No Mercy 0.87.0 (Windows). It adds three directing commands to Story Mode, written in the
story JSON you already use:

  POS   put a wrestler at any x, y, z position with any facing
  FACE  turn a wrestler to any facing
  CAM   a fixed camera at any eye position, looking at any point

Stories without these commands play exactly as before. The game program and the main mod are not changed: the add-on
is one extra file the game loads from its mods folder.

STATUS: built and checked automatically on GitHub (both 0.87.0 story compilers, the add-on's code on the demo's
compiled commands, 93 existing stories unchanged). NOT YET SEEN IN THE GAME. Nothing here is verified in-game until
you have played the demo.


1. INSTALL (Windows)
--------------------

1. Unzip NMU-Directing-M1.zip into your Ultimate No Mercy folder (the folder with "Ultimate No Mercy.exe").
2. Double-click "1 - Install NMU Directing.bat".
   It copies two files:
     assets\mods\nmu_directing.nrm         the add-on (the game copies it into its mods folder when it starts)
     stories\nmu_m1_directing_demo.json    the demo story
   Nothing else is touched: no save, no setting, no story of yours.

To remove:
  "2 - Remove the add-on only.bat"   the demo stays and plays its fallback (the game's own marks and shots)
  "3 - Remove everything.bat"        the add-on and the demo story


2. TEST IN THE GAME (about 10 minutes, record with OBS if you like)
-------------------------------------------------------------------

T1  Start the game. It should start as usual.
T2  Play one of your own existing stories for a minute. It should play as before.
T3  Story Mode -> "NMU M1 DIRECTING DEMO" (pick any wrestler). Each speech bubble starts with a code (M1-1 ... M1-6).
    What the add-on should do:
      M1-1  wide shot from the front and above. Vince in the middle at the back, facing the camera; Austin left and
            The Rock right, both facing Vince; Chyna behind Austin, facing The Rock.
      M1-2  close shot of Vince, from in front of him.
      M1-3  over Vince's shoulder onto Austin; after his line Austin turns his back on Vince.
      M1-4  low shot looking up at The Rock.
      M1-5  from behind Chyna toward The Rock.
      M1-6  high wide shot of all four.
    Without the add-on the same story shows the four on the ring's ordinary spots with the game's own shots.
T4  (optional) Run "2 - Remove the add-on only.bat", play the demo again, then "1 - Install NMU Directing.bat".

Afterwards please send:
  * the recording, or a few words per code (M1-1 ... M1-6): right place? right facing? right camera?
  * the game's log file NoMercyRecompiled.log (in %LOCALAPPDATA%\NoMercyRecompiled, or in the game folder if you
    use portable.txt). It shows whether the add-on loaded. It may contain your Windows user name in folder paths.


3. COMMAND REFERENCE (exact)
----------------------------

Every directing command is a run of "raw" steps, each 8 hex digits:

  header   7E00cc00     cc = 01 POS, 02 CAM, 03 FACE
  value    7C00dddd     plus  dddd (the four digits are read as a DECIMAL number, 0000-9999)
           7D00dddd     minus dddd

  POS   7E000100, x, y, z, facing          (5 raw steps)  right after an actor step
  FACE  7E000300, facing                   (2 raw steps)  right after an actor step
  CAM   7E000200, ex, ey, ez, lx, ly, lz   (7 raw steps)  right after a camera step

Examples:
  -110   ->  {"raw": "7D000110"}
  90     ->  {"raw": "7C000090"}
  135    ->  {"raw": "7C000135"}

  {"who": "stv", "do": "stand", "at": 2},
  {"raw": "7E000100"}, {"raw": "7D000110"}, {"raw": "7C000090"}, {"raw": "7C000030"}, {"raw": "7C000135"},
      Austin at x -110, y 90, z 30, facing 135 degrees. Without the add-on: ring spot 2.

  {"camera": "wide"},
  {"raw": "7E000200"}, {"raw": "7C000000"}, {"raw": "7C000240"}, {"raw": "7C000280"},
  {"raw": "7C000000"}, {"raw": "7C000150"}, {"raw": "7D000020"},
      camera at (0, 240, 280) looking at (0, 150, -20). Without the add-on: the game's wide shot.

Rules:
  R1  The step just before a command is its FALLBACK: without the add-on, or if a command is mistyped, that step plays
      as written. So always write a sensible ordinary step first.
  R2  POS / FACE: the actor step's mark is the key. The wrestler stays at his directed place every time the game puts
      him on that same mark again in the same scene (the game does that for each "say" line he speaks or listens to).
      Putting him on a different mark ends it.
  R3  FACE on the same mark after a POS keeps the POS position and changes only the facing. FACE on any other mark
      uses that mark's position.
  R4  CAM lasts until the next camera command. A "say" step adds its own camera command unless it has
      "camera": false. To keep a custom shot during dialogue, give the "say" steps "camera": false.
  R5  A "place" step's "cast" list cannot carry POS (the compiler writes a camera command right after the cast).
      Use "place" alone, then one actor step per wrestler, each followed by its POS.
  R6  POS on a walk ("do": "walk" / "run") moves the walk's starting point. Entrances ignore POS. Walk paths are a
      later milestone.
  R7  Inside "if" / "then" / "else": do not put the same wrestler on the same fallback mark with different POS
      commands in both branches (the add-on could pick the wrong one).

Coordinates (from the game's own ring marks, snapshot 1; units are the game's):
  * y is up. The ring floor is y 90. The ropes are about 190 from the centre; the corners near (+-180, +-180).
  * Facing in degrees: 0 = toward +z, 90 = toward +x, 180 = toward -z, 270 = toward -x.
    To face a point: facing = atan2(dx, dz) in degrees, dx and dz from the wrestler to the point.
  * Camera heights in the demo are estimates (a standing wrestler's chest near y 185 in the ring). Adjust by eye.
  * Backstage sets use their own coordinates: the game's marks there (nmu-lab/SNAPSHOT_1_FINDINGS.md section 6) are
    good starting points.

Limits of milestone 1: up to 4 wrestlers (the game's limit), fixed cameras only (no camera moves yet), no walk paths,
no props. These are later milestones (nmu-lab/RESEARCH_REPORT.md section 7.3).


4. HOW IT WORKS (for the record)
--------------------------------

To the game, every directing word is a scene "choice test" (op 0x7_) that skips nothing, so the game ignores it.
The add-on watches two game functions the main mod does not replace (ovl_b):
  put_scene_slot_on_mark (0x8010CE9C): after the game puts a wrestler on a mark, a POS / FACE right after that actor
    command replaces the place;
  update_scene_view (0x8010DE5C): once a frame, before the game takes a new shot, a CAM right after that camera
    command replaces the shot with the main mod's own custom-shot writes (story_cam_cut).
Source: nmu-lab/directing/src/nmu_directing.c. Checks: nmu-lab/directing/tools/check.py.
