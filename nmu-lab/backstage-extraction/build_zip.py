#!/usr/bin/env python3
"""Builds NMU-Backstage-Asset-Extraction-Toolkit-v0.1.1.zip: the toolkit folder + the official CPython 3.12.10 (NuGet package
"python", published by the Python Software Foundation) as runtime\\ so the .bat files need no installed Python.
No ROM and no game data go in. Usage: python build_zip.py <output dir> [<already downloaded python.nupkg>]"""
import hashlib, io, os, shutil, sys, tempfile, urllib.request, zipfile
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "NMU_Backstage_Asset_Extraction_Toolkit")
PYV = "3.12.10"
TOP = "NMU Backstage Asset Extraction Toolkit"
NAME = "NMU-Backstage-Asset-Extraction-Toolkit-v0.1.1.zip"
SKIP_RT = ("include/", "libs/", "Lib/ensurepip/", "Lib/lib2to3/")      # not needed to run the toolkit
SKIP_SRC = ("__pycache__", ".gitignore", "tests/")                      # (the self-test is in the repository, not in the player's package)

def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    nup = sys.argv[2] if len(sys.argv) > 2 else None
    data = open(nup, "rb").read() if nup else urllib.request.urlopen("https://api.nuget.org/v3-flatcontainer/python/%s/python.%s.nupkg" % (PYV, PYV)).read()
    nsha = hashlib.sha256(data).hexdigest()
    z = zipfile.ZipFile(io.BytesIO(data)); path = os.path.join(out, NAME); n = 0
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as o:
        for root, dirs, files in os.walk(SRC):
            dirs[:] = [d for d in dirs if d != "__pycache__"]
            for f in sorted(files):
                full = os.path.join(root, f); rel = os.path.relpath(full, SRC).replace(os.sep, "/")
                if any(k in rel for k in SKIP_SRC): continue
                if rel.lower().endswith((".bat", ".cmd", ".txt")):      # cmd.exe needs CRLF (the lab's package.py does the same)
                    b = open(full, "rb").read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"); o.writestr("%s/%s" % (TOP, rel), b)
                else: o.write(full, "%s/%s" % (TOP, rel))
                n += 1
        for m in z.infolist():
            if not m.filename.startswith("tools/") or m.is_dir(): continue
            rel = m.filename[len("tools/"):]
            if rel.startswith(SKIP_RT) or "/__pycache__/" in rel: continue
            o.writestr("%s/runtime/%s" % (TOP, rel), z.read(m)); n += 1
        o.writestr("%s/runtime/SOURCE.txt" % TOP, "Official CPython %s for Windows x64, unmodified except that include/, libs/, ensurepip and lib2to3 were left out.\n"
                   "Source: NuGet package python %s (api.nuget.org), SHA-256 of the .nupkg: %s\nLicence: LICENSE.txt in this folder (Python Software Foundation).\n" % (PYV, PYV, nsha))
    sha = hashlib.sha256(open(path, "rb").read()).hexdigest()
    print(path, os.path.getsize(path), "bytes,", n, "files, sha256", sha)

main()
