#!/usr/bin/env python3
"""fit.py <root> <module> <original.o> <generator.py> [max indent]

The compiler records line and column of every statement.  The text of a line
determines the relative distances between its columns; the leading whitespace
only shifts them.  For every line of <module>.c whose column set differs from the
original, this script tries indentations 0..max (all unresolved lines at once,
one compile per indentation) and stores the one that reproduces the original
columns in <root>/indent.json, which the generator applies.
Lines that no indentation can match are listed: their text has to be changed.
"""
import json
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cmpobj  # noqa: E402


def cols(path):
    """{(file, line): (line-table column set, inlined-call column set)}"""
    files, rows = cmpobj.linecols(path)
    per = cmpobj.perline(rows)
    calls = cmpobj.callcols(path, files)
    return {k: (set(per.get(k, {})), calls.get(k, set())) for k in set(per) | set(calls)}, files


def fmt(v):
    if v is None:
        return '-'
    return ' '.join(str(c) for c in sorted(v[0])) + ' call:' + ','.join(str(c) for c in sorted(v[1]))


def main():
    root, mod, orig, gen = sys.argv[1:5]
    maxi = int(sys.argv[5]) if len(sys.argv) > 5 else 24
    here = os.path.dirname(os.path.abspath(__file__))
    cmpobj.DD = os.environ.get('LLVM_DWARFDUMP', 'llvm-dwarfdump')
    out = os.path.join(root, mod + '_rebuilt.o')
    A, fa = cols(orig)
    mainfile = mod + '.c'
    ov_path = os.path.join(root, 'indent.json')
    fixed = json.load(open(ov_path)) if os.path.exists(ov_path) else {}

    def build():
        r = subprocess.run([sys.executable, '-I', gen, root], capture_output=True, text=True)
        if r.returncode:
            print(r.stderr[-600:])
            sys.exit(2)
        r = subprocess.run([os.path.join(here, 'ac6.sh'), root, mod, out], capture_output=True, text=True)
        if r.returncode:
            print(r.stderr[-600:])
            sys.exit(2)
        return cols(out)[0]

    B = build()
    bad = sorted(k[1] for k in set(A) | set(B) if k[0] == mainfile and k[1] > 0 and A.get(k) != B.get(k))
    print('lines differing before fitting:', bad)
    unresolved = list(bad)
    for ind in range(maxi + 1):
        if not unresolved:
            break
        for n in unresolved:
            fixed[str(n)] = ind
        json.dump(fixed, open(ov_path, 'w'))
        B = build()
        still = []
        for n in unresolved:
            if A.get((mainfile, n)) == B.get((mainfile, n)):
                pass
            else:
                still.append(n)
                fixed.pop(str(n), None)
        unresolved = still
    if unresolved:
        print('cannot be matched by indentation (text must change):')
        for n in unresolved:
            print('  %4d  orig %s | built %s' % (
                n, fmt(A.get((mainfile, n))), fmt(B.get((mainfile, n)))))
    json.dump(fixed, open(ov_path, 'w'))
    B = build()
    left = sorted(k[1] for k in set(A) | set(B) if k[0] == mainfile and k[1] > 0 and A.get(k) != B.get(k))
    print('lines still differing:', left)
    print('indents fixed:', len(fixed))


if __name__ == '__main__':
    main()
