#!/usr/bin/env python3
"""package.py: the Windows download for the NMU Asset Smoke Test, milestone 5.2.3A.

    python3 nmu-lab/asset-smoke/tools/package.py --build BUILD_DIR --out dist [--validation FILE ...]

Writes dist/NMU-Asset-Smoke-Test-M5.2.3A-v0.1.zip: one folder "NMU Asset Smoke Test" with the six .bat files, "0 - READ ME FIRST.txt"
(Turkish), files/ (the seven add-on files, the .bat helper, the three test stories), docs/ (the reports, the checklist, the log
decoder, the validation logs). Text files get Windows line ends; the .nrm and the stories are written byte for byte.
No ROM, no game files: the desk is an original asset (its source is in nmu-lab/original-asset-converter/pilot).
"""
import os, sys, zipfile, hashlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
TOP = "NMU Asset Smoke Test"
ZIPNAME = "NMU-Asset-Smoke-Test-M5.2.3A-v0.1.zip"
NAMES = ["off", "single_std", "single_nolook", "single_rgb200", "full_std", "full_nolook", "full_rgb200"]
STORIES = ("nmu_m523a_s1_fixed_views.json", "nmu_m523a_s2_sweeps.json", "nmu_m523a_s3_scale.json")


def crlf(data):
    return data.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")


def main(argv):
    build, out, vals = None, None, []
    i = 0
    while i < len(argv):
        k, v = argv[i], argv[i + 1]
        if k == "--build": build = v
        elif k == "--out": out = v
        elif k == "--validation": vals.append(v)
        else: raise SystemExit("package.py: unknown argument %r" % k)
        i += 2
    if not build or not out:
        raise SystemExit(__doc__)
    items = []                                           # (name inside TOP, bytes)

    def add(name, data, text):
        items.append((name, crlf(data) if text else data))

    for fn in sorted(os.listdir(os.path.join(ROOT, "windows"))):
        if fn.endswith(".bat"):
            add(fn, open(os.path.join(ROOT, "windows", fn), "rb").read(), True)
    add("files/nmu_smoke_tool.cmd", open(os.path.join(ROOT, "windows", "nmu_smoke_tool.cmd"), "rb").read(), True)
    add("0 - READ ME FIRST.txt", open(os.path.join(ROOT, "docs", "READ_ME_FIRST_TR.txt"), "rb").read(), True)
    for n in NAMES:
        p = os.path.join(build, "files", n + ".nrm")
        if not os.path.exists(p):
            raise SystemExit("missing %s" % p)
        add("files/%s.nrm" % n, open(p, "rb").read(), False)
    for s in STORIES:
        add("files/" + s, open(os.path.join(ROOT, "stories", s), "rb").read(), False)
    for d in ("IMPLEMENTATION_REPORT.md", "RUNTIME_TEST_CHECKLIST_TR.md"):
        add("docs/" + d, open(os.path.join(ROOT, "docs", d), "rb").read(), True)
    add("docs/decode_log.py", open(os.path.join(HERE, "decode_log.py"), "rb").read(), True)
    for v in vals:
        add("docs/validation/" + os.path.basename(v), open(v, "rb").read(), True)
    sums = "".join("%s  %s\n" % (hashlib.sha256(d).hexdigest(), n) for n, d in items if n.endswith(".nrm") or n.endswith(".json"))
    add("docs/SHA256SUMS.txt", sums.encode(), True)
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, ZIPNAME)
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for name, data in items:
            zi = zipfile.ZipInfo(TOP + "/" + name, date_time=(2026, 12, 21, 0, 0, 0))
            zi.compress_type = zipfile.ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            z.writestr(zi, data)
    print("%s: %d files, %d bytes" % (path, len(items), os.path.getsize(path)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
