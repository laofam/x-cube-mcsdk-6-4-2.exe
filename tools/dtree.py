#!/usr/bin/env python3
"""dtree.py <object> <llvm-dwarfdump> [--all] [--func NAME] [--flat]

Condensed view of the DWARF DIE tree of an object file: types with their
members (offset, declaration line/column), functions (return/parameter types,
declaration line), local variables and inlined calls with the line/column at
which they were expanded.  Types are shown by name instead of by offset.
"""
import re
import subprocess
import sys


def main():
    obj, dd = sys.argv[1], sys.argv[2]
    show_all = '--all' in sys.argv
    func = sys.argv[sys.argv.index('--func') + 1] if '--func' in sys.argv else None
    out = subprocess.run([dd, '--debug-info', obj], capture_output=True, text=True).stdout
    dies = []          # (depth, offset, tag, attrs)
    for raw in out.split('\n'):
        m = re.match(r'^0x([0-9a-f]+):(\s*)(DW_TAG_\w+)', raw)
        if m:
            dies.append([(len(m.group(2)) - 1) // 2, int(m.group(1), 16), m.group(3)[7:], []])
            continue
        m = re.match(r'^\s*(<0x([0-9a-f]+)>\s+)?(DW_AT_\w+)\s+(.*)$', raw)
        if m and dies:
            dies[-1][3].append((m.group(3)[6:], m.group(4).strip()))
    names = {}
    for d in dies:
        n = [v for k, v in d[3] if k == 'name']
        if n:
            names[d[1]] = re.sub(r'^\(?"?(.*?)"?\)?$', r'\1', n[0])

    def tname(off):
        m = re.search(r'0x([0-9a-f]+)', off)
        if not m:
            return off
        o = int(m.group(1), 16)
        return names.get(o, '<0x%x>' % o)

    def oname(attrs):
        ao = re.search(r'0x([0-9a-f]+)', val(attrs, 'abstract_origin') or '')
        if ao and int(ao.group(1), 16) in names:
            return names[int(ao.group(1), 16)] + ' (abs)'
        return None

    def val(attrs, key):
        for k, v in attrs:
            if k == key:
                return v
        return None

    skip = {'padding', 'nullptr_type', 'template_type_parameter'}
    for depth, off, tag, attrs in dies:
        ind = '  ' * depth
        a = dict(attrs)
        if tag == 'structure_type' or tag == 'union_type' or tag == 'enumeration_type':
            print('%s%s %s size=%s line=%s:%s' % (ind, tag[:-5], val(attrs, 'name'), val(attrs, 'byte_size'),
                                                val(attrs, 'decl_file'), val(attrs, 'decl_line')))
        elif tag == 'member':
            print('%s  member %-34s %-34s off=%-4s line=%s:%s:%s' % (
                ind, val(attrs, 'name'), tname(val(attrs, 'type') or ''), val(attrs, 'data_member_location'),
                val(attrs, 'decl_file'), val(attrs, 'decl_line'), val(attrs, 'decl_column')))
        elif tag == 'enumerator':
            print('%s  enumerator %s = %s' % (ind, val(attrs, 'name'), val(attrs, 'const_value')))
        elif tag == 'subprogram':
            print('%sfunc %s ret=%s decl=%s:%s:%s link=%s inline=%s' % (
                ind, val(attrs, 'name'), tname(val(attrs, 'type') or ''), val(attrs, 'decl_file'),
                val(attrs, 'decl_line'), val(attrs, 'decl_column'), val(attrs, 'external'), val(attrs, 'inline')))
        elif tag == 'formal_parameter':
            print('%s  param %-30s %s' % (ind, val(attrs, 'name') or oname(attrs), tname(val(attrs, 'type') or '')))
        elif tag == 'variable':
            if depth <= 2 or show_all:
                print('%svar %-30s %s decl=%s:%s:%s' % (ind, val(attrs, 'name'), tname(val(attrs, 'type') or ''),
                                                     val(attrs, 'decl_file'), val(attrs, 'decl_line'), val(attrs, 'decl_column')))
            else:
                print('%s  local %-30s %s decl=%s:%s:%s' % (ind, val(attrs, 'name'), tname(val(attrs, 'type') or ''),
                                                        val(attrs, 'decl_file'), val(attrs, 'decl_line'), val(attrs, 'decl_column')))
        elif tag == 'inlined_subroutine':
            ao = re.search(r'0x([0-9a-f]+)', val(attrs, 'abstract_origin') or '')
            nm = names.get(int(ao.group(1), 16), '?') if ao else '?'
            print('%s  inlined %-28s at line=%s col=%s' % (ind, nm, val(attrs, 'call_line'), val(attrs, 'call_column')))
        elif tag in skip:
            pass
        elif tag in ('lexical_block', 'compile_unit', 'subprogram'):
            pass
        elif show_all:
            print('%s%s %s' % (ind, tag, attrs))


if __name__ == '__main__':
    main()
