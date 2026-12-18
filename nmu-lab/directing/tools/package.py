#!/usr/bin/env python3
"""package.py: the Windows download for NMU Directing, milestone 4.5.

    python3 nmu-lab/directing/tools/package.py --nrm build/nmu_directing.nrm --out dist [--validation FILE ...]

Writes dist/NMU-Directing-M4.5.zip: one folder, NMU-Directing-M4.5, with the three .bat files, READ ME.txt, the command reference and files\
(the add-on, the demo stories, the .bat helper, the validation logs). Text files get Windows line ends. No game files.
"""
import os, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.dirname(HERE)
TOP = "NMU-Directing-M4.5"


def crlf(data):
    return data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def main(argv):
    nrm, out, vals = None, None, []
    i = 0
    while i < len(argv):
        k, v = argv[i], argv[i + 1]
        if k == "--nrm":
            nrm = v
        elif k == "--out":
            out = v
        elif k == "--validation":
            vals.append(v)
        else:
            raise SystemExit("package.py: unknown argument %r" % k)
        i += 2
    if not nrm or not out:
        raise SystemExit(__doc__)
    win = os.path.join(DIR, "windows")
    items = [(os.path.join(win, n), n, True) for n in sorted(os.listdir(win)) if n.endswith(".bat")]
    items += [
        (os.path.join(DIR, "README.md"), "READ ME.txt", True),
        (os.path.join(DIR, "NMU_DIRECTING_REFERENCE.md"), "NMU_DIRECTING_REFERENCE.md", True),
        (os.path.join(win, "nmu_directing_tool.cmd"), "files/nmu_directing_tool.cmd", True),
        (nrm, "files/nmu_directing.nrm", False),
        (os.path.join(DIR, "stories", "nmu_m1_directing_demo.json"), "files/nmu_m1_directing_demo.json", True),
        (os.path.join(DIR, "stories", "nmu_m4_crowd_test.json"), "files/nmu_m4_crowd_test.json", True),
        *[(os.path.join(DIR, "stories", n), "files/" + n, True)
          for n in ("nmu_m45_a_visibility.json", "nmu_m45_b_directing.json", "nmu_m45_c_dx_ambush.json")],
        (os.path.join(DIR, "M45_ACTOR_CAPACITY_REPORT.md"), "M45_ACTOR_CAPACITY_REPORT.md", True),
    ]
    items += [(v, "files/validation/" + os.path.basename(v), True) for v in vals]
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, TOP + ".zip")
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for src, name, text in items:
            data = open(src, "rb").read()
            z.writestr(TOP + "/" + name, crlf(data) if text else data)
    print("%s: %d files" % (path, len(items)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
