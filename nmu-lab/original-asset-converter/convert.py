"""NMU Original Asset Converter CLI.
   python convert.py <package_dir> <out_dir> [--part desk_left_pedestal ...] [--scale 6|auto] [--plain]"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from nmu_oac.package import convert_package
from nmu_oac.objin import ConvertError


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("package"); ap.add_argument("out")
    ap.add_argument("--part", action="append", help="convert only this part id (repeatable)")
    ap.add_argument("--scale", default="6", help="mesh scale 1..128, or 'auto' (the writer's smallest exact fit); default 6 = the package's candidate")
    ap.add_argument("--offset", default="zero", choices=["zero", "auto"], help="mesh offset bytes: zero (the package's candidate, default) or auto (ri_wmmesh centring)")
    ap.add_argument("--plain", action="store_true", help="do not set mesh byte 1 bit 7 (WM_LOOK)")
    ap.add_argument("--vertex-rgb", default="255,255,255", help="vertex bytes 5-7 (unverified), default 255,255,255")
    a = ap.parse_args(argv)
    try:
        rep = convert_package(a.package, a.out, only=a.part, scale=a.scale, offset=a.offset, look=not a.plain, rgb=tuple(int(x) for x in a.vertex_rgb.split(",")))
    except ConvertError as e:
        print("CONVERT FAILED: %s" % e); return 2
    for p in rep["parts"]:
        bad = [k for k, v in p["roundtrip"].items() if v is False]
        print("%-22s %4d bytes  %2d v %2d t  scale %d  hdr %s  %s" % (p["part_id"], p["bytes"], p["vertices"], p["triangles"], p["encoding"]["scale"], p["header_hex"], "ROUND-TRIP OK" if not bad else "FAIL " + ",".join(bad)))
    for n, t in rep["textures"].items():
        bad = [k for k, v in t["roundtrip"].items() if v is False]
        print("%-22s tex %d + pal %d bytes  %s" % (n, t["texture_bytes"], t["palette_bytes"], "ROUND-TRIP OK" if not bad else "FAIL " + ",".join(bad)))
    print("static round trip:", "PASS" if rep["static_roundtrip_pass"] else "FAIL %s" % rep["roundtrip_failures"], "(not verified in game)")
    return 0 if rep["static_roundtrip_pass"] else 1


if __name__ == "__main__": sys.exit(main())
