#!/usr/bin/env python3
"""cmpobj.py <original.o> <rebuilt.o> [-v]

Compares two ELF object files the way the rebuild needs it:
  * section list, sizes, differing bytes (count + first positions), relocations
  * the DWARF line table: for every file, the set of columns recorded per line
  * .debug_info: every DIE with a declaration (tag, name, file, line) in order
  * symbols (name, size)
Exit status 0 when the files are identical.
"""
import re
import subprocess
import sys

from elftools.elf.elffile import ELFFile

DD = None


def sections(path):
    out = {}
    with open(path, 'rb') as f:
        elf = ELFFile(f)
        for s in elf.iter_sections():
            rel = []
            if s['sh_type'] in ('SHT_REL', 'SHT_RELA'):
                rel = [(r['r_offset'], r['r_info_type'], r['r_info_sym']) for r in s.iter_relocations()]
            out[s.name] = (s.data(), rel)
        st = elf.get_section_by_name('.symtab')
        syms = []
        if st:
            syms = [(s.name, s['st_info']['type'], s['st_shndx'], s['st_size']) for s in st.iter_symbols()]
    return out, syms


def linecols(path):
    lt = subprocess.run([DD, '--debug-line', path], capture_output=True, text=True).stdout
    files, cur, rows, in_rows = {}, None, [], False
    for raw in lt.split('\n'):
        m = re.match(r'^\s*file_names\[\s*(\d+)\]:', raw)
        if m:
            cur = int(m.group(1))
            continue
        m = re.match(r'^\s+name:\s+"(.*)"', raw)
        if m and cur is not None:
            files[cur] = m.group(1)
            cur = None
            continue
        if raw.startswith('Address'):
            in_rows = True
            continue
        m = re.match(r'^0x([0-9a-f]+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s*(.*)$', raw)
        if m and in_rows and 'end_sequence' not in m.group(8):
            rows.append((int(m.group(1), 16), int(m.group(2)), int(m.group(3)), files.get(int(m.group(4)), '?')))
    return files, rows


def perline(rows):
    d = {}
    for ad, ln, col, fn in rows:
        d.setdefault((fn, ln), {}).setdefault(col, 0)
        d[(fn, ln)][col] += 1
    return d


def callcols(path, files):
    """{(file, line): set(call columns)} of the inlined-subroutine DIEs (call_file/line/column)"""
    di = subprocess.run([DD, '--debug-info', path], capture_output=True, text=True).stdout
    out, cur, fidx = {}, None, None
    for raw in di.split('\n'):
        m = re.match(r'^0x([0-9a-f]+):\s+DW_TAG_(\w+)', raw)
        if m:
            cur = None
            if m.group(2) == 'inlined_subroutine':
                cur = {}; fidx = None
            continue
        if cur is None:
            continue
        m = re.match(r'^\s+DW_AT_call_file\s+\((\d+)\)', raw)          # index (DWARF 5)
        if m:
            fidx = int(m.group(1))
        m = re.match(r'^\s+DW_AT_call_file\s+\("?(.*?)"?\)', raw)        # name (DWARF 4)
        if m:
            fidx = m.group(1).replace('\\', '/').split('/')[-1]
            files = {fidx: fidx}
        m = re.match(r'^\s+DW_AT_call_line\s+\((0x[0-9a-f]+|\d+)\)', raw)
        if m:
            v = m.group(1); cur['line'] = int(v, 16) if v.startswith('0x') else int(v)
        m = re.match(r'^\s+DW_AT_call_column\s+\((0x[0-9a-f]+|\d+)\)', raw)
        if m and 'line' in cur and fidx is not None:
            v = m.group(1)
            out.setdefault((files.get(fidx, '?'), cur['line']), set()).add(int(v, 16) if v.startswith('0x') else int(v))
    return out


def dies(path):
    di = subprocess.run([DD, '--debug-info', path], capture_output=True, text=True).stdout
    out, cur = [], {}
    for raw in di.split('\n'):
        m = re.match(r'^0x([0-9a-f]+):\s+(DW_TAG_\w+)', raw)
        if m:
            cur = {'tag': m.group(2)[7:]}
            out.append(cur)
            continue
        m = re.match(r'^\s+DW_AT_name\s+\("?(.*?)"?\)', raw)
        if m and cur:
            cur['name'] = m.group(1)
        m = re.match(r'^\s+DW_AT_decl_file\s+\("?(.*?)"?\)', raw)
        if m and cur:
            cur['file'] = m.group(1).replace('\\', '/').split('/')[-1]
        m = re.match(r'^\s+DW_AT_decl_line\s+\((0x[0-9a-f]+|\d+)\)', raw)
        if m and cur:
            v = m.group(1)
            cur['line'] = int(v, 16) if v.startswith('0x') else int(v)
        m = re.match(r'^\s+DW_AT_(call_line|call_column|byte_size|data_member_location)\s+\((0x[0-9a-f]+|\d+)\)', raw)
        if m and cur:
            v = m.group(2)
            cur[m.group(1)] = int(v, 16) if v.startswith('0x') else int(v)
    return [(d.get('tag'), d.get('name'), d.get('file'), d.get('line'), d.get('byte_size'), d.get('data_member_location'),
             d.get('call_line'), d.get('call_column')) for d in out]


def main():
    global DD
    import os
    DD = os.environ.get('LLVM_DWARFDUMP', 'llvm-dwarfdump')
    a, b = sys.argv[1], sys.argv[2]
    verbose = '-v' in sys.argv[3:]
    sa, ya = sections(a)
    sb, yb = sections(b)
    same = 0
    ndiff = 0
    if list(sa) != list(sb):
        print('SECTION ORDER/NAMES DIFFER')
        print('  only in original:', [n for n in sa if n not in sb])
        print('  only in rebuilt :', [n for n in sb if n not in sa])
        print('  order orig :', ' '.join(sa)[:400])
        print('  order built:', ' '.join(sb)[:400])
    for n in sa:
        if n not in sb:
            continue
        if sa[n] == sb[n]:
            same += 1
            continue
        ndiff += 1
        da, db = sa[n][0], sb[n][0]
        pos = [i for i, (x, y) in enumerate(zip(da, db)) if x != y]
        print('DIFFER %-34s %5d / %5d bytes, %d differing bytes%s' % (
            n, len(da), len(db), len(pos) + abs(len(da) - len(db)),
            ', relocations differ' if sa[n][1] != sb[n][1] else ''))
        if verbose:
            for i in pos[:12]:
                print('        0x%04x: %s -> %s' % (i, da[max(0, i - 4):i + 6].hex(' '), db[max(0, i - 4):i + 6].hex(' ')))
    print('sections identical: %d, different: %d (of %d)' % (same, ndiff, len(sa)))
    if ya != yb:
        print('SYMBOLS DIFFER')
        for x, y in zip(ya, yb):
            if x != y:
                print('   ', x, '|', y)
        if len(ya) != len(yb):
            print('    count', len(ya), len(yb))
    else:
        print('symbols identical (%d)' % len(ya))
    fa, ra = linecols(a)
    fb, rb = linecols(b)
    if fa != fb:
        print('FILE TABLE DIFFERS:', fa, '|', fb)
    pa, pb = perline(ra), perline(rb)
    bad = 0
    for key in sorted(set(pa) | set(pb), key=lambda k: (k[0], k[1])):
        if pa.get(key) != pb.get(key):
            bad += 1
            if bad <= 60 or verbose:
                print('LINE %-14s %4d  orig %s | built %s' % (
                    key[0], key[1],
                    ' '.join('%d' % c if n == 1 else '%d(%d)' % (c, n) for c, n in sorted((pa.get(key) or {}).items())),
                    ' '.join('%d' % c if n == 1 else '%d(%d)' % (c, n) for c, n in sorted((pb.get(key) or {}).items()))))
    print('line-table entries (file,line) with differing columns: %d of %d' % (bad, len(set(pa) | set(pb))))
    if len(ra) != len(rb):
        print('row count differs: orig %d, built %d' % (len(ra), len(rb)))
    da_, db_ = dies(a), dies(b)
    if da_ != db_:
        nb = 0
        for i, (x, y) in enumerate(zip(da_, db_)):
            if x != y:
                nb += 1
                if nb <= 25:
                    print('DIE #%d: orig %s | built %s' % (i, x, y))
        print('DWARF DIEs differing: %d (counts %d / %d)' % (nb, len(da_), len(db_)))
    else:
        print('DWARF DIEs identical (%d)' % len(da_))
    with open(a, 'rb') as f1, open(b, 'rb') as f2:
        d1, d2 = f1.read(), f2.read()
    n = sum(1 for x, y in zip(d1, d2) if x != y) + abs(len(d1) - len(d2))
    print('whole file: %d / %d bytes, %d differing bytes -> %s' % (len(d1), len(d2), n, 'IDENTICAL' if n == 0 else 'different'))
    sys.exit(0 if n == 0 else 1)


if __name__ == '__main__':
    main()
