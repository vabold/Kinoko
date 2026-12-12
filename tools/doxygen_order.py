#!/usr/bin/env python3
"""Checks that Doxygen comments appear in the same order (first-to-last):

    @addr, @brief, @tparam, @param, @return, @pre, @details,
    then @warning / @note / @see / @todo / @bug / @desync / @unused in any order

Only tags at the start of a comment line count, so inline commands such as @ref are skipped. Tags
not in RANKS may appear anywhere.

Usage: doxygen_order.py [paths...]   (defaults to include/ and source/)
Exits with status 1 if any block is out of order.
"""

import os
import re
import sys
from pathlib import Path

RANKS = {
    'addr': 0,
    'brief': 1,
    'copybrief': 1,
    'tparam': 2,
    'param': 3,
    'return': 4,
    'returns': 4,
    'result': 4,
    'retval': 4,
    'pre': 5,
    'details': 6,
    'copydetails': 6,
    'warning': 7,
    'note': 7,
    'see': 7,
    'todo': 7,
    'bug': 7,
    'desync': 7,
    'unused': 7,
}

ORDER_TEXT = ('@addr, @brief, @tparam, @param, @return, @pre, @details, '
              'then @warning/@note/@see/@todo/@bug/@desync/@unused')

EXTENSIONS = {'.c', '.h', '.cc', '.hh', '.cpp', '.hpp'}

# "@details Foo" --> "details"
TAG_RE = re.compile(r'^[@\\](\w+)')

# Blocks to ignore
VERBATIM_START_RE = re.compile(r'[@\\](code|verbatim)\b|[@\\]f([\[{$(])')
VERBATIM_END = {
    'code': re.compile(r'[@\\]endcode\b'),
    'verbatim': re.compile(r'[@\\]endverbatim\b'),
    '[': re.compile(r'[@\\]f\]'),
    '{': re.compile(r'[@\\]f\}'),
    '$': re.compile(r'[@\\]f\$'),
    '(': re.compile(r'[@\\]f\)'),
}


def comment_blocks(lines):
    """Yields (start_line, [(line_no, text)]) for Doxygen comments starting with `///` or `/**`"""
    block = []
    i = 0
    while i < len(lines):
        stripped = lines[i].strip()
        if stripped.startswith('///') and not stripped.startswith('///<'):
            block.append((i + 1, stripped[3:].strip()))
            i += 1
            continue

        if block:
            yield block
            block = []

        if (stripped.startswith('/**') or stripped.startswith('/*!')) and \
                not stripped.startswith('/**<') and not stripped.startswith('/*!<'):
            text = stripped[3:]
            j = i

            while True:
                end = text.find('*/')
                body = text if end == -1 else text[:end]
                body = body.strip()

                if body.startswith('*'):
                    body = body[1:].strip()

                block.append((j + 1, body))

                if end != -1 or j + 1 >= len(lines):
                    break

                j += 1
                text = lines[j].strip()

            yield block
            block = []
            i = j + 1
            continue

        i += 1

    if block:
        yield block


def scan_verbatim(text, verbatim_end):
    """Scans one line for verbatim blocks opening and closing.

    verbatim_end is the end pattern of the block open at the start of the line, or None. Returns the
    end pattern of the block still open at the end of the line, or None.
    """
    pos = 0
    while True:
        if verbatim_end is not None:
            end = verbatim_end.search(text, pos)

            if not end:
                return verbatim_end

            pos = end.end()
            verbatim_end = None

        start = VERBATIM_START_RE.search(text, pos)

        if not start:
            return None

        verbatim_end = VERBATIM_END[start.group(1) or start.group(2)]
        pos = start.end()


def check_block(block):
    """Returns (line_no, message) for the first out-of-order tag in one block, or None."""
    verbatim_end = None
    # (rank, tag, line_no) of the highest-ranked tag seen so far
    highest = None

    for line_no, text in block:
        match = TAG_RE.match(text)

        if verbatim_end is None and match:
            tag = match.group(1)
            rank = RANKS.get(tag)

            if rank is not None:
                if highest is not None and rank < highest[0]:
                    return (line_no, f'@{tag} must come before @{highest[1]} '
                            f'(line {highest[2]}); expected order is {ORDER_TEXT}')

                if highest is None or rank > highest[0]:
                    highest = (rank, tag, line_no)

        verbatim_end = scan_verbatim(text, verbatim_end)

    return None


def iter_files(paths):
    for path in paths:
        path = Path(path)

        if path.is_file():
            yield path
        else:
            yield from sorted(p for p in path.rglob('*') if p.suffix in EXTENSIONS)


def main(argv):
    paths = argv[1:] or ['include', 'source']
    in_ci = os.environ.get('GITHUB_ACTIONS') == 'true'
    count = 0

    for path in iter_files(paths):
        file = path.as_posix()
        lines = path.read_text(encoding='utf-8').splitlines()

        for block in comment_blocks(lines):
            error = check_block(block)

            if error is None:
                continue

            line_no, message = error
            count += 1

            if in_ci:
                print(
                    f'::error file={file},line={line_no},title=Doxygen tag order::{message}')
            else:
                print(f'{file}:{line_no}: {message}')

    if count:
        print(f'\n{count} Doxygen comment block(s) out of order',
              file=sys.stderr)
        return 1

    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
