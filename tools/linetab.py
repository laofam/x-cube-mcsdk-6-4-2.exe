#!/usr/bin/env python3
"""linetab.py <object> <llvm-dwarfdump> [--rows [first last]]

DWARF line table of an object, split by source file.

default : for every file, "line: columns" (a column followed by (n) occurs n times)
--rows  : the full row list (section, address, line, column, file, flags), optionally
          limited to line numbers first..last
"""
import re
import subprocess
import sys
from collections import OrderedDict


def parse(obj, dd):
    lt = subprocess.run([dd, '--debug-line', obj], capture_output=True, text=True).stdout
    files = {}
    dirs = {}
    rows = []
    sec = ''
    i = 0
    L = lt.split('\n')
    while i < len(L):
        raw = L[i]
        m = re.match(r'^(\S.*):$', raw)
        if m and 'contents' not in raw and not raw.startswith('0x'):
            sec = raw[:-1]
        m = re.match(r'^\s*(?:the_directory_table|include_directories)\[\s*(\d+)\]\s*=\s*"?([^"\n]*)"?', raw)
        if m:
            dirs[int(m.group(1))] = m.group(2)
        m = re.match(r'^\s*file_names\[\s*(\d+)\]:', raw)
        if m:
            idx = int(m.group(1))
            name = d = ''
            for j in range(i + 1, min(i + 6, len(L))):
                mm = re.match(r'^\s+name:\s+"(.*)"', L[j])
                if mm:
                    name = mm.group(1)
                mm = re.match(r'^\s+dir_index:\s+(\d+)', L[j])
                if mm:
                    d = mm.group(1)
            files[idx] = (name, d)
        m = re.match(r'^0x([0-9a-f]+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s*(.*)$', raw)
        if m:
            fl = [f for f in ('is_stmt', 'prologue_end', 'epilogue_begin', 'end_sequence') if f in m.group(8)]
            rows.append((sec, int(m.group(1), 16), int(m.group(2)), int(m.group(3)), int(m.group(4)), fl))
        i += 1
    return files, dirs, rows


def main():
    obj, dd = sys.argv[1], sys.argv[2]
    files, dirs, rows = parse(obj, dd)
    print('files:')
    for k in sorted(files):
        print('  [%d] %s  (dir %s = %s)' % (k, files[k][0], files[k][1], dirs.get(int(files[k][1]), '?')))
    if '--rows' in sys.argv:
        a = sys.argv.index('--rows')
        lo = int(sys.argv[a + 1]) if len(sys.argv) > a + 1 else 0
        hi = int(sys.argv[a + 2]) if len(sys.argv) > a + 2 else 10 ** 9
        last = None
        for sec, ad, ln, col, f, fl in rows:
            if lo <= ln <= hi:
                if sec != last:
                    print('== %s' % sec)
                    last = sec
                if 'end_sequence' in fl:
                    print('   ---- end')
                else:
                    print('   %6d  L%-4d C%-3d f%d %s' % (ad, ln, col, f, ' '.join(fl)))
        return
    per = OrderedDict()
    for sec, ad, ln, col, f, fl in rows:
        if 'end_sequence' in fl:
            continue
        d1 = per.setdefault(f, OrderedDict())
        d2 = d1.setdefault(ln, OrderedDict())
        d2[col] = d2.get(col, 0) + 1
    for f in per:
        print('file [%d] %s' % (f, files.get(f, ('?', '?'))[0]))
        for ln in per[f]:
            print('  %4d  %s' % (ln, ' '.join('%d' % c if n == 1 else '%d(%d)' % (c, n) for c, n in sorted(per[f][ln].items()))))


if __name__ == '__main__':
    main()
