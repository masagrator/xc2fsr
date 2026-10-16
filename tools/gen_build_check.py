#!/usr/bin/env python3
# Reference 71.1
import os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, 'source/program/game.hpp')
OUT = os.path.join(ROOT, 'source/program/build_check.hpp')
TEXT_END = 0x8B4180
WORDS = 4
FPSLOCKER = [(0x46E1D4, 5), (0x46E100, 5), (0x17794C, 2), (0x1D0C4, 1), (0x7009E4, 1), (0x748658, 2), (0x6AAABC, 2)]
LOGO = ['TitleMenu_Update', 'Main_AlignedAlloc', 'NnMain']


def sites():
    src = re.sub(r'//[^\n]*', '', open(GAME).read())
    found = {}
    for decl in re.findall(r'constexpr\s+uintptr_t\s+([^;]*);', src):
        for name, value in re.findall(r'([A-Za-z_]\w*)\s*=\s*(0x[0-9A-Fa-f]+|\d+)', decl):
            v = int(value, 0)
            if 0x10000 <= v < TEXT_END:
                found[name] = v
    return found


def words(img, at, n):
    return list(struct.unpack_from('<%dI' % n, img, at))


def table(name, entries):
    rows = ['        {0x%X, {%s}},' % (at, ', '.join('0x%08X' % w for w in ws)) for at, ws in entries]
    return ['    constexpr CodeWords %s[] = {' % name] + rows + ['    };']


def main():
    img = open(sys.argv[1], 'rb').read()
    found = sites()
    for name in LOGO:
        if name not in found:
            sys.exit('missing ' + name)
    full = sorted({v for v in found.values()})
    lines = ['#pragma once', '// Reference 72.1', '#include <cstdint>', '', 'namespace game {',
             '    struct CodeWords { uintptr_t at; uint32_t w[%d]; };' % WORDS,
             '    struct CodeRun { uintptr_t at; int count; uint32_t w[5]; };', '']
    lines += table('kCheckAll', [(a, words(img, a, WORDS)) for a in full])
    lines += table('kCheckLogo', [(found[n], words(img, found[n], WORDS)) for n in LOGO])
    lines += ['    constexpr CodeRun kFpsLockerSites[] = {']
    for at, n in FPSLOCKER:
        ws = words(img, at, n) + [0] * (5 - n)
        lines.append('        {0x%X, %d, {%s}},' % (at, n, ', '.join('0x%08X' % w for w in ws)))
    lines += ['    };', '}', '']
    open(OUT, 'w').write('\n'.join(lines))
    print('%d sites, %d logo sites, %d FPSLocker runs -> %s' % (len(full), len(LOGO), len(FPSLOCKER), OUT))


main()
