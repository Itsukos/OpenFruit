"""The checks that need no games, for GitHub.
1. The files made by tools/import_*.py are what the scripts make now. 2. src/draw and src/window draw the same as 32-bit and as 64-bit code (scenes.c). 3. The machines that nobody had games for run a small program that copies a button to a lamp, and survive nonsense (boards.cpp).
Run build.py first, it downloads the compiler. Needs nothing else."""
import glob, os, subprocess, sys, tempfile
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def generated():
    files = [f for f in glob.glob(os.path.join(R, 'src', 'cpu', '**', '*'), recursive=True) if os.path.isfile(f)]; read = lambda: {f: open(f, encoding='utf-8').read() for f in files}; before = read()
    for script in sorted(glob.glob(os.path.join(R, 'tools', 'import_*.py'))): subprocess.run([sys.executable, script], check=True, stdout=subprocess.DEVNULL)
    changed = [os.path.relpath(f, R) for f, text in read().items() if text != before[f]]; print('generated files:', len(changed), 'changed', *changed); return len(changed)
def scenes():
    """The same random scenes as a 32-bit and as a 64-bit program."""
    zig = glob.glob(os.path.join(os.environ.get('OPENFRUIT_TOOLCHAIN', os.path.join(R, 'toolchain')), 'zig-*', 'zig.exe'))[0]
    with tempfile.TemporaryDirectory() as t:
        jobs = [(os.path.join(t, a + '.exe'), a) for a in ('x86', 'x86_64')]
        for p in [subprocess.Popen([zig, 'cc', '-target', a + '-windows-gnu', '-O2', '-Wall', '-Wextra', '-Werror', '-fwrapv', '-o', e, os.path.join(R, 'tests', 'scenes.c'), *glob.glob(os.path.join(R, 'src', 'draw', '*.c')), os.path.join(R, 'src', 'window', 'shapes.c'), '-lgdi32']) for e, a in jobs]: assert p.wait() == 0
        out = [subprocess.run([e], capture_output=True, text=True, check=True).stdout.splitlines() for e, _ in jobs]
    different = [(a, b) for a, b in zip(*out) if a != b]; print('32 and 64-bit:', len(out[0]), 'scenes,', len(different), 'different', *different[:3]); return len(different) + (len(out[0]) != len(out[1]) or not out[0])
def boards():
    sys.path.insert(0, R); import build
    with tempfile.TemporaryDirectory() as t:
        exe = os.path.join(t, 'boards.exe'); files = [f for f in build.parts() if os.sep + 'player' + os.sep not in f[len(R):] or os.path.basename(os.path.dirname(f)) in ('machine', 'sound')] + [os.path.join(R, 'tests', 'boards.cpp')]
        subprocess.run([build.zig, 'c++', *build.WINDOWS, '-s', '-o', exe, *build.compile(t, files), '-lgdi32', '-luser32', '-lole32'], check=True); return subprocess.run([exe], timeout=300).returncode != 0
if __name__ == '__main__': sys.exit(1 if generated() + scenes() + boards() else 0)
