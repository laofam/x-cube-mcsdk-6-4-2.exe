#!/usr/bin/env python3
"""status.py -- byte-exact status of the libMP reconstruction.

Compares the rebuilt objects <this dir>/project/<short>_{rebuilt,armv8,g4}.o with the original
libMP objects <root>/orig_mp/<module>_o_{armv7,armv8,g4}.o: every section (raw bytes) and every
.text.<function> section.

Per function and target the result is one of
  exact        the .text.<function> sections are identical
  stub         the rebuilt function is a stub (less than a quarter of the original size)
  diff         same size class, d bytes differ
  missing-orig / stub-side   the section exists on one side only

usage: python3 status.py [<package root>] [--json out.json] [--md out.md]
The package root (the directory containing orig_mp/) defaults to the parent of this directory.
Needs pyelftools (pip install pyelftools).
"""
import json
import os
import sys

from elftools.elf.elffile import ELFFile

MODULES = [("mp_hall_tuning", "mpht"), ("mp_one_touch_tuning", "mpott"), ("mp_self_com_ctrl", "mpscc")]
VARIANTS = [("armv7", "rebuilt"), ("armv8", "armv8"), ("g4", "g4")]
STUB_RATIO = 0.25


def sections(path):
    out = {}
    with open(path, "rb") as f:
        elf = ELFFile(f)
        for s in elf.iter_sections():
            out[s.name] = s.data()
    return out


def whole(path):
    return open(path, "rb").read()


def ndiff(a, b):
    return sum(1 for p, q in zip(a, b) if p != q) + abs(len(a) - len(b))


def collect(root, lib):
    res = {}
    for mod, short in MODULES:
        funcs = {}
        wholefile = {}
        sects = {}
        for var, suffix in VARIANTS:
            o = f"{root}/orig_mp/{mod}_o_{var}.o"
            r = f"{lib}/project/{short}_{suffix}.o"
            if not (os.path.exists(o) and os.path.exists(r)):
                wholefile[var] = None
                sects[var] = None
                continue
            so, sr = sections(o), sections(r)
            names = sorted(set(so) | set(sr))
            same = [n for n in names if n in so and n in sr and so[n] == sr[n]]
            sects[var] = (len(same), len(names) - len(same), len(names),
                          [n for n in names if n not in same])
            wo, wr = whole(o), whole(r)
            wholefile[var] = (len(wo), len(wr), ndiff(wo, wr))
            for n in names:
                if not n.startswith(".text."):
                    continue
                fn = n[6:]
                if fn not in funcs:
                    funcs[fn] = {}
                x, y = so.get(n), sr.get(n)
                if x is None:
                    funcs[fn][var] = ("missing-orig", 0, len(y or b""), 0)
                elif y is None:
                    funcs[fn][var] = ("missing-rebuilt", len(x), 0, len(x))
                else:
                    d = ndiff(x, y)
                    kind = "exact" if d == 0 else ("stub" if len(y) <= len(x) * STUB_RATIO else "diff")
                    funcs[fn][var] = (kind, len(x), len(y), d)
        res[mod] = {"short": short, "funcs": funcs, "whole": wholefile, "sections": sects}
    return res


def cell(st):
    """(kind, original size, rebuilt size, differing bytes) -> table cell"""
    kind, lo, lr, d = st
    if kind == "exact":
        return f"✓ {lo}B"
    if kind == "stub":
        return f"**桩** {lr}B / 原 {lo}B"
    if kind == "missing-orig":
        return "原库无此节"
    if kind == "missing-rebuilt":
        return "重建侧无此节"
    return f"{lr}B / {lo}B（差 {d}）"


def markdown(res):
    L = []
    for mod, short in MODULES:
        m = res[mod]
        L.append(f"### {mod}.o\n")
        L.append("| 目标 | 内容一致的节 / 总节数 | 全文件不同字节（原 / 重建 字节） |")
        L.append("|---|---|---|")
        for var, _ in VARIANTS:
            w = m["whole"][var]
            s = m["sections"][var]
            if w is None or s is None:
                L.append(f"| {var} | （缺对象） | |")
                continue
            L.append(f"| {var} | {s[0]} / {s[2]} | {w[2]}（{w[0]} / {w[1]}） |")
        L.append("")
        L.append("| 函数 | 原库字节 | armv7 | armv8 | g4 |")
        L.append("|---|---|---|---|---|")
        for fn in sorted(m["funcs"], key=lambda f: -m["funcs"][f].get("armv7", ("", 0, 0, 0))[1]):
            st = m["funcs"][fn]
            g = lambda v: cell(st.get(v, ("missing-orig", 0, 0, 0)))  # noqa: E731
            L.append(f"| `{fn}` | {st.get('armv7', ('', 0, 0, 0))[1]} | {g('armv7')} | {g('armv8')} | {g('g4')} |")
        L.append("")
        alldiff = sorted(set(n for v in m["sections"].values() if v for n in v[3]))
        mainl = [n for n in alldiff if not n.startswith((".rel.", ".ARM.exidx."))]
        if mainl:
            L.append("三个目标中不一致的节：" + "、".join(f"`{n}`" for n in mainl)
                     + f"（另有 {len(alldiff) - len(mainl)} 个与之对应的重定位 / 异常索引节随之不同）\n")
    return "\n".join(L)


def opt(name, default=None):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    pos = []
    skip = False
    for a in sys.argv[1:]:
        if skip:
            skip = False
            continue
        if a in ("--json", "--md"):
            skip = True
            continue
        if not a.startswith("--"):
            pos.append(a)
    root = pos[0] if pos else os.path.dirname(here)
    res = collect(root, here)
    if "--json" in sys.argv:
        open(opt("--json"), "w").write(json.dumps(res, indent=1, ensure_ascii=False))
    md = markdown(res)
    if "--md" in sys.argv:
        open(opt("--md"), "w").write(md)
    print(md)


if __name__ == "__main__":
    main()
