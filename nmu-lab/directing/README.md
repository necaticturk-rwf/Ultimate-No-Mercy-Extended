NMU DIRECTING - MILESTONE 1.2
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

WHAT CHANGED:
  M1    the add-on loaded but its hooks were never called (section 4). The recording showed only the fallback.
  M1.1  the hooks ran (log: "0 hook(s) left to the live recompiler"), but every custom shot was far too close and on
        the wrong side, for two reasons found in the game's code:
          * the lens: the scene camera is 33 degrees high, 4:3 (apply_menu_camera, menu_camera_fov 33). The picture is
            0.59 x the distance high and 0.79 x the distance wide. M1.1 was planned for a lens 2.5 times wider.
          * the x axis: the scene camera's x is the mirror of the marks' x (frame_scene_shot aims at minus each
            actor's x). M1.1 put the camera at +x when it meant -x.
        A standing wrestler is also about 180 units tall, not the 120 M1.1 assumed.
  M1.2  CAM now takes the same coordinates as POS (the add-on mirrors x for the camera). The demo's shots are planned
        with the game's lens, and it starts and ends on the game's own wide shot, so positions and facings can be
        judged without any custom camera.
  M1.2b (story only, same add-on) M1.2 in the game: positions, facings and shots much better, but Vince looked as if
        talking when silent (placed with "mic", kept in it through waits) and some bubbles covered faces. The demo now
        places everyone with "stand", returns the last speaker to "stand", and frames every head below the bubble.
        Rules and examples: NMU_DIRECTING_REFERENCE.md (Turkish).


1. INSTALL (Windows)
--------------------

1. Unzip NMU-Directing-M1.2.zip into your Ultimate No Mercy folder (the folder with "Ultimate No Mercy.exe").
2. Double-click "1 - Install NMU Directing.bat".
   It copies two files:
     assets\mods\nmu_directing.nrm         the add-on (the game copies it into its mods folder when it starts)
     stories\nmu_m1_directing_demo.json    the demo story
   Nothing else is touched: no save, no setting, no story of yours. Over M1 / M1.1 it simply replaces both files.

To remove:
  "2 - Remove the add-on only.bat"   the demo stays and plays its fallback (the game's own marks and shots)
  "3 - Remove everything.bat"        the add-on and the demo story


2. TEST IN THE GAME (about 10 minutes, record with OBS if you like)
-------------------------------------------------------------------

T1  Start the game. It should start as usual.
T2  Play one of your own existing stories for a minute. It should play as before.
T3  Story Mode -> "NMU M1.2B DIRECTING DEMO" (pick any wrestler). Each speech bubble starts with a code.
    The layout, seen from the game's wide shot: Vince on the left, facing right toward the other three; Austin,
    The Rock and Chyna on a shallow arc to his right (Austin nearest him, Chyna at the far right), each facing Vince.
    About 120-145 units (two-thirds of a wrestler's height) between neighbours; nobody should touch anybody.
      M1.2b-1 THE GAME'S OWN wide shot (it glides for 3 seconds first). Judge positions and facings here.
      M1.2b-2 custom wide: all four from head to toe, every head below the bubble.
      M1.2b-3 medium two-shot of Vince and Austin, from the knees or thighs up, facing each other.
      M1.2b-4 upper-body close-up of Vince, from his front-left, his face below the bubble.
      M1.2b-5 back to the game's own wide shot. M1.2b-END, then the match.
    Only the one speaking should hold the mic and move as if talking; everyone else just stands.
    The match after the demo is a normal match with no set result: quit the game there if you like.
T4  (optional) Run "2 - Remove the add-on only.bat", play the demo again, then "1 - Install NMU Directing.bat".

Afterwards please send:
  * the recording, or a few words per code (M1.2b-1 ... M1.2b-5): right place? right facing? right camera?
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
  R9  Keep wrestlers about 110 units or more apart (centre to centre): a wrestler is about 60 units wide and 180 tall.
      Turn a wrestler (FACE) right after a camera step, so the turn happens on the cut.

Coordinates (from the game's own ring marks, snapshot 1; units are the game's):
  * y is up. The ring floor is y 90. Inside the ropes |x| and |z| are below 205.
  * Facing in degrees: 0 = toward +z, 90 = toward +x, 180 = toward -z, 270 = toward -x.
    To face a point: facing = atan2(dx, dz) in degrees, dx and dz from the wrestler to the point.
  * The game's own wide shot looks from -z toward +z, with the entrance stage behind the ring; in it +x is on the
    right (checked against the game's ring marks in the M1 recording).
  * CAM uses these same coordinates (the add-on mirrors x into the camera's own, see section 4).
  * The lens: the picture is 0.59 x the distance high and 0.79 x the distance wide (33 degrees, 4:3). So, from a
    standing wrestler (about 180 tall; chest near y 220, face near y 250):
      head to toe of a group    distance about 600, from outside the ring, eye y 250, look y 180
      knees up of two people    distance about 300, eye y 290 (above the top rope when outside the ropes), look y 220
      upper body of one         distance about 150, eye y 240, look y 245
    The heights are measured from the M1.1 recording and the game's own close shots, so they are close, not exact.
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
    (story_cam_cut), x mirrored: the game's own shots aim at minus each actor's x (frame_scene_shot), and its close
    shots of off-centre marks in the camera table (snapshot 1) fit only that way.
Source: nmu-lab/directing/src/nmu_directing.c. Checks: nmu-lab/directing/tools/check.py.
