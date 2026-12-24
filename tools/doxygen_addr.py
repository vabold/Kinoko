#!/usr/bin/env python3
"""Checks the case of Doxygen @addr commands:

    @addr{0x805A0B2C}            Hex digits are uppercase, the 0x prefix is lowercase
    @addr{Inlined in 0x805A0B2C} Starts with a capital letter

Usage: doxygen_addr.py [paths...]   (defaults to include/ and source/)
Exits with status 1 if any @addr has the wrong case.
"""

import os
import re
import sys
from pathlib import Path

EXTENSIONS = {'.cc', '.hh'}

# "@addr{Inlined in 0x805A0B2C}" --> "Inlined in 0x805A0B2C"
ADDR_RE = re.compile(r'[@\\]addr\{([^}]*)\}')
HEX_RE = re.compile(r'\b0[xX][0-9A-Fa-f]+\b')


def check_addr(content):
    """Returns error messages for the text inside one @addr{...} comment"""
    errors = []
    text = content.strip()

    if text and text[0].isalpha() and not text[0].isupper():
        errors.append(
            f'@addr{{{content}}}: first word must be capitalized ("{text[0].upper()}{text[1:]}")')

    for match in HEX_RE.finditer(content):
        addr = match.group(0)
        fixed = '0x' + addr[2:].upper()

        if addr != fixed:
            errors.append(
                f'@addr{{{content}}}: address must be uppercase ("{fixed}")')

    return errors


def iter_files(paths):
    for path in paths:
        path = Path(path)

        if path.is_file():
            yield path
        else:
            yield from sorted(p for p in path.rglob('*') if p.suffix in EXTENSIONS)


def main(argv):
    paths = argv[1:] or ['include', 'source']
    count = 0

    for path in iter_files(paths):
        lines = path.read_text(encoding='utf-8').splitlines()

        for line_no, line in enumerate(lines, 1):
            for match in ADDR_RE.finditer(line):
                for message in check_addr(match.group(1)):
                    count += 1
                    print(f'File: {path} | line: {line_no} | {message}')

    if count:
        print(f'\n{count} incorrectly-cased @addr comment(s)', file=sys.stderr)
        return 1

    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
