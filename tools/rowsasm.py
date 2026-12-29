#!/usr/bin/env python3
"""rowsasm.py <object> <section> [--all]

Prints a section disassembly with, on each instruction, the line-table row that
covers it ("L<line>C<col>" or "." when the row is a continuation of the previous
one; "ep" marks epilogue_begin).  Rows of other sections are ignored.
"""
import os
import re
import subprocess
import sys

B = os.environ.get('LLVM_BINDIR', 'llvm') + '/'
obj, sec = sys.argv[1], sys.argv[2]
alld = '--all' in sys.argv
od = subprocess.run([B + 'llvm-objdump', '-d', '--no-show-raw-insn', '--triple=thumbv7em-none-eabihf', '--mcpu=cortex-m4', '-j', sec, obj],
                      capture_output=True, text=True).stdout
asm = []
for l in od.split('\n'):
    m = re.match(r'^\s+([0-9a-f]+):\s+(.*)$', l)
    if m:
        asm.append((int(m.group(1), 16), re.sub(r'<[^>]*\+0x[0-9a-f]+> ', '', m.group(2).strip())))
# section range from the symbol table: use the section's own address sequence (objects: all sections start at 0),
# so take the line-table sequence whose address range covers the section size
size = max((a for a, _ in asm), default=0) + 2
lt = subprocess.run([B + 'llvm-dwarfdump', '--debug-line', obj], capture_output=True, text=True).stdout
seqs, cur = [], None
for raw in lt.split('\n'):
    m = re.match(r'^0x([0-9a-f]+)\s+(\d+)\s+(\d+)\s+\d+\s+\d+\s+\d+\s*(.*)$', raw)
    if m:
        if cur is None:
            cur = []
            seqs.append(cur)
        cur.append((int(m.group(1), 16), int(m.group(2)), int(m.group(3)), m.group(4)))
        if 'end_sequence' in m.group(4):
            cur = None
best = max(seqs, key=lambda s: sum(1 for a, _, _, _ in s if a <= size) if s else 0)
# choose the sequence that starts at 0 and whose extent is closest to the section size
cands = [s for s in seqs if s and s[0][0] == 0]
best = min(cands, key=lambda s: abs(s[-1][0] - size))
last = None
ri = 0
for a, t in asm:
    while ri + 1 < len(best) and best[ri + 1][0] <= a:
        ri += 1
    ad, ln, col, fl = best[ri]
    if alld or ln:
        tag = 'L%d C%d%s%s' % (ln, col, 'ep' if 'epilogue_begin' in fl else '', '*' if 'prologue_end' in fl else '')
    else:
        tag = '  .  '
    print('%5x  %-52s %s' % (a, t[:52], tag))
