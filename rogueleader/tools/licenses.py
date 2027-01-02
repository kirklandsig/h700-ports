#!/usr/bin/env python3
"""licenses.py <tree> <system root> <engine/SOURCES> <folder>: the licenses of everything that is in the program, one file each and
a list, for whoever passes the program on. (build.sh runs this)"""
import os, re, shutil, subprocess, sys

tree, sysroot, sources, out = sys.argv[1:5]
here = os.path.dirname(os.path.abspath(__file__))


def read(path):
    return open(path, encoding='utf-8', errors='replace').read()


def found(pattern, path):
    return re.search(pattern, read(path), re.M)[1]


def commit(path):   # of a part that red_two takes in as a submodule
    return subprocess.run(['git', '-C', tree + '/red_two', 'rev-parse', 'HEAD:' + path], capture_output=True, text=True, check=True).stdout[:7]


rcheevos, qrcodegen, magic_enum = (tree + p for p in ('/red_two/extern/rcheevos', '/red_two/extern/qrcodegen', '/aurora/include/magic_enum.hpp'))
gpl = read(tree + '/starlet/LICENSE')
# magic_enum's license is the comment at its top
head = '\n'.join(re.sub(r'^// ?', '', line) for line in read(magic_enum).split('\n\n')[0].splitlines())

parts = [   # name, version, address, license, its text, what it does here
    ('Red Two', read(tree + '/red_two/VERSION').strip() + ', changed', 'https://github.com/gminustwo/red_two', 'MIT', read(tree + '/red_two/LICENSE'),
     "translates the game's program to C++ and stands in for the console"),
    ('Starlet', found(r'engine/starlet: base (\w{7})', sources) + ', changed', 'https://github.com/Producdevity/starlet', 'GPL-3.0', gpl, 'draws the picture'),
    ('gekko-recomp', found(r'engine/gekko-recomp: base (\w{7})', sources), 'https://github.com/Producdevity/gekko-recomp', 'GPL-3.0', gpl,
     'its way to see which memory the game wrote (src/pages.cpp)'),
    ('Aurora', commit('extern/aurora') + ', changed', 'https://github.com/encounter/aurora', 'MIT', read(tree + '/aurora/LICENSE'), 'window, pads and messages'),
    ('magic_enum', found(r'version ([\d.]+)', magic_enum), 'https://github.com/Neargye/magic_enum', 'MIT', head[head.index('Licensed'):], 'part of Aurora'),
    ('rcheevos', '.'.join(re.findall(r'#define RCHEEVOS_VERSION_(?:MAJOR|MINOR|PATCH) (\d+)', read(rcheevos + '/src/rc_version.h'))),
     'https://github.com/RetroAchievements/rcheevos', 'MIT', read(rcheevos + '/LICENSE'), 'RetroAchievements'),
    ('QR Code generator', found(r'commit (\w{7})', qrcodegen + '/README.txt'), 'https://github.com/nayuki/QR-Code-generator', 'MIT', read(qrcodegen + '/LICENSE'),
     'the code to sign in with a phone'),
]
of_library = {
    'abseil': ('Abseil', 'Apache-2.0', 'LICENSE', 'hash tables, for Aurora'),
    'fmt': ('fmt', 'MIT', 'LICENSE', 'messages'),
    'freetype': ('FreeType', 'FreeType License', 'docs/FTL.TXT', "the menu's letters"),
    'imgui': ('Dear ImGui', 'MIT', 'LICENSE.txt', 'the menu'),
    'json': ('JSON for Modern C++', 'MIT', 'LICENSE.MIT', 'settings and web services'),
    'png': ('libpng', 'libpng license', 'LICENSE', 'pictures'),
    'sdl': ('SDL', 'zlib license', 'LICENSE.txt src/hidapi/LICENSE-orig.txt src/video/yuv2rgb/LICENSE', 'sound and pads'),
    'xxhash': ('xxHash', 'BSD-2-Clause', 'LICENSE', 'checksums'),
    'zlib': ('zlib', 'zlib license', 'LICENSE', 'packed files'),
    'zstd': ('Zstandard', 'BSD-3-Clause', 'LICENSE', 'packed disc images and saved games'),
}
for line in open(here + '/libraries.txt'):
    if not line.startswith('#'):
        name, version, _, address = line.split()[:4]
        address = address.replace('VERSION', version)
        title, license, texts, use = of_library[name]
        text, *inner = (read(f'{tree}/lib/{name}/{t}').strip() for t in texts.split())   # (and those of code that it has taken in)
        parts.append((title, version, address, license, '\n\n'.join([text] + [f'{"-" * 80}\n\nA part of {title}:\n\n{t}' for t in inner]), use))
parts.append(('GCC runtime', found(r'gcc-13-base_([\d.]+)', sysroot + '/packages.txt'), 'https://launchpad.net/~ubuntu-toolchain-r/+archive/ubuntu/test', 'GPL-3.0 with the GCC Runtime Library Exception',
              read(sysroot + '/usr/share/doc/gcc-13-base/copyright'), 'the C++ library (libstdc++) and libgcc'))

llvm = here + '/../maker/LLVM-LICENSE.txt'
parts.append(('LLVM', found(r'^version=([\d.]+)', here + '/../maker/compiler.sh'), 'https://llvm.org', 'Apache-2.0 with LLVM exceptions', read(llvm),
              "a program of its own (make/llvm): its compiler and linker make the game's code from your disc image"))

shutil.rmtree(out, ignore_errors=True)
os.makedirs(out)
index = '''Star Wars Rogue Squadron II: Rogue Leader for H700 handhelds
https://github.com/kirklandsig/h700-ports

The program is made of the parts below. Starlet is under the GNU General Public License version 3, and so are our own part and the
program as a whole. The address above has the source of all of it and the script that builds it.

Nothing of the game is in here, neither its code nor its data. The handheld makes the game's code from your own disc image at the
first start, with the compiler in the folder "make".

'''
for title, version, address, license, text, use in parts:
    file = re.sub(r'[^\w.+-]+', '_', f'{title}-{version.split(",")[0]}.txt')
    index += f'{title} {version}\n    {use}\n    {license}: {file}\n    {address}\n'
    with open(f'{out}/{file}', 'w', encoding='utf-8') as f:
        f.write(f'{title} {version}\n{address}\nLicense: {license}\n\n{"-" * 80}\n\n{text.strip()}\n')
index += f'''
The few lines of glibc 2.31 that start a program are under the LGPL-2.1 with an exception that lets every program have them.
Portions of this software are copyright (c) {found(r'1996-([0-9]+)', tree + '/lib/freetype/include/freetype/freetype.h')} The FreeType Project (https://freetype.org). All rights reserved.
'''
with open(out + '/README.txt', 'w', encoding='utf-8') as f:
    f.write(index)
