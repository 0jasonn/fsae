#!/usr/bin/env python3
"""Report function/global names declared in multiple production headers.

This is a lexical review aid, not a C++ type checker. Overloads and conditional
declarations are reported by name. Member variables, local declarations, typedefs,
macros, and include/wip are excluded. Namespace names are qualified.
"""
import argparse
from collections import defaultdict
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|::|[^\s]')


def declarations(source):
    source = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*.*?\*/|//[^\n]*',
                    lambda m: '\n' * m.group().count('\n') if m.group().startswith('/') else m.group(),
                    source, flags=re.S)
    source = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*',
                    lambda m: '\n' * m.group().count('\n'), source, flags=re.M)
    tokens = [(m.group(), source.count('\n', 0, m.start()) + 1)
              for m in TOKEN.finditer(source)]
    scopes = []
    statement = []
    parens = brackets = 0

    def emit(parts):
        prefix = [name for kind, name in scopes if kind in ('namespace', 'class')]
        member = any(kind == 'class' for kind, _ in scopes)
        for name in names(parts, member=member):
            line = next((line for token, line in parts if token == name.lstrip('~')), parts[0][1])
            yield '::'.join(prefix + [name]), line

    def names(parts, member=False):
        words = [t for t, _ in parts]
        if not words or any(t in words for t in ('typedef', 'using')):
            return []
        if words[0] in ('class', 'struct', 'enum', 'union') and len(words) == 2:
            return []
        if '(' in words:
            i = words.index('(')
            # A pointer variable or a function returning a function pointer.
            # Inspect only the outer declarator, never callback parameters.
            if words[i + 1:i + 2] == ['*'] and i + 3 < len(words):
                if member:
                    return []
                if re.fullmatch(r'[A-Za-z_]\w*', words[i + 2]) and words[i + 3] in (')', '('):
                    return [words[i + 2]]
            if (i > 1 or (member and i == 1)) and re.fullmatch(r'[A-Za-z_]\w*', words[i - 1]):
                return [('~' if i > 1 and words[i - 2] == '~' else '') + words[i - 1]]
            return []
        if member:
            return []
        # Split comma-separated variables outside array bounds/initializers.
        groups, group, depth = [], [], 0
        for t in words + [',']:
            if t == ',' and depth == 0:
                groups.append(group)
                group = []
            else:
                group.append(t)
                depth += (t in ('[', '(')) - (t in (']', ')'))
        result = []
        for group in groups:
            group = group[:group.index('=')] if '=' in group else group
            group = group[:group.index('[')] if '[' in group else group
            identifiers = [t for t in group if re.fullmatch(r'[A-Za-z_]\w*', t)]
            if identifiers and (len(identifiers) > 1 or len(groups) > 1):
                result.append(identifiers[-1])
        return result

    for token, line in tokens:
        if token == '{' and parens == 0 and brackets == 0:
            words = [t for t, _ in statement]
            blocked = any(kind == 'body' for kind, _ in scopes)
            if not blocked and 'namespace' in words:
                start = words.index('namespace') + 1
                namespace = ''.join(words[start:]) or '<anonymous>'
                scopes.append(('namespace', namespace))
            elif not blocked and words == ['extern', '"C"']:
                scopes.append(('linkage', ''))
            elif not blocked and words and words[0] in ('class', 'struct', 'union'):
                name = words[1] if len(words) > 1 and re.fullmatch(r'\w+', words[1]) else '<anonymous>'
                scopes.append(('class', name))
            else:
                if not blocked:
                    yield from emit(statement)
                scopes.append(('body', ''))
            statement = []
        elif token == '}' and parens == 0 and brackets == 0:
            if scopes:
                scopes.pop()
            statement = []
        elif token == ';' and parens == 0 and brackets == 0:
            if not any(kind == 'body' for kind, _ in scopes):
                yield from emit(statement)
            statement = []
        else:
            statement.append((token, line))
            parens += (token == '(') - (token == ')')
            brackets += (token == '[') - (token == ']')


def duplicate_declarations(include):
    found = defaultdict(lambda: defaultdict(list))
    for path in sorted(include.rglob('*.h')):
        if 'wip' in path.relative_to(include).parts:
            continue
        for name, line in declarations(path.read_text(encoding='utf-8', errors='replace')):
            found[name][path.relative_to(include).as_posix()].append(line)
    return {name: paths for name, paths in sorted(found.items()) if len(paths) > 1}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--include', type=Path, default=ROOT / 'include')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    duplicates = duplicate_declarations(args.include)
    lines = [f'{len(duplicates)} names declared in multiple headers',
             'Review names, types, and linkage; overloads may be intentional.', '']
    for name, paths in duplicates.items():
        lines.append(name)
        for path, locations in paths.items():
            lines.append(f'  {path}:{", ".join(map(str, locations))}')
    report = '\n'.join(lines) + '\n'
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(report, encoding='utf-8')
        print(f'{lines[0]}; report: {args.report}')
    else:
        print(report, end='')


if __name__ == '__main__':
    main()
