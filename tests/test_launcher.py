"""Uses the launcher and the layout editor like a person would, on a hidden and muted desktop: test_launcher.py <folder of one game> [another game ...]
Works in a temporary folder with copies, and deletes it afterwards. Checks that a game plays, its picture is taken, everything is remembered, its layout can be edited, and nothing in the games folder changes. Needs pycaw."""
import ctypes as C, ctypes.wintypes as W, hashlib, os, shutil, stat, subprocess, sys, tempfile, time
U, K = C.WinDLL('user32', use_last_error=True), C.WinDLL('kernel32', use_last_error=True); R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def windows(name=None):
    r = []
    def look(h, _):
        c = C.create_unicode_buffer(64); U.GetClassNameW(W.HWND(h), c, 64); p = W.DWORD(); U.GetWindowThreadProcessId(W.HWND(h), C.byref(p))
        if (c.value == name or name is None) and U.IsWindowVisible(W.HWND(h)): t = C.create_unicode_buffer(200); U.GetWindowTextW(W.HWND(h), t, 200); r.append((h, p.value) if name else (c.value, t.value))
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(look), None); return r
def wait(what, seconds):
    end = time.time() + seconds
    while time.time() < end:
        if v := what(): return v
        time.sleep(.1)
def sums(folder): return {os.path.relpath(os.path.join(a, f), folder): (hashlib.sha256(open(os.path.join(a, f), 'rb').read()).hexdigest(), os.stat(os.path.join(a, f)).st_mtime_ns) for a, _, fs in os.walk(folder) for f in fs}
bad = 0
def check(what, good): global bad; bad += not good; print(('ok      ' if good else 'WRONG   ') + what, flush=True); return good
def inside(T):
    """On the hidden desktop."""
    kind = 'OpenFruitPlayer'; engine = kind + '.exe'
    program, games, data = (os.path.join(T, x) for x in ('program', 'games', 'data')); before = sums(games); os.environ['OPENFRUIT_DATA'] = data; state = lambda: open(os.path.join(data, 'launcher.txt'), encoding='utf-8').read()
    def start(): p = subprocess.Popen([os.path.join(program, 'OpenFruitLauncher.exe')]); w = wait(lambda: windows('OpenFruitLauncher'), 10); check('the launcher opens', w); return p, W.HWND(w[0][0])
    key = lambda k: (U.PostMessageW(window, 0x100, k, 0), time.sleep(.2))
    p, window = start(); check('it finds the games', wait(lambda: os.path.exists(os.path.join(data, 'games.txt')) and len(open(os.path.join(data, 'games.txt'), encoding='utf-8').readlines()) == len(os.listdir(games)), 10))
    key(0x28); key(0x46); check('F makes it a favourite', wait(lambda: '\t1\t0\t' in state(), 3)); key(0x0D)
    game = wait(lambda: windows(kind), 25)
    if check('Enter starts the game', game):
        check('it is remembered as played', wait(lambda: '\t1\t1' in state(), 3)); covers = os.path.join(data, 'covers')
        if check('its picture is taken', wait(lambda: [f for f in os.listdir(covers) if f.endswith('.jpg')], 25)): shutil.copy2(os.path.join(covers, os.listdir(covers)[0]), os.path.join(R, 'output', 'test_launcher.jpg'))
        U.PostMessageW(W.HWND(game[0][0]), 0x10, 0, 0); check('the game closes', wait(lambda: not windows(kind), 10)); check('the time played is remembered', wait(lambda: state().strip().split('\t')[-1] != '0', 5))
    else: print('        windows:', windows(), subprocess.run(['tasklist', '/fi', f'imagename eq {engine}', '/fo', 'csv', '/nh'], capture_output=True, text=True).stdout.strip())
    U.PostMessageW(window, 0x10, 0, 0); check('the launcher closes', wait(lambda: p.poll() is not None, 5) and p.returncode == 0)
    check('its memory is saved in the copy', [f for a, _, fs in os.walk(data) for f in fs if f.endswith('.ram') and time.time() - os.path.getmtime(os.path.join(a, f)) < 60])
    # The layout editor, with the copy: choose everything, move it one to the right, save
    copy = next(os.path.join(a, f) for a, _, fs in os.walk(os.path.join(data, 'games')) for f in fs if f.endswith('.gam')); e = subprocess.Popen([os.path.join(program, engine), '--edit', copy]); found = wait(lambda: windows('OpenFruitEditor'), 15)
    if check('the layout editor opens', found):
        w = W.HWND(found[0][0]); [(U.PostMessageW(w, m, a, 0), time.sleep(.5)) for m, a in ((0x111, 11), (0x100, 0x27), (0x111, 1))]; check('it saves the layout, and keeps the first one', wait(lambda: [f for a, _, fs in os.walk(data) for f in fs if f.endswith('.fml.original')], 15))
        time.sleep(1); U.PostMessageW(w, 0x10, 0, 0); check('it closes without asking', wait(lambda: e.poll() is not None, 5))
    e.poll() is None and e.kill()
    # A game that nobody has tried: the same one with a longer program, so its fingerprint is new. The message comes once
    rom = next(l.split(' ', 1)[1].strip() for l in open(copy, encoding='cp1252') if l.startswith('ROM ')); open(os.path.join(os.path.dirname(copy), rom), 'ab').write(b'x')
    for again in (False, True):
        e = subprocess.Popen([os.path.join(program, engine), copy, '--memory', os.path.join(T, 'x.ram'), '--muted']); found = wait(lambda: windows(kind) or windows('#32770'), 15); box = windows('#32770')
        check('the message about an untested game does not come again' if again else 'a message says that nobody tried this game', bool(found) and bool(box) != again)
        if box: time.sleep(.5); U.PostMessageW(W.HWND(box[0][0]), 0x10, 0, 0)
        w = wait(lambda: windows(kind), 15); check('and it opens', w); w and U.PostMessageW(W.HWND(w[0][0]), 0x10, 0, 0); wait(lambda: e.poll() is not None, 5); e.poll() is None and e.kill()
    # Something wrong: the launcher must not make a silent mistake or stop
    os.rename(os.path.join(program, engine), os.path.join(program, 'x')); p, window = start(); time.sleep(1); key(0x28); key(0x0D); time.sleep(2); check('without the player no game starts, and the launcher stays open', not windows(kind) and p.poll() is None)
    U.PostMessageW(window, 0x10, 0, 0); wait(lambda: p.poll() is not None, 5); p.poll() is None and p.kill()
    check('nothing in the games folder has changed', sums(games) == before); print('Unexplained:', bad); return bad
def writable(f, path, _): os.chmod(path, stat.S_IWRITE); f(path)
def main(*games):
    from pycaw.pycaw import AudioUtilities
    T = tempfile.mkdtemp(prefix='OpenFruitTest'); program = os.path.join(T, 'program'); os.makedirs(program); os.makedirs(os.path.join(T, 'data', 'covers')); os.makedirs(os.path.join(T, 'games'))
    for f in ('OpenFruitPlayer.exe', 'OpenFruitLauncher.exe'): shutil.copy2(os.path.join(R, 'output', f), program)
    for g in games: shutil.copytree(g, os.path.join(T, 'games', os.path.basename(os.path.normpath(g))))
    open(os.path.join(T, 'data', 'launcher.txt'), 'w', encoding='utf-8', newline='\n').write(f'games\t{os.path.join(T, "games")}\n')
    class SI(C.Structure): _fields_ = [('cb', W.DWORD), ('r', W.LPWSTR), ('desktop', W.LPWSTR), ('title', W.LPWSTR)] + [(f'n{i}', W.DWORD) for i in range(8)] + [('show', W.WORD), ('r2', W.WORD), ('r3', C.c_void_p), ('i', W.HANDLE), ('o', W.HANDLE), ('e', W.HANDLE)]
    class PI(C.Structure): _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]
    U.CreateDesktopW.restype = W.HANDLE; K.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]; desktop = U.CreateDesktopW('OpenFruitTests', None, None, 0, 0x10000000, None); assert desktop
    log = os.path.join(T, 'log.txt'); si, pi = SI(), PI(); si.cb = C.sizeof(si); si.desktop = 'OpenFruitTests'; os.environ['TEST_LOG'] = log
    line = C.create_unicode_buffer(f'cmd /s /c "{subprocess.list2cmdline([sys.executable, "-X", "utf8", os.path.abspath(__file__), "--inside", T])} > "%TEST_LOG%" 2>&1"'); assert K.CreateProcessW(None, line, None, None, False, 0x08000000, None, None, C.byref(si), C.byref(pi))
    while K.WaitForSingleObject(pi.process, 100) == 0x102:
        for s in AudioUtilities.GetAllSessions():
            try:
                if s.Process and s.Process.exe().startswith(T): s.SimpleAudioVolume.SetMute(1, None)
            except Exception: pass
    text = open(log, encoding='utf-8').read(); print(text)
    for _ in range(20):
        try: shutil.rmtree(T, onexc=writable); break
        except OSError: time.sleep(.3)
    return 'Unexplained: 0' not in text
if __name__ == '__main__': sys.exit(inside(sys.argv[2]) if sys.argv[1] == '--inside' else main(*sys.argv[1:]))
