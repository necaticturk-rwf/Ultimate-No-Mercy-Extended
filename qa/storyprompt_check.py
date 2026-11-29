#!/usr/bin/env python3
"""storyprompt_check.py (storyprompt 2026-11-27): the AI story prompt an install's exe wrote, checked.

  python qa/storyprompt_check.py <game folder> [--stock] [--has <line>]... [--lacks <string id>]... [--line <sid> <text>]...

Always: mod/gen/storyprompt.py --check -- the install's stories\\AI_STORY_PROMPT.md is the text storyprompt.py makes from
what the exe recorded (content\\story_prompt.json) and the install's stories\\ files, and its template is this source's (the
two generators agree). Then:
  --stock          every ROSTER line of a Superstar the stock prompt (mod\\stories\\AI_STORY_PROMPT.md) lists is that line,
                   and every one it lists is there (a stock install: the exe's roster is the game's own)
  --has <line>     that exact line is in the ROSTER
  --lacks <sid>    no ROSTER line is that string ID's
  --line <sid> <text>  <sid>'s ROSTER line holds <text>
Exit 1 if any check fails.
"""
import os, re, runpy, sys
HERE = os.path.dirname(os.path.abspath(__file__))
SP = runpy.run_path(os.path.join(HERE, "..", "mod", "gen", "storyprompt.py"), run_name="storyprompt_lib")


def roster_lines(text):
    """the ROSTER block's lines: {string id: line}"""
    a = text.index("ROSTER (string IDs")
    a = text.index("\n", text.index(SP["BAR"], a) + 1) + 1
    b = text.index("\n\n", a)
    return {l.split(" | ")[0]: l for l in text[a:b].split("\n") if l}


def main():
    a = sys.argv[1:]
    if not a: raise SystemExit(__doc__)
    game, a = a[0], a[1:]
    ok = True

    def say(good, what):
        nonlocal ok
        ok = ok and good
        print("%s  %s" % ("PASS" if good else "FAIL", what))

    bad = SP["check"](game)
    say(not bad, "exe == storyprompt.py for this roster (stories\\AI_STORY_PROMPT.md, firstrun\\stories\\AI_STORY_PROMPT.template.md)" +
        "".join("\n      " + b for b in bad))
    text = open(os.path.join(game, "stories", "AI_STORY_PROMPT.md"), encoding="utf-8").read()
    have = roster_lines(text)
    print("      %d ROSTER lines" % len(have))
    while a:
        k = a.pop(0)
        if k == "--stock":
            stock = roster_lines(open(os.path.join(HERE, "..", "mod", "stories", "AI_STORY_PROMPT.md"), encoding="utf-8").read())
            missing = [s for s in stock if s not in have]
            other = [s for s in stock if s in have and have[s] != stock[s]]
            say(not missing and not other, "the stock prompt's %d Superstars, each with the stock line (missing: %s; other: %s)" % (
                len(stock), ", ".join(missing) or "none", ", ".join(other) or "none"))
        elif k == "--has":
            l = a.pop(0)
            say(l in have.values(), "ROSTER has %r" % l)
        elif k == "--lacks":
            s = a.pop(0)
            say(s not in have, "ROSTER has no line for %s" % s)
        elif k == "--line":
            s, t = a.pop(0), a.pop(0)
            say(t in have.get(s, ""), "%s's line holds %r (%r)" % (s, t, have.get(s)))
        else: raise SystemExit("unknown: " + k)
    print("RESULT: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
