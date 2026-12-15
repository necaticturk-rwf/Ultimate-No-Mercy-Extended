#!/usr/bin/env python3
"""package.py: builds the NMU Cutscene Lab Phase 2 download packages (ZIP files for Windows).

    python nmu-lab/phase2/tools/package.py --exe <nmu_extract.exe> --out <dir> [--validation <file> ...]

Every package unzips to one folder, "NMU Cutscene Lab", meant to sit inside the Ultimate No Mercy folder. Text files
(.bat, .cmd, .txt, .csv) get Windows line ends here, whatever the checkout has. --validation files (the storycheck
report, the extractor and .bat test logs) are joined into STATIC_VALIDATION.txt in every package.
No ROM, no game file and no snapshot is ever packaged: only files from nmu-lab/phase2 and the repository's LICENSE.
"""
import argparse, json, os, sys, textwrap, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PHASE2 = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(PHASE2))
LABS = os.path.join(PHASE2, "labs")
WIN = os.path.join(PHASE2, "windows")
ROOT = "NMU Cutscene Lab"
REPO_URL = "https://github.com/necaticturk-rwf/Ultimate-No-Mercy-Extended"

LAB_GUIDE = {"snapshot": "SNAPSHOT TOOLKIT.txt", "camera": "CAMERA LAB.txt", "animation": "ANIMATION LAB.txt",
             "location": "LOCATION LAB.txt", "experimental": "EXPERIMENTAL LAB.txt", "followup": "FOLLOW-UP LAB.txt"}
LAB_BAT = {"camera": "3 - Install Camera Lab.bat", "animation": "4 - Install Animation Lab.bat",
           "location": "5 - Install Location Lab.bat", "experimental": "6 - Install Experimental Lab.bat",
           "followup": "7 - Install Follow-up Lab.bat"}
SNAPSHOT_BATS = ["1 - Take a snapshot.bat", "2 - Read a snapshot.bat"]
REMOVE_BAT = "9 - Remove all lab stories.bat"
# (zip name, labs in it, title)
PACKAGES = [
    ("NMU-Lab-1-Snapshot-Toolkit", ["snapshot"], "Runtime Table Extraction Toolkit (snapshot)"),
    ("NMU-Lab-2-Camera-Lab", ["camera"], "Camera Lab"),
    ("NMU-Lab-3-Animation-Lab", ["animation"], "Animation Lab"),
    ("NMU-Lab-4-Location-Interaction-Lab", ["location", "experimental"], "Location and Interaction Lab (with the Experimental Lab)"),
    ("NMU-Lab-5-Follow-up", ["followup"], "Follow-up Lab (after snapshot 1)"),
    ("NMU-Lab-Results-Template", [], "Results template"),
    ("NMU-Cutscene-Lab-Phase2-Complete", ["snapshot", "camera", "animation", "location", "experimental", "followup"],
     "Complete toolkit"),
]
TEXT_EXT = (".bat", ".cmd", ".txt", ".csv")


def crlf(data):
    return data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def read(path):
    with open(path, "rb") as f:
        return f.read()


def wrap(text, indent):
    return "\n".join(textwrap.wrap(text, 100, initial_indent=indent, subsequent_indent=indent))


def story_list(manifest, lab):
    out = ["", "THE STORIES AND THEIR TEST CODES", "--------------------------------"]
    for st in manifest["stories"]:
        if st["lab"] != lab:
            continue
        out.append("")
        out.append("%s   (file %s, risk: %s, %d test codes)" % (st["menu"], st["file"], st["risk"], len(st["tests"])))
        out.append(wrap(st["about"], "    "))
        for t in st["tests"]:
            out.append("  %-7s %s   [%s]" % (t["code"], t["what"], ", ".join(t["tests"])))
            if t["expect"]:
                out.append(wrap("Expected: " + t["expect"], "            "))
            if t["record"]:
                out.append(wrap("Record:   " + t["record"], "            "))
    return "\n".join(out) + "\n"


def guide(manifest, lab):
    text = read(os.path.join(WIN, "guides", LAB_GUIDE[lab])).decode("utf-8")
    listing = story_list(manifest, lab)
    if "@@STORY LIST@@" in text:
        return text.replace("@@STORY LIST@@\n", listing).replace("@@STORY LIST@@", listing)
    return text + listing


def validation_text(files, manifest):
    parts = ["NMU CUTSCENE LAB - STATIC VALIDATION (%s)" % manifest["version"], "=" * 60, "",
             "STATIC validation means: checked by programs, without the game running. It proves that the game's",
             "0.87.0 story compilers accept every lab story and turn it into the exact bytes intended, and that the",
             "tools work on test data. It does NOT show that any camera shot, animation or experiment looks or works",
             "as expected in the game. Seen in the game so far: only the snapshot tool and LAB 00 (snapshot 1).", "",
             "Source of every file: %s (folder nmu-lab/phase2)." % REPO_URL, ""]
    for f in files:
        parts.append("-" * 100)
        parts.append(os.path.basename(f))
        parts.append("-" * 100)
        parts.append(read(f).decode("utf-8", "replace").rstrip())
        parts.append("")
    return "\n".join(parts) + "\n"


def build(out_dir, exe, validation, only=None):
    manifest = json.loads(read(os.path.join(LABS, "manifest.json")))
    version = manifest["version"]
    os.makedirs(out_dir, exist_ok=True)
    start_here = read(os.path.join(WIN, "START HERE.txt")).replace(b"@@VERSION@@", version.encode())
    static = validation_text(validation, manifest).encode("utf-8")
    licence = read(os.path.join(REPO, "LICENSE"))
    made = []
    for zname, labs, title in PACKAGES:
        if only and zname not in only:
            continue
        files = {}   # path in zip (under ROOT) -> bytes

        def put(rel, data):
            if rel.lower().endswith(TEXT_EXT):
                data = crlf(data)
            files[ROOT + "/" + rel] = data

        put("START HERE.txt", start_here)
        put("STATIC_VALIDATION.txt", static)
        put("LICENSE.txt", licence)
        put("VERSION.txt", ("NMU Cutscene Lab %s - %s\nFor Ultimate No Mercy 0.87.0.\nSource: %s (nmu-lab/phase2)\n"
                            % (version, title, REPO_URL)).encode())
        if labs:
            put("tools/labtool.cmd", read(os.path.join(WIN, "tools", "labtool.cmd")))
            put(REMOVE_BAT, read(os.path.join(WIN, REMOVE_BAT)))
        for lab in labs:
            put("guides/" + LAB_GUIDE[lab], guide(manifest, lab).encode("utf-8"))
            for st in manifest["stories"]:
                if st["lab"] == lab:
                    files[ROOT + "/stories/%s/%s" % (lab, st["file"])] = read(os.path.join(LABS, lab, st["file"]))
            if lab == "snapshot":
                for b in SNAPSHOT_BATS:
                    put(b, read(os.path.join(WIN, b)))
                files[ROOT + "/tools/nmu_extract.exe"] = read(exe)
            else:
                put(LAB_BAT[lab], read(os.path.join(WIN, LAB_BAT[lab])))
            put("results/results_%s.csv" % lab, read(os.path.join(LABS, "results", "results_%s.csv" % lab)))
        if "followup" in labs and len(labs) == 1:
            put("results/results_sheet_followup.txt", read(os.path.join(LABS, "results", "results_sheet_followup.txt")))
        if not labs or len(labs) == len(LAB_GUIDE):
            put("results/results_all.csv", read(os.path.join(LABS, "results", "results_all.csv")))
            put("results/results_sheet.txt", read(os.path.join(LABS, "results", "results_sheet.txt")))
            for lab in LAB_GUIDE:
                put("results/results_%s.csv" % lab, read(os.path.join(LABS, "results", "results_%s.csv" % lab)))
        # (empty folders the .bat files fill, so the layout is visible at once)
        if "snapshot" in labs:
            files[ROOT + "/snapshots/"] = None
            files[ROOT + "/reports/"] = None
        for name in files:
            low = name.lower()
            if low.endswith((".z64", ".n64", ".v64", ".rom", ".rdram.bin", "_rdram.bin")):
                raise SystemExit("package: refusing to package %s" % name)
        path = os.path.join(out_dir, zname + ".zip")
        with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for name in sorted(files):
                info = zipfile.ZipInfo(name, date_time=(2026, 12, 1, 0, 0, 0))
                if files[name] is None:
                    info.external_attr = 0o40755 << 16 | 0x10
                    z.writestr(info, b"")
                else:
                    info.compress_type = zipfile.ZIP_DEFLATED
                    info.external_attr = 0o644 << 16
                    z.writestr(info, files[name])
        made.append((path, len(files)))
        print("package: %-45s %3d entries %9d bytes" % (zname + ".zip", len(files), os.path.getsize(path)))
    # START HERE as its own download, to read before downloading anything
    with open(os.path.join(out_dir, "START-HERE.txt"), "wb") as f:
        f.write(crlf(start_here))
    return made


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True, help="the Windows nmu_extract.exe to package")
    ap.add_argument("--out", required=True)
    ap.add_argument("--validation", action="append", default=[], help="a log to put in STATIC_VALIDATION.txt")
    ap.add_argument("--only", action="append", help="build only this package (zip name without .zip)")
    a = ap.parse_args()
    if not os.path.isfile(a.exe):
        raise SystemExit("package: no %s" % a.exe)
    build(a.out, a.exe, a.validation, a.only)


if __name__ == "__main__":
    sys.exit(main())
