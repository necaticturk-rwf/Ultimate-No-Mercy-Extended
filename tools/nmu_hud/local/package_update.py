"""Assemble the update artifact only from public git archives and verified CI tools."""
from pathlib import Path
import os
import shutil
import zipfile

import kit
import update_local as u

HERE = Path(__file__).resolve().parent


def inputs(source):
    files, fixed = {}, {}
    with zipfile.ZipFile(source) as z:
        for name in z.namelist():
            if u.managed(name):
                files[name] = u.sha(z.read(name))
            elif (name.startswith(u.PORT + "/") or name in ("mod/src/font8x8.h", "exe/patches/toolchain-win.cmake")) \
                    and "/third_party/ffmpeg-src/" not in name and name.endswith(
                        (".h", ".hpp", ".c", ".cpp", ".py", ".inl", ".inc", ".toml", ".cmake", "CMakeLists.txt")):
                fixed[name] = u.sha(z.read(name))
    return files, fixed


def write_archive(source, previous, work, out, sequence):
    base, _ = inputs(previous)
    files, deps = inputs(source)
    for name in u.TOOLS:
        deps[name] = u.digest(work / name)
    for name, wanted in deps.items():
        u.require(u.digest(u.inside(work, name)) == wanted, f"Unexpected CI input: {name}")
    with zipfile.ZipFile(source) as z, zipfile.ZipFile(out, "x", zipfile.ZIP_DEFLATED) as payload:
        meta = dict(schema=1, commit=z.comment.decode("ascii"), sequence=sequence,
                    base=base, files=files, deps=deps)
        payload.writestr("manifest.json", u.encode(meta))
        payload.write(HERE / "update_local.py", "__main__.py")
        payload.write(HERE / "build_local.py", "build_local.py")
        for name in files:
            payload.writestr("files/" + name, z.read(name))
    u.package(out)
    return meta


def main(temp):
    out = temp / "update"
    out.mkdir()
    offline = temp / "kit"
    work = temp / "validate"
    # Check the CMake path assumptions using the real Windows configuration.
    u.cache_settings(work)
    previous = temp / "phase1.zip"
    kit.source_zip(previous, u.BASE)
    archive = out / "update.pyz"
    meta = write_archive(offline / "source.zip", previous, work, archive, int(os.environ["GITHUB_RUN_NUMBER"]))
    shutil.copytree(offline / "python", out / "python")
    launcher = (HERE / "Update-NMU.ps1").read_text(encoding="ascii")
    launcher = launcher.replace("@ARCHIVE_SHA256@", u.digest(archive))
    launcher = launcher.replace("@PYTHON_SHA256@", u.digest(out / "python/python.exe"))
    (out / "Update-NMU.ps1").write_text(launcher, encoding="ascii")
    for name in ("Update-NMU.cmd", "Rollback-NMU.cmd"):
        shutil.copyfile(HERE / name, out / name)
    shutil.copyfile("docs/nmu_hud/GUNCELLEME_TR.md", out / "GUNCELLEME_TR.md")
    (out / "SOURCE_COMMIT.txt").write_text(meta["commit"] + "\n", encoding="ascii")
    print(f"::notice::Validated {len(meta['files'])} managed files and {len(meta['deps'])} pinned inputs.")


if __name__ == "__main__":
    try:
        main(Path(os.environ["RUNNER_TEMP"]).resolve())
    except Exception as error:
        print("::error::" + str(error).replace("\n", " ")[:350])
        raise
