#!/usr/bin/env python3
"""build.py <build folder>: compiles and links the program with ninja. (build.sh prepares the tree and runs this.)

The compiler works in <build folder>/tree: red_two, aurora, starlet, src and maker (this folder's) and lib (the libraries). The sources keep the names they have from there, because the counts know the functions by them."""
import glob, os, shutil, subprocess, sys

build = os.path.abspath(sys.argv[1])
v = os.environ.get('CLANG', '')
COUNT = os.environ.get('COUNT') == '1'      # a program that counts what runs
kind = '.count' if COUNT else ''
os.chdir(build + '/tree')

# (the last option here and --fix-cortex-a53-843419 below go round two faults of these processors)
target = '--target=aarch64-linux-gnu --sysroot=../sysroot -mcpu=cortex-a53 -mfix-cortex-a53-835769'
library = f'{target} -O3 -DNDEBUG -ffile-prefix-map={build}=. -D_GLIBCXX_GTHREAD_USE_WEAK=0'   # (there are always threads)
own = f'{library} -gline-tables-only -fno-pie -fno-stack-protector -fno-math-errno -ffunction-sections -pthread'
version = open('red_two/VERSION').read().strip()
imgui = '-DIMGUI_ENABLE_FREETYPE -DIMGUI_USER_CONFIG=\'"aurora/imgui_config.h"\''
rcheevos = '-DRC_CLIENT_SUPPORTS_HASH'
flags = (own + ' ' + ' '.join('-I' + p for p in '''red_two/src/runtime aurora/lib aurora/include starlet/include lib/fmt/include ../sdl/include-revision lib/sdl/include
             lib/xxhash lib/imgui lib/zstd/lib red_two/extern/rcheevos/include red_two/extern/qrcodegen lib/png lib/zlib lib/json/include lib/abseil src/stand-ins'''.split())
         + f' -DR2_VERSION=\'"{version}"\' {imgui} {rcheevos}'
           ' -DAURORA -DTARGET_PC=1 -D_LARGEFILE64_SOURCE=1 -DIMGUI_IMPL_OPENGL_ES3 -DMESA_EGL_NO_X11_HEADERS -DEGL_NO_X11')
cpp = '-std=gnu++20 -Wno-deprecated-volatile'
counts = ''
if COUNT:
    counts = ' -fprofile-generate'
elif os.path.exists('../counts.profdata'):
    counts = ' -fprofile-use=../counts.profdata -Wno-profile-instr-unprofiled -Wno-profile-instr-out-of-date -Wno-backend-plugin -fsplit-machine-functions'
game = cpp + ' -ffp-contract=off -fno-strict-aliasing' + counts
starlet = '-std=c++17 -Istarlet/src/gx' + counts

units = [(f'red_two/src/runtime/{n}.cpp', game) for n in '''main cpu events pacing threads sjlj vm interp profiler audio hle_musyx hle_os hle_game input gyro settings mods
    codes card_image dolphin_import savestate hotkeys achievements ra_phone ra_web_login http update cpu_speed discord save_sync recomp_saves_client memory
    disc_reader hw/gx_fifo hw/hw gfx/menu gfx/button_icons gfx/touch gfx/tex_dump'''.split()]
units += [(f, game) for f in ['red_two/src/common/disc_image.cpp'] + sorted(glob.glob('src/*.cpp'))]
units += [(f'starlet/src/gx/{n}.cpp', starlet) for n in '''cook cook_queue decoder depth direct display_copy draw efb_clear efb_format fast_shader indirect
    line_point pixel raster sampling state sync_stats tev texture texture_copy texture_pack transform vertex vertex_stream gles/direct gles/program_builder
    gles/program_cache gles/program_list gles/renderer'''.split()]
# Of Aurora only the window, the pads and the messages; its renderer (Dawn) is not part of this port.
units += [(f'aurora/lib/{n}.cpp', cpp) for n in '''aurora device gamepad io logging system_info thread time window input/binding input/names input/capture
    input/router input/sdl_input input/source_state input/legacy input/port input/profiles dolphin/pad/pad'''.split()]
units += [('lib/imgui/backends/imgui_impl_opengl3.cpp', cpp)]

# The libraries, with the options that their own builds give them; of FreeType and Abseil only what the program uses.
every = lambda *patterns: sorted(f for p in patterns for f in glob.glob(p))
zlib = '-DHAVE_UNISTD_H=1 -DHAVE_STDARG_H=1 -D_LARGEFILE64_SOURCE=1 -Ilib/zlib'
libraries = {
    'zlib': ('-fPIC ' + zlib, [f for f in every('lib/zlib/*.c') if '/gz' not in f]),
    'png': (f'-fPIC {zlib} -DPNG_ARM_NEON_OPT=2 -Ilib/png -Isrc/stand-ins', [f for f in every('lib/png/*.c', 'lib/png/arm/*.c') if f[8:] not in ('example.c', 'pngtest.c')]),
    'zstd': ('-DXXH_NAMESPACE=ZSTD_ -DZSTD_LEGACY_SUPPORT=5 -DZSTD_MULTITHREAD -DZSTD_DISABLE_ASM', every(*(f'lib/zstd/lib/{d}/*.c' for d in ('common', 'compress', 'decompress', 'legacy')))),
    'xxhash': ('', ['lib/xxhash/xxhash.c']),
    'freetype': (f'-fPIC -fvisibility=hidden {zlib} -DHAVE_FCNTL_H=1 -DFT2_BUILD_LIBRARY -DFT_CONFIG_OPTION_SYSTEM_ZLIB -Ilib/freetype/include',
                 [f'lib/freetype/{f}.c' for f in '''src/autofit/autofit src/base/ftbase src/base/ftbitmap src/base/ftdebug src/base/ftinit src/base/ftmm src/base/ftsynth src/bdf/bdf
                     src/cff/cff src/cid/type1cid src/gzip/ftgzip src/lzw/ftlzw src/pcf/pcf src/pfr/pfr src/psaux/psaux src/pshinter/pshinter src/psnames/psnames src/raster/raster
                     src/sdf/sdf src/sfnt/sfnt src/smooth/smooth src/svg/svg src/truetype/truetype src/type1/type1 src/type42/type42 src/winfonts/winfnt builds/unix/ftsystem'''.split()]),
    'fmt': ('-fPIC -Ilib/fmt/include', ['lib/fmt/src/format.cc']),
    'abseil': ('-fPIC -Ilib/abseil', [f'lib/abseil/absl/{f}.cc' for f in 'hash/internal/city hash/internal/hash hash/internal/low_level_hash container/internal/raw_hash_set'.split()]),
    'imgui': (f'-fPIC {imgui} -Iaurora/include -Ilib/imgui -Ilib/freetype/include -Ilib/sdl/include',
              [f'lib/imgui/{f}.cpp' for f in 'imgui imgui_draw imgui_tables imgui_widgets misc/freetype/imgui_freetype backends/imgui_impl_sdl3'.split()] + ['aurora/lib/imgui_config.cpp']),
    'rcheevos': (f'{rcheevos} -Ired_two/extern/rcheevos/include', every(*(f'red_two/extern/rcheevos/src/{d}/*.c' for d in ('rapi', 'rcheevos', 'rhash')))
                 + [f'red_two/extern/rcheevos/src/rc_{f}.c' for f in 'client compat util version'.split()]),
    'qrcodegen': ('', ['red_two/extern/qrcodegen/qrcodegen.c']),
}

link = f'clang++{v} {own} --ld-path={shutil.which("ld.lld" + v)} -static-libstdc++ -static-libgcc -no-pie'
objects, program = f'../obj{kind}', f'../out/red_two{kind}'
out = ['ninja_required_version = 1.5', 'builddir = ..', f'flags = {flags}', f'library = {library}',
       'rule compile', f'  command = clang{v} $options -MD -MF $out.d -c $in -o $out', '  depfile = $out.d', '  deps = gcc', '  description = $in',
       'rule archive', f'  command = rm -f $out && llvm-ar{v} rcs $out $in', '  description = $out',
       'rule link', f'  command = {link} -rdynamic -o $out @$out.rsp',
       '  rspfile = $out.rsp', '  rspfile_content = $in $end', '  description = $out',
       'rule strip', f'  command = llvm-strip{v} -o $out $in', '  description = $out']
linked = []
for source, more in units:
    linked.append(f'{objects}/{source}.o')
    used = ' | ../counts.profdata' if '-fprofile-use' in more else ''
    out += [f'build {linked[-1]}: compile {source}{used}', f'  options = $flags {more}']
archives = []
for name, (more, sources) in libraries.items():
    members = [f'../obj/{source}.o' for source in sources]
    for source, o in zip(sources, members):
        out += [f'build {o}: compile {source}', f'  options = $library {"-std=gnu11" if source.endswith(".c") else cpp} {more}']
    archives.append(f'../obj/lib{name}.a')
    out.append(f'build {archives[-1]}: archive {" ".join(members)}')
archives.append('../sdl/libSDL3.a')

end = ['-Wl,--build-id=sha1', '-Wl,-z,keep-text-section-prefix', '-Wl,--fix-cortex-a53-843419', *archives, '-lEGL', '-lGLESv2', '-ldl', '-lm', '-lpthread']
if COUNT:
    end += ['-u', '__llvm_profile_runtime', '../count-runtime/libprofile.a']
out += [f'build {program}.symbols: link {" ".join(linked)} | {" ".join(archives)}', f'  end = {" ".join(end)}',
        f'build {program}: strip {program}.symbols']
# What makes the game's code from the player's disc: for the handheld, and for this PC to try it.
recompiler = [f'red_two/src/recompiler/{n}.cpp' for n in 'analysis emit flow ppc'.split()] + ['red_two/src/common/disc_image.cpp', 'maker/prepare.cpp']
default = [program]
more = f"{cpp} -Ired_two/src -Ilib/xxhash -Ilib/zlib -Ilib/zstd/lib"
for name, options, with_, sources in (('prepare', library, f'{link} -Wl,--fix-cortex-a53-843419 -s', []), ('prepare.pc', '-O2', f'clang++{v}', [(s, libraries[n][0]) for n in ('zlib', 'zstd') for s in libraries[n][1]])):
    made = []
    sources = [(s, more) for s in recompiler] + sources
    for source, options_ in sources:
        made.append(f'../obj.{name}/{source}.o')
        out += [f'build {made[-1]}: compile {source}', f'  options = {options} {options_}']
    if name == 'prepare':
        made += ['../obj/libzlib.a', '../obj/libzstd.a']
    out += [f'rule link_{name}', f'  command = {with_} -o $out $in -lpthread', '  description = $out', f'build ../out/{name}: link_{name} {" ".join(made)}']
    default.append(f'../out/{name}')
out += [f'default {" ".join(default)}', '']
ninja = f'../build{kind}.ninja'
open(ninja, 'w').write('\n'.join(out))
sys.exit(subprocess.call(['ninja', '-f', ninja] + (['-j', os.environ['JOBS']] if os.environ.get('JOBS') else [])))
