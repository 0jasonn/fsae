"""Makes headers includable from C: wraps each `extern "C" {` block's opening and closing lines in #ifdef __cplusplus,
including a one-line `extern "C" <declaration>;` (the linkage then goes on its own guarded line).
Headers that already guard a block are left as they are.

usage: python tools/c_compat_headers.py HEADER...
"""
import re
import sys
from pathlib import Path

OPEN = re.compile(r'^(\s*)extern\s+"C"\s*\{\s*(//.*)?$')
ONE_LINE = re.compile(r'^(\s*)extern\s+"C"\s+(?!\{)')


def code_braces(line, state):
    """Net brace count of a line outside comments, strings and character literals; state tracks /* */ comments."""
    n, i = 0, 0
    while i < len(line):
        c = line[i]
        if state['block']:
            if line.startswith('*/', i):
                state['block'] = False
                i += 1
        elif line.startswith('//', i):
            break
        elif line.startswith('/*', i):
            state['block'] = True
            i += 1
        elif c in '"\'':
            j = i + 1
            while j < len(line) and line[j] != c:
                j += 2 if line[j] == '\\' else 1
            i = j
        elif c == '{':
            n += 1
        elif c == '}':
            n -= 1
        i += 1
    return n


def convert(text):
    lines = text.split('\n')
    out, i, changed = [], 0, False
    while i < len(lines):
        line = lines[i]
        guarded = i > 0 and lines[i - 1].strip() == '#ifdef __cplusplus'
        m = OPEN.match(line)
        if m and not guarded:
            depth, state, j = 1, {'block': False}, i + 1
            while j < len(lines):
                depth += code_braces(lines[j], state)
                if depth == 0:
                    break
                j += 1
            if j == len(lines) or lines[j].strip().split('//')[0].strip() != '}':
                raise ValueError(f'no lone closing brace for the block at line {i + 1}')
            out += ['#ifdef __cplusplus', line, '#endif'] + lines[i + 1:j] + ['#ifdef __cplusplus', lines[j], '#endif']
            i, changed = j + 1, True
            continue
        m = ONE_LINE.match(line)
        if m and not guarded:
            out += ['#ifdef __cplusplus', m.group(1) + 'extern "C"', '#endif', m.group(1) + line[m.end():]]
            changed = True
        else:
            out.append(line)
        i += 1
    return '\n'.join(out), changed


if __name__ == '__main__':
    for name in sys.argv[1:]:
        p = Path(name)
        raw = p.read_bytes().decode()
        new, changed = convert(raw)
        if changed:
            p.write_bytes(new.encode())
            print('converted', name)
