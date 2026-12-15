"""storylib.py: shared helpers for the NMU Cutscene Lab Phase 2 tools.

Loads the game's own Python story compiler (mod/gen/storyc.py, Ultimate No Mercy 0.87.0) and builds the game's own
C++ story compiler (exe/WWFNoMercyRecomp/src/main/arcade_stories.cpp through mod/gen/story_test.cpp), so every lab
story can be compiled by both and compared byte for byte, the way mod/gen/storycmp.py does in the original build.

Two generated headers that storyc.py reads are not in the repository (.gitignore: mod/src/roster_ext.h, the extension
roster made from No Mercy Plus V3, and mod/src/arena_files.h, the arcade's own arenas). Without them:
  * the roster is roster_base.json + roster_ids.json + retired_ids.json (every built-in Superstar by string ID);
  * no custom arenas are known (the lab stories use none).
Nothing else in the compilers changes. The lab stories only name built-in Superstars by string ID.
"""
import json, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
PHASE2 = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(PHASE2, "..", ".."))
GEN = os.path.join(REPO, "mod", "gen")
CPP_DRIVER = os.path.join(GEN, "story_test.cpp")
CPP_COMPILER = os.path.join(REPO, "exe", "WWFNoMercyRecomp", "src", "main", "arcade_stories.cpp")
JSON_INC = os.path.join(REPO, "exe", "WWFNoMercyRecomp", "lib", "N64ModernRuntime", "thirdparty")

sys.path.insert(0, GEN)
import storyc  # noqa: E402  (the game's compiler, unchanged)

_open = open


def _roster():
    """storyc.roster() without the generated roster_ext.h (see the module note)."""
    r = {}
    for x in json.load(_open(os.path.join(GEN, "roster_base.json"), encoding="utf-8")):
        r[x["name"].strip().upper()] = x["id"]
        r.setdefault(x.get("short", "").strip().upper(), x["id"])
    r.pop("", None)
    for sid, n in json.load(_open(os.path.join(GEN, "roster_ids.json"), encoding="utf-8")).items():
        r["@ID:" + sid] = n
    for x in storyc.retired():
        stand = r.get("@ID:" + x["stand_in"])
        if not stand:
            raise SystemExit("retired_ids.json: stand-in %r unknown" % x["stand_in"])
        for k in (x["id"], x["name"].strip().upper(), "0x%04X" % int(x["game_number"], 16)):
            r["@RETIRED:" + k] = stand
    return r


storyc.roster = _roster
storyc.xarenas = lambda: (0, [])


def write_roster(path):
    """_roster.json for the C++ compiler, as `storyc.py --roster` writes it (minus the generated parts)."""
    r = _roster()
    for g, ids in storyc.groups(_roster()).items():
        r["@GROUP:" + g] = ids
    with _open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(r, f, indent=0, sort_keys=True)
    return path


def build_cpp(out_dir, cxx=None):
    """Builds the game's C++ story compiler alone (story_test). Returns the executable's path."""
    os.makedirs(out_dir, exist_ok=True)
    exe = os.path.join(out_dir, "story_test.exe" if os.name == "nt" else "story_test")
    newest = max(os.path.getmtime(CPP_DRIVER), os.path.getmtime(CPP_COMPILER))
    if os.path.exists(exe) and os.path.getmtime(exe) > newest:
        return exe
    cxx = cxx or os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
    if not cxx:
        raise SystemExit("storylib: no C++ compiler (g++ or clang++) to build the game's story compiler")
    cmd = [cxx, "-std=c++20", "-O1", "-I", JSON_INC, CPP_DRIVER, "-o", exe]
    if "clang" in os.path.basename(cxx):
        cmd.insert(3, "-Wno-deprecated-literal-operator")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit("storylib: the C++ story compiler didn't build:\n" + r.stderr[-4000:])
    return exe


def prepare(out_dir, cxx=None):
    """Builds story_test and writes _roster.json and _voices.json beside it. Returns (exe, roster_path)."""
    exe = build_cpp(out_dir, cxx)
    roster = write_roster(os.path.join(out_dir, "_roster.json"))
    shutil.copy(storyc.voices_file(), os.path.join(out_dir, "_voices.json"))
    return exe, roster


def py_compile(story, name="story.json"):
    """storyc.py on a story (a dict). Returns (bytes, None) or (None, reason)."""
    st = json.loads(json.dumps(story))
    try:
        storyc.check(st, name)
        return storyc.Pack(st).build(), None
    except SystemExit as e:
        return None, str(e)
    except Exception as e:  # noqa: BLE001  (a compiler crash is a result too)
        return None, "%s: %s" % (type(e).__name__, e)


def py_pack(story, name="story.json"):
    """storyc.py on a story; returns the Pack object after build (for its strings), or raises SystemExit."""
    st = json.loads(json.dumps(story))
    storyc.check(st, name)
    pk = storyc.Pack(st)
    pk.build()
    return pk


def cpp_compile(exe, roster, path, out_pack):
    """The game's C++ compiler on a story file. Returns (bytes, None) or (None, reason)."""
    if os.path.exists(out_pack):
        os.remove(out_pack)
    r = subprocess.run([exe, roster, path, out_pack], capture_output=True, text=True)
    if r.returncode == 0 and os.path.exists(out_pack):
        return _open(out_pack, "rb").read(), None
    return None, (r.stderr or r.stdout).strip()
