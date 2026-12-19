#!/usr/bin/env python3
"""package.py: the Windows download for NMU Directing, milestone 4.6.

    python3 nmu-lab/directing/tools/package.py --nrm build/nmu_directing.nrm --rollback M4R2.nrm --out dist [--validation FILE ...]

Writes dist/NMU-Directing-M4.6.zip: one folder with the four .bat files, READ ME.txt, the command reference,
the root cause report and files/ (the add-on, the M4R2 add-on for the rollback, the test stories, the .bat helper, the
validation logs). Text files get Windows line ends. No game files.
"""
import os, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.path.dirname(HERE)
TOP = "NMU-Directing-M4.6"
STORIES = ("nmu_m1_directing_demo.json", "nmu_m4_crowd_test.json", "nmu_m45r1_t1_four_native.json",
           "nmu_m45r1_t2_extra_check.json", "nmu_m45r1_t3_extra_hidden.json", "nmu_m45r1_t4_one_plus_extra.json",
           "nmu_m45r1_t5_five_static.json", "nmu_m45_dx_ambush_dynamic.json", "nmu_m46_title_captions.json")


def crlf(data):
    return data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def main(argv):
    nrm, out, vals, rollback = None, None, [], None
    i = 0
    while i < len(argv):
        k, v = argv[i], argv[i + 1]
        if k == "--nrm":
            nrm = v
        elif k == "--out":
            out = v
        elif k == "--rollback":
            rollback = v
        elif k == "--validation":
            vals.append(v)
        else:
            raise SystemExit("package.py: unknown argument %r" % k)
        i += 2
    if not nrm or not out or not rollback:
        raise SystemExit(__doc__)
    win = os.path.join(DIR, "windows")
    items = [(os.path.join(win, n), n, True) for n in sorted(os.listdir(win)) if n.endswith(".bat")]
    items += [
        (os.path.join(DIR, "README.md"), "READ ME.txt", True),
        (os.path.join(DIR, "NMU_DIRECTING_REFERENCE.md"), "NMU_DIRECTING_REFERENCE.md", True),
        (os.path.join(win, "nmu_directing_tool.cmd"), "files/nmu_directing_tool.cmd", True),
        (nrm, "files/nmu_directing.nrm", False),
        (rollback, "files/rollback_m4r2/nmu_directing.nrm", False),
        *[(os.path.join(DIR, "stories", n), "files/" + n, True) for n in STORIES],
        (os.path.join(DIR, "M45R1_ROOT_CAUSE.md"), "M45R1_ROOT_CAUSE.md", True),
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
