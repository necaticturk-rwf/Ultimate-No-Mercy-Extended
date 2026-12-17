NMU DIRECTING - MILESTONE 1.1
=============================

An add-on mod for Ultimate No Mercy 0.87.0 (Windows). It adds three directing commands to Story Mode, written in the
story JSON you already use:

  POS   put a wrestler at any x, y, z position with any facing
  FACE  turn a wrestler to any facing
  CAM   a fixed camera at any eye position, looking at any point

Stories without these commands play exactly as before. The game program and the main mod are not changed: the add-on
is one extra file the game loads from its mods folder.

STATUS: built and checked automatically on GitHub (both 0.87.0 story compilers, the add-on's code on the demo's
compiled commands, 93 existing stories unchanged, both hooks at places compiled into 0.87.0). NOT YET SEEN IN THE GAME.
Nothing here is verified in-game until you have played the demo.

WHAT CHANGED SINCE MILESTONE 1: the M1 add-on loaded but its hooks were never called (0.87.0 runs the scene code as
converted C++, which calls those two functions directly; see section 4). So the M1 recording showed only the fallback:
the four wrestlers on the ring's ordinary spots, 70-100 units apart, and the game's own shots. M1.1 hooks two places
that 0.87.0 does call, and its demo uses a new layout (Vince facing the other three, who stand 106 units apart on an
arc) and new shots that show faces.


1. INSTALL (Windows)
--------------------

1. Unzip NMU-Directing-M1.1.zip into your Ultimate No Mercy folder (the folder with "Ultimate No Mercy.exe").
2. Double-click "1 - Install NMU Directing.bat".
   It copies two files:
     assets\mods\nmu_directing.nrm         the add-on (the game copies it into its mods folder when it starts)
     stories\nmu_m1_directing_demo.json    the demo story
   Nothing else is touched: no save, no setting, no story of yours. Over M1 it simply replaces both files.

To remove:
  "2 - Remove the add-on only.bat"   the demo stays and plays its fallback (the game's own marks and shots)
  "3 - Remove everything.bat"        the add-on and the demo story


2. TEST IN THE GAME (about 10 minutes, record with OBS if you like)
-------------------------------------------------------------------

T1  Start the game. It should start as usual.
T2  Play one of your own existing stories for a minute. It should play as before.
T3  Story Mode -> "NMU M1.1 DIRECTING DEMO" (pick any wrestler). Each speech bubble starts with a code
    (M1.1-1 ... M1.1-6). Seen from the hard camera, Vince stands on the left facing right; Austin (near the camera),
    The Rock (middle) and Chyna (far side) stand on an arc on the right, facing Vince. Nobody should overlap anybody.
    What the add-on should do:
      M1.1-1  wide shot from the hard-camera side, a little left: all four, the three faces toward the camera,
              Vince side-on.
      M1.1-2  close shot of Vince from the front.
      M1.1-3  Vince has turned to Austin: a lower shot from the hard-camera side, all four in view, Vince and
              Austin facing each other, both three-quarter to the camera.
      M1.1-4  close shot of The Rock from the front (Austin may show at the edge). Off screen, Vince turns back
              to the three.
      M1.1-5  Chyna and The Rock face each other, seen side-on from outside the ropes, above the top rope.
      M1.1-6  high wide shot: Chyna and The Rock face Vince again.
    No wrestler should jump, slide or turn while a shot is on screen: every turn happens on a camera cut.
    Without the add-on the same story shows the four on the ring's ordinary spots with the game's own shots.
T4  (optional) Run "2 - Remove the add-on only.bat", play the demo again, then "1 - Install NMU Directing.bat".

Afterwards please send:
  * the recording, or a few words per code (M1.1-1 ... M1.1-6): right place? right facing? right camera?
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
  R6  POS / FACE apply to standing steps (stand, mic, talk and other non-moving animations). Walks, runs and
      entrances ignore them, and one of those for the same wrestler ends R2. Walk paths are a later milestone.
  R7  Inside "if" / "then" / "else": do not put the same wrestler on the same fallback mark with different POS
      commands in both branches (the add-on could pick the wrong one).
  R8  Give each wrestler his own fallback mark. The add-on places a wrestler by changing his mark for one frame, so
      two wrestlers on one mark at the same moment would share a place.
  R9  Keep wrestlers about 100 units or more apart (centre to centre): a wrestler is about 40 units wide and 120 tall.
      Turn a wrestler (FACE) right after a camera step, so the turn happens on the cut.

Coordinates (from the game's own ring marks, snapshot 1; units are the game's):
  * y is up. The ring floor is y 90. The ropes are about 190 from the centre; the corners near (+-180, +-180).
  * Facing in degrees: 0 = toward +z, 90 = toward +x, 180 = toward -z, 270 = toward -x.
    To face a point: facing = atan2(dx, dz) in degrees, dx and dz from the wrestler to the point.
  * The game's own wide shot looks from -z toward +z, with the entrance stage behind the ring; in it +x is on the
    right (checked against the game's ring marks in the M1 recording).
  * Camera heights in the demo are estimates (a standing wrestler's face near y 195, chest near y 175, in the ring).
    The lens shows about 2 units of width per unit of distance. Adjust by eye.
  * Backstage sets use their own coordinates: the game's marks there (nmu-lab/SNAPSHOT_1_FINDINGS.md section 6) are
    good starting points.

Limits of milestone 1: up to 4 wrestlers (the game's limit), fixed cameras only (no camera moves yet), no walk paths,
no props. These are later milestones (nmu-lab/RESEARCH_REPORT.md section 7.3).


4. HOW IT WORKS (for the record)
--------------------------------

To the game, every directing word is a scene "choice test" (op 0x7_) that skips nothing, so the game ignores it.
0.87.0 runs the scene code as converted C++ (lifted.cpp): its functions call each other directly, so a hook runs only
at a place compiled into it (lifted_changed.inc, lift_hook_places). Milestone 1 hooked put_scene_slot_on_mark and
update_scene_view, which have no such place, so its hooks were never called. M1.1 hooks two places that are compiled
in, the same ones other mods hook:
  func_80106AB0 entry (the scene overlay's frame): the marks the add-on changed are put back.
  func_8010DD38 entry (build_pending_scene_stage, called by update_scene_view once a frame before the shot is taken
    and before the frame's scene commands run): the add-on reads the commands about to run, writes each directed place
    into the scene mark that actor command names (the game's own code then puts the wrestler there), and, when a camera
    command has just set a new shot and a CAM follows it, takes the shot with the main mod's own custom-shot writes
    (story_cam_cut).
Source: nmu-lab/directing/src/nmu_directing.c. Checks: nmu-lab/directing/tools/check.py.
