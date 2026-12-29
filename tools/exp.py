#!/usr/bin/env python3
"""exp.py <root> <module> <candidates.txt>

Column experiment with Arm Compiler 6.21.  Every candidate line of <candidates.txt>
is compiled as the statement of its own small function and the columns the compiler
records for it are printed, so that a statement text can be matched against the
columns of the original object file.

Candidate syntax:
  {i}statement     tried with 0..4 leading spaces
  a@@b             "a" and "b" are two source lines of one candidate
Directives (valid for the candidates that follow):
  #sig <signature>   function signature up to "{" (default: fixp_t f(const IMPEDCORR_Handle pHandle,
                     Voltages_Uab_t *pEmf_ab, Currents_Iab_t *pIab_filt, const fixp_t v, const fixpFmt_t fmt) {)
  #pre <code>        declarations put in front of the statement
  #tail <statement>  statement put after the candidate (default: return *(volatile fixp_t *)pHandle;)
  #notail            no tail statement
  #def <text>         a line (e.g. a #define) placed after the includes of the generated file
"""
import os
import re
import subprocess
import sys

W = os.environ.get('MCSDK_RE_WORK', os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
AC = os.environ.get('AC6_HOME', W + '/compiler/ac621_f')
DD = os.environ.get('LLVM_DWARFDUMP', 'llvm-dwarfdump')
DEFAULT_SIG = ('fixp_t f(const IMPEDCORR_Handle pHandle, Voltages_Uab_t *pEmf_ab, Currents_Iab_t *pIab_filt, '
               'const fixp_t v, const fixpFmt_t fmt) {')
DEFAULT_TAIL = 'fixp_t s = 0; for (int k = 0; k < 28; k++) s += ((volatile fixp_t *)pHandle)[k]; return s;'


def cols(obj):
    lt = subprocess.run([DD, '--debug-line', obj], capture_output=True, text=True).stdout
    res, in_rows = {}, False
    for raw in lt.split('\n'):
        if raw.startswith('Address'):
            in_rows = True
            continue
        m = re.match(r'^0x[0-9a-f]+\s+(\d+)\s+(\d+)\s+\d+\s+\d+\s+\d+\s+\d+\s*(.*)$', raw)
        if m and in_rows and 'end_sequence' not in m.group(3):
            res.setdefault(int(m.group(1)), set()).add(int(m.group(2)))
    return res


def main():
    root, mod = sys.argv[1], sys.argv[2]
    sig, pre, tail = DEFAULT_SIG, '', DEFAULT_TAIL
    cands = []
    defs = []
    for raw in [l.rstrip('\n') for l in open(sys.argv[3])]:
        if not raw.strip() or raw.startswith('##'):
            continue
        if raw.startswith('#sig '):
            sig, tail = raw[5:].strip(), DEFAULT_TAIL
            continue
        if raw.startswith('#pre '):
            pre = raw[5:]
            continue
        if raw.startswith('#tail '):
            tail = raw[6:]
            continue
        if raw.startswith('#notail'):
            tail = ''
            continue
        if raw.startswith('#def '):
            defs.append(raw[5:])
            continue
        m = re.match(r'^\{i\}(.*)$', raw)
        vs = [' ' * i + m.group(1) for i in range(0, 5)] if m else [raw]
        for v in vs:
            cands.append((sig, pre, tail, v))
    src = '#include "%s.h"\n#include <string.h>\n' % mod + ''.join(d + '\n' for d in defs)
    linenos = []
    for n, (sig_, pre_, tail_, v) in enumerate(cands):
        src += re.sub(r'\bf\d*\(', 'f%d(' % n, sig_, count=1) + '\n'
        if pre_:
            src += pre_ + '\n'
        first = src.count('\n') + 1
        parts = v.split('@@')
        linenos.append([first + k for k in range(len(parts))])
        src += '\n'.join(parts) + '\n'
        if tail_:
            src += tail_ + '\n'
        src += '}\n'
    os.makedirs(root + '/exp', exist_ok=True)
    c, o = root + '/exp/exp.c', root + '/exp/exp.o'
    open(c, 'w').write(src)
    env = dict(os.environ, ARM_TOOL_VARIANT='ult')
    cmd = [AC + '/bin/armclang', '--target=arm-arm-none-eabi', '-mcpu=cortex-m4', '-mthumb', '-mfpu=fpv4-sp-d16',
           '-mfloat-abi=hard', '-std=c99', '-O3', '-fomit-frame-pointer', '-fshort-enums', '-fshort-wchar',
           '-ffunction-sections', '-g', '-ffreestanding', '-nostdinc', '-isystem', root + '/inc',
           '-isystem', subprocess.run([AC + '/bin/armclang', '-print-resource-dir'], capture_output=True, text=True,
                                      env=env).stdout.strip() + '/include',
           '-I', root + '/source/' + mod + '/include', '-I', root + '/source/fixpmath', '-w', '-c', c, '-o', o]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode:
        print(r.stderr[-1500:])
        sys.exit(2)
    res = cols(o)
    for lns, (sig_, pre_, tail_, v) in zip(linenos, cands):
        for k, part in enumerate(v.split('@@')):
            print('%-104s -> %s' % (part[:104], sorted(res.get(lns[k], []))))


if __name__ == '__main__':
    main()
