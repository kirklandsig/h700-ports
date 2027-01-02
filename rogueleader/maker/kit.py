#!/usr/bin/env python3
"""kit.py <build folder> <the finished port, with its symbols> <kit> [<compiler>]: puts together what the handheld needs to make the game's code.

Everything here is ours or red_two's. What is made of the disc is made by prepare, on the handheld."""
import hashlib, os, re, shutil, subprocess, sys

build, port, kit, *llvm = (os.path.abspath(p) for p in sys.argv[1:])
here = os.path.dirname(os.path.abspath(__file__))
tree, v = build + '/tree', os.environ.get('CLANG', '')
run = lambda *c: subprocess.run(c, check=True, capture_output=True, text=True).stdout
shutil.rmtree(kit, ignore_errors=True)
os.makedirs(kit + '/include'), os.makedirs(kit + '/config')

# The headers, all in one folder.
for name in 'cstdint', 'cstring', 'cstddef':
    shutil.copy(f'{here}/include/{name}', kit + '/include')
for path in [f'red_two/src/runtime/{n}.h' for n in ('gen', 'ctx', 'sjlj', 'table')] + ['src/loaded.h', 'src/game_code.h']:
    text = open(f'{tree}/{path}').read()
    open(f'{kit}/include/{os.path.basename(path)}', 'w').write(re.sub(r'#include "[^"]*/', '#include "', text))
for name in 'hooks', 'symbols', 'layout':
    shutil.copy(f'{tree}/red_two/config/GSWE64/{name}.txt', kit + '/config')
for name in 'loaded', 'registers':
    shutil.copy(f'{here}/config/{name}.txt', kit + '/config')
for name in 'compile.txt', 'game.profdata':       # (and how often the game's functions ran, recorded on the handheld)
    shutil.copy(f'{here}/{name}', kit)
shutil.copy(build + '/out/prepare', kit)
if llvm:
    shutil.copy(llvm[0], kit + '/llvm')

# The addresses of the port's functions and variables, as an object file: with it the linker needs nothing else of the port.
address, place = {}, None
for line in run('llvm-nm' + v, '--defined-only', '--extern-only', port).splitlines():
    at, kind, name = line.split(None, 2)
    if name == 'r2_game_place':
        place = int(at, 16)
    elif name in ('r2_memset', 'r2_memcpy'):
        address[name[3:]] = int(at, 16)
    elif (name.startswith('_ZN2rt') and 'g_region' not in name and 'kLoaded' not in name) or name == 'rt_setjmp':      # (these two the game's code has itself)
        address[name] = int(at, 16)
note = re.search(r'Build ID: ([0-9a-f]{40})', run('llvm-readelf' + v, '-n', port))
if not place or not note:
    sys.exit('The port has no place for the game\'s code, or no build ID.')
source = ''.join(f'.globl {n}\n.set {n}, {a:#x}\n' for n, a in sorted(address.items()))
source += '.section .rodata,"a"\n.globl r2_port_id\nr2_port_id:\n' + ''.join(f'.byte {b}\n' for b in bytes.fromhex(note[1]))
open(kit + '/port.s', 'w').write(source)
run('clang' + v, '--target=aarch64-linux-gnu', '-c', kit + '/port.s', '-o', kit + '/port.o')
os.remove(kit + '/port.s')
open(kit + '/link.txt', 'w').write(f'-EL -static --image-base={place:#x} -e r2_game --fix-cortex-a53-843419 -z keep-text-section-prefix -z norelro --build-id=none --no-eh-frame-hdr\n')

def digest(names):
    h = hashlib.sha256()
    for n in sorted(names):
        h.update(n.encode() + b'\0' + open(f'{kit}/{n}', 'rb').read() + b'\0')
    return h.hexdigest()[:16]
inputs = [f'include/{n}' for n in os.listdir(kit + '/include')] + [f'config/{n}' for n in os.listdir(kit + '/config')] + ['compile.txt', 'game.profdata']
compiler = 'LLVM {}, {}'.format(*re.search(r'^version=([\d.]+) commit=(\w+)', open(here + '/compiler.sh').read(), re.M).groups())
maker = hashlib.sha256(compiler.encode() + b''.join(open(f'{p}', 'rb').read() for p in [here + '/prepare.cpp'] + sorted(f'{tree}/red_two/src/recompiler/{n}' for n in os.listdir(tree + '/red_two/src/recompiler')))).hexdigest()[:16]
open(kit + '/version', 'w').write(f'{hashlib.sha256((digest(inputs) + maker).encode()).hexdigest()[:16]} {digest(["port.o", "link.txt"])}\n')
# What each object should be, if on_pc.sh has noted it for just these inputs.
if os.path.exists(here + '/objects.txt') and open(here + '/objects.txt').readline().strip() == open(kit + '/version').read().split()[0]:
    shutil.copy(here + '/objects.txt', kit)
else:
    print('objects.txt is not of these inputs: the handheld will have nothing to compare its objects with (on_pc.sh).')
# And what each of these files has to be. (The compiler may be another one than here, if it is not given.)
files = sorted(os.path.relpath(os.path.join(d, n), kit) for d, _, names in os.walk(kit) for n in names)
open(kit + '/files.txt', 'w').write(run(build + '/out/prepare.pc', 'sums', kit, *files))
print(len(address), 'addresses; the game\'s code goes to', hex(place), '; version', open(kit + '/version').read().strip())
