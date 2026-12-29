"""Builds output/OpenFruitLauncher.exe and output/OpenFruitPlayer.exe. Usage: build.py [folder to copy them to]"""
import glob, hashlib, io, os, shutil, subprocess, sys, tempfile, urllib.request, zipfile
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(R, 'output'); os.makedirs(OUT, exist_ok=True)
ZIG = 'zig-x86_64-windows-0.17.1'; ZIG_SUM = 'b03f477a1943673e02aca0f570e8030dffd536ce1f45cbc4d3326ec31159562e'
def compiler():
    folder = os.environ.get('OPENFRUIT_TOOLCHAIN', os.path.join(R, 'toolchain')); exe = os.path.join(folder, ZIG, 'zig.exe')
    if not os.path.exists(exe):
        print('Downloading the compiler, Zig 0.17.1 (100 MB)', flush=True); data = urllib.request.urlopen(f'https://ziglang.org/download/0.17.1/{ZIG}.zip').read()
        if hashlib.sha256(data).hexdigest() != ZIG_SUM: sys.exit('The download of Zig is damaged. Try again.')
        zipfile.ZipFile(io.BytesIO(data)).extractall(folder)
    return exe
zig = compiler()
sources = lambda *path: sorted(glob.glob(os.path.join(R, *path), recursive=True))
WINDOWS = ['-target', 'x86_64-windows-gnu']
def link(name, *args):
    if subprocess.run([zig, 'c++', *WINDOWS, '-municode', '-Wl,--subsystem,windows', '-s', '-o', os.path.join(OUT, name), *args]).returncode: sys.exit('building ' + name + ' failed')
    print('built', os.path.join(OUT, name), flush=True)
def libraries(names): return ['-l' + n for n in names.split()]
# The player: the machines, their processors and chips, drawing, sound, and the layout editor.
def parts(): return [*sources('src', '**', '*.c'), *sources('src', 'cpu', '**', '*.cpp'), *sources('player', '**', '*.cpp'), *sources('third_party', 'ymfm', '*.cpp')]
def compile(folder, files, *more):
    def one(job): i, f = job; o = os.path.join(folder, f'{i}.o'); cpp = f.endswith('.cpp'); return o, subprocess.run([zig, 'c++' if cpp else 'cc', *WINDOWS, *(['-std=c++20'] if cpp else []), '-O2', *(['-w'] if 'third_party' in f else ['-Wall', '-Wextra']), '-fno-sanitize=all', '-fwrapv', *more, '-c', f, '-o', o]).returncode
    with ThreadPoolExecutor(os.cpu_count()) as pool: done = list(pool.map(one, enumerate(files)))
    if any(code for _, code in done): sys.exit('building failed')
    return [o for o, _ in done]
if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as t: link('OpenFruitPlayer.exe', *compile(t, parts()), os.path.join(R, 'player', 'windows', 'player.rc'), *libraries('d2d1 dwrite windowscodecs comdlg32 ole32 uuid user32 gdi32 shell32 dwmapi winmm'))
    link('OpenFruitLauncher.exe', '-std=c++20', '-O2', '-Wall', '-Wextra', *sources('launcher', '*.cpp'), os.path.join(R, 'launcher', 'launcher.rc'), *libraries('d2d1 dwrite windowscodecs ole32 uuid user32 gdi32 shell32 comctl32 dwmapi bcrypt'))
    if len(sys.argv) > 1:
        for f in ('OpenFruitLauncher.exe', 'OpenFruitPlayer.exe'): shutil.copy2(os.path.join(OUT, f), sys.argv[1]); print('copied', f, 'to', sys.argv[1])
