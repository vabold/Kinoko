#!/usr/bin/env python3

from glob import glob
import io
import os
import sys
from tools.generate_tests import generate_tests
from vendor.ninja_syntax import Writer

generate_tests()

out_buf = io.StringIO()
n = Writer(out_buf)

file_extension = ''
if sys.platform.startswith('win32'):
    file_extension = '.exe'

n.variable('ninja_required_version', '1.3')
n.newline()

n.variable('builddir', 'build')
n.variable('outdir', 'out')
n.newline()

n.variable('compiler', 'g++')
n.newline()

common_ccflags = [
    '-DREVOLUTION',
    '-ffp-contract=off',
    '-fno-asynchronous-unwind-tables',
    '-fno-exceptions',
    '-fno-rtti',
    '-fshort-wchar',
    '-isystem', '.',
    '-isystem', 'include',
    '-isystem', 'source',
    '-isystem', 'vendor',
    '-isystem', 'build',
    '-std=c++23',
    '-Wall',
    '-Wdouble-promotion',
    '-Werror',
    '-Wextra',
    '-Wno-delete-non-virtual-dtor',
    '-Wno-packed-bitfield-compat',
    '-Wreorder',
    '-Wsuggest-override',
]

target_cflags = [
    '-O3',
    '-ffat-lto-objects',
    '-flto',
    '-fno-math-errno',
    '-fno-trapping-math',
    '--param inline-unit-growth=1000',
]

debug_cflags = [
    '-DBUILD_DEBUG',
    '-O0',
    '-ggdb',
    '-fcheck-new',
    '-fsignaling-nans',
    '-fstack-protector-strong',
]

common_ldflags = []

# Explicitly mark the stack and data as non-executable. macOS does this by default.
if sys.platform.startswith('linux'):
    common_ldflags.append('-Wl,-z,noexecstack')
elif sys.platform.startswith('win32'):
    common_ldflags.append('-Wl,--nxcompat')

target_ldflags = [
    '-flto',
    '-flto-partition=one',
]

n.rule(
    'cc',
    command='$compiler -MD -MT $out -MF $out.d $ccflags -c $in -o $out',
    depfile='$out.d',
    deps='gcc',
    description='CC $out',
)
n.newline()

n.rule(
    'ld',
    command='$compiler $ldflags $in -o $out',
    description='LD $out',
)
n.newline()

version_header = os.path.join('include', 'Version.hh')
version_script = os.path.join('tools', 'generate_version.py')

n.rule(
    'generate_version',
    command=f'{sys.executable} {version_script} $out',
    restat=True,
)
n.newline()

n.build('FORCE', 'phony')
n.newline()

n.build(
    version_header,
    'generate_version',
    implicit=['FORCE', version_script],
)
n.newline()

code_in_files = list(glob('source/**/*.cc', recursive=True))

target_code_out_files = []
debug_code_out_files = []

for in_file in code_in_files:
    _, ext = os.path.splitext(in_file)

    target_out_file = os.path.join('$builddir', in_file + '.o')
    target_code_out_files.append(target_out_file)

    debug_out_file = os.path.join('$builddir', in_file + 'D.o')
    debug_code_out_files.append(debug_out_file)

    n.build(
        target_out_file,
        ext[1:],
        in_file,
        order_only=[version_header],
        variables={
            'ccflags': ' '.join([*common_ccflags, *target_cflags])
        }
    )
    n.newline()

    n.build(
        debug_out_file,
        ext[1:],
        in_file,
        order_only=[version_header],
        variables={
            'ccflags': ' '.join([*common_ccflags, *debug_cflags])
        }
    )
    n.newline()


n.build(
    os.path.join('$outdir', f'kinoko{file_extension}'),
    'ld',
    target_code_out_files,
    variables={
        'ldflags': ' '.join([
            *common_ldflags,
            *target_ldflags,
        ])
    },
)

n.build(
    os.path.join('$outdir', f'kinokoD{file_extension}'),
    'ld',
    debug_code_out_files,
    variables={
        'ldflags': ' '.join([
            *common_ldflags,
        ])
    },
)

n.variable('configure', 'configure.py')
n.newline()

n.rule(
    'configure',
    command=f'{sys.executable} $configure',
    generator=True,
)
n.build(
    'build.ninja',
    'configure',
    implicit=[
        '$configure',
        os.path.join('vendor', 'ninja_syntax.py'),
    ],
)

with open('build.ninja', 'w', encoding="utf-8") as out_file:
    out_file.write(out_buf.getvalue())
n.close()
