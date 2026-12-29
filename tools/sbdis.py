#!/usr/bin/env python3
"""dis.py <original.o> <rebuilt.o> <section> [--raw]

Side-by-side disassembly of one section of two object files (instruction text
without addresses), aligned with difflib; lines that differ are marked with "!".
With --raw the raw instruction bytes are shown too.
"""
import difflib
import os
import re
import subprocess
import sys

OD = os.environ.get('LLVM_BINDIR', 'llvm') + '/llvm-objdump'  # --triple: armlink output is not guessed right


def dis(path, sec):
    out = subprocess.run([OD, '-d', '--no-show-raw-insn', '--triple=thumbv7em-none-eabihf', '--mcpu=cortex-m4', '-j', sec, path], capture_output=True,
                       text=True).stdout
    rows = []
    for l in out.split('\n'):
        m = re.match(r'^\s+([0-9a-f]+):\s+(.*)$', l)
        if m:
            t = re.sub(r'\s+', ' ', m.group(2)).strip()
            t = re.sub(r'<[^>]*\+0x[0-9a-f]+>', '', t)      # drop "<func+off>" inside branch targets
            rows.append((m.group(1), t))
    return rows


a, b, sec = dis(sys.argv[1], sys.argv[3]), dis(sys.argv[2], sys.argv[3]), sys.argv[3]
raw = '--raw' in sys.argv
sm = difflib.SequenceMatcher(None, [t for _, t in a], [t for _, t in b], autojunk=False)
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        for k in range(i2 - i1):
            print('   %5s  %-44s %5s  %s' % (a[i1 + k][0], a[i1 + k][1][:44], b[j1 + k][0], b[j1 + k][1][:60]))
    else:
        for k in range(max(i2 - i1, j2 - j1)):
            la = '%5s  %s' % (a[i1 + k][0], a[i1 + k][1][:44]) if i1 + k < i2 else ''
            lb = '%5s  %s' % (b[j1 + k][0], b[j1 + k][1][:60]) if j1 + k < j2 else ''
            print('!  %-51s %s' % (la, lb))
print('orig %d instructions, rebuilt %d' % (len(a), len(b)))
