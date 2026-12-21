#!/usr/bin/env python3
"""NMU Asset Smoke Test (M5.2.3A): turns the add-on's log lines back into text.

    python -I decode_log.py NoMercyRecompiled.log        (or  ... < log, or a file of lines)

The add-on writes each event as one line of the program's heap note:
    [heap] first region: A KB free (largest B KB); second: C KB in use
with C = 52000 + code, A and B the two numbers of the event (a signed number is sent as n + 1000000). Other [heap] lines
(the Directing add-on writes C = 45000...) are skipped.
"""
import re, sys

S = 1000000
def sg(n): return n - S if n >= S - 5000 else n

TABLE = {
    1: lambda a, b: "MODE %s (0 OFF, 1 SINGLE, 2 FULL), data variant %s (0 std, 1 nolook, 2 rgb200)" % (a, b),
    2: lambda a, b: "native parameters: mesh scale %d, WM_LOOK %d, vertex bytes %d,%d,%d" % (a // 10, a % 10, b, b, b),
    3: lambda a, b: "Locker Room is up: scene_stage %d, closeup index %d" % (a, b),
    4: lambda a, b: "Locker Room is gone: scene_stage %d, close_scene_built %d" % (a, b),
    5: lambda a, b: "placement x %d, z %d (the desk's origin: the middle of its footprint)" % (sg(a), sg(b)),
    6: lambda a, b: "placement y %d (the floor)" % sg(a),
    7: lambda a, b: "preflight: heap free %d KB (largest %d KB)" % (a, b),
    8: lambda a, b: "preflight: scene records used %d of 3372, draw list entries %d of 4800" % (a, b),
    9: lambda a, b: "BUILD BEGIN: %d part(s), mode %d" % (a, b),
    10: lambda a, b: "BUILD DONE: %d part(s), %d vertices" % (a, b),
    11: lambda a, b: "BUILD DONE: %d triangles, %d native texture/palette pair(s)" % (a, b),
    12: lambda a, b: "after the build: heap free %d KB (largest %d KB)" % (a, b),
    13: lambda a, b: "after the build: scene records used %d, draw list entries %d" % (a, b),
    14: lambda a, b: "REFUSED, nothing built (reason %d: 1 heap short, 2 scene records short, 3 draw list short, 4 mesh/data check); value %d" % (a, b),
    15: lambda a, b: "ALLOCATION FAILED for the bone/part blocks",
    16: lambda a, b: "FALLBACK to the stock room: %s (value %d)" % ({1: "block allocation failed", 2: "a part failed"}.get(a, "?"), b),
    17: lambda a, b: "the desk follows the room: %s" % ("hidden" if a else "shown"),
    18: lambda a, b: "TEARDOWN begins: %d draw entries removed, reason %d (1 the room went, 2 memory or pool no longer ours)" % (a, b),
    19: lambda a, b: "TEARDOWN done: scene records used %d, draw list entries %d" % (a, b),
    20: lambda a, b: "after the teardown: heap free %d KB (largest %d KB)" % (a, b),
    21: lambda a, b: "draw list entries of the desk left after the removal: %d (must be 0)" % a,
    22: lambda a, b: "RESTORE CHECK: the room's main node %s (%d of 6 words differ)" % ("unchanged" if a == 1 else "CHANGED", b),
    23: lambda a, b: "ABANDONED: the add-on's memory was no longer its own (%d part(s)); nothing freed, nothing written (a leak)" % b,
    24: lambda a, b: "room main node place: x %d, z %d" % (sg(a), sg(b)),
    25: lambda a, b: "room main node place: y %d, hidden byte 0x%02X" % (sg(a), b),
    60: lambda a, b: "builds so far: %d" % a,
    61: lambda a, b: "FREED %d heap block(s) for %d part(s)" % (a, b),
    62: lambda a, b: "settled for %d story-scene frames, building" % a,
}
for i in range(4):
    TABLE[26 + i] = (lambda i: lambda a, b: "room place record, word %d: 0x%04X%04X" % (i, a, b))(i)
    TABLE[30 + i] = (lambda i: lambda a, b: "wrestler %d on screen: x %d, z %d" % (i, sg(a), sg(b)))(i)
    TABLE[34 + i] = (lambda i: lambda a, b: "wrestler %d on screen: y %d" % (i, sg(a)))(i)
for i in range(7):
    TABLE[40 + i] = (lambda i: lambda a, b: "part %d built: %d vertices, %d triangles" % (i, a, b))(i)
    TABLE[50 + i] = (lambda i: lambda a, b: "PART %d FAILED at step %d (1 size, 2 bone/draw object, 3 buffers, 5 picture)" % (i, a))(i)

RX = re.compile(r"\[heap\] first region: (\d+) KB free \(largest (\d+) KB\); second: (\d+) KB in use")

def decode(lines):
    out = []
    for ln in lines:
        m = RX.search(ln)
        if not m: continue
        a, b, c = map(int, m.groups())
        if not 52000 <= c < 52100: continue
        code = c - 52000
        f = TABLE.get(code)
        out.append("%2d  %s" % (code, f(a, b) if f else "unknown event %d (%d, %d)" % (code, a, b)))
    return out

if __name__ == "__main__":
    src = open(sys.argv[1], encoding="utf-8", errors="replace") if len(sys.argv) > 1 else sys.stdin
    res = decode(src)
    print("\n".join(res) if res else "(no NMU Asset Smoke Test lines found)")
