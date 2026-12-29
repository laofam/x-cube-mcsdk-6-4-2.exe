#!/usr/bin/env python3
"""secdiff.py <a.o> <b.o> <section> [more sections...]

Compares single sections of two object files byte by byte (sizes, number of differing
bytes, first differing offset).  Used to check an IR variant against the original object
without running the whole cmpobj report.
"""
import sys

from elftools.elf.elffile import ELFFile


def sec(path, name):
    with open(path, 'rb') as f:
        elf = ELFFile(f)
        s = elf.get_section_by_name(name)
        if s is None:
            return None
        return s.data()


def main():
    a, b, names = sys.argv[1], sys.argv[2], sys.argv[3:]
    for n in names:
        x, y = sec(a, n), sec(b, n)
        if x is None or y is None:
            print('%-28s missing in %s' % (n, a if x is None else b))
            continue
        pos = [i for i, (p, q) in enumerate(zip(x, y)) if p != q]
        print('%-28s %5d / %5d bytes, %d differing bytes, first at 0x%x' % (
            n, len(x), len(y), len(pos) + abs(len(x) - len(y)), pos[0] if pos else len(x)))


if __name__ == '__main__':
    main()
