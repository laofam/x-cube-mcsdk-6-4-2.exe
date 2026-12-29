#!/usr/bin/env python3
"""locs2.py <object> <function>

Prints the variables of <function> with their DWARF location (register expression
or the ranges of the location list), in DWARF order.
"""
import os
import re
import subprocess
import sys

DD = os.environ.get('LLVM_BINDIR', 'llvm') + '/llvm-dwarfdump'
obj, fn = sys.argv[1], sys.argv[2]
di = subprocess.run([DD, '--debug-info', obj], capture_output=True, text=True).stdout
lo = subprocess.run([DD, '--debug-loc', obj], capture_output=True, text=True).stdout
lists, cur = {}, None
for l in lo.split('\n'):
    m = re.match(r'^0x([0-9a-f]+): *$', l)
    if m:
        cur = int(m.group(1), 16)
        lists[cur] = []
        continue
    m = re.match(r'^\s+\[(0x[0-9a-f]+), (0x[0-9a-f]+)\): (.*)$', l)
    if m and cur is not None:
        lists[cur].append('[%s,%s) %s' % (m.group(1)[2:].rjust(6, '0'), m.group(2)[2:].rjust(6, '0'), m.group(3).strip()))
lines, func, i = di.split('\n'), None, 0
while i < len(lines):
    m = re.match(r'^0x[0-9a-f]+:\s+DW_TAG_(\w+)', lines[i])
    if not m:
        i += 1
        continue
    tag, d, j = m.group(1), {}, i + 1
    while j < len(lines) and not re.match(r'^0x[0-9a-f]+:', lines[j]):
        a = lines[j]
        n = re.match(r'^\s+DW_AT_name\s+\("(.*)"\)', a)
        if n:
            d['name'] = n.group(1)
        n = re.match(r'^\s+DW_AT_location\s+\((.*)$', a)
        if n:
            v = n.group(1).strip()
            d['list'] = int(v.split(':')[0], 16) if v.startswith('0x') else None
            d['loc'] = None if v.startswith('0x') else v.rstrip(')')
        n = re.match(r'^\s+DW_AT_abstract_origin\s+\(0x[0-9a-f]+ "(.*)"\)', a)
        if n:
            d['origin'] = n.group(1)
        j += 1
    if tag == 'subprogram':
        if func == fn:
            break
        func = d.get('name')
    elif func == fn and tag in ('variable', 'formal_parameter'):
        name = d.get('name') or ('@' + d.get('origin', '?'))
        if 'loc' in d:
            print('%-12s %s' % (name, d['loc']))
        elif 'list' in d:
            print('%-12s %s' % (name, ' | '.join(lists.get(d['list'], ['?']))))
        else:
            print('%-12s -' % name)
    i = j
