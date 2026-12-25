"""Shared file discovery for the Doxygen linters"""

from pathlib import Path

DEFAULT_PATHS = ['include', 'source']


def iter_source_files(paths, extensions):
    """Yields each file in paths, recursing into directories for files with a matching suffix.

    Checks include/ and source/ when paths is empty.
    """
    for path in paths or DEFAULT_PATHS:
        path = Path(path)

        if path.is_file():
            yield path
        else:
            yield from sorted(p for p in path.rglob('*') if p.suffix in extensions)
