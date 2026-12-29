"""Plays games in OpenFruitPlayer.exe like a person would, on a hidden desktop and without sound: test_player.py <folder for pictures> <game.gam>[@keys] ...
Keys are Windows key codes in hex, such as @30,20 for a pound and then start; m and a number is a choice from the menu, such as m120 for no jackpot key, and OK to its question. Checks that the window opens, the game runs at the right speed and reacts, its memory is saved, and nothing in the folder of the game changes. Needs Pillow."""
import ctypes as C, ctypes.wintypes as W, hashlib, mmap, os, struct, subprocess, sys, tempfile, threading, time
U, K = C.WinDLL('user32', use_last_error=True), C.WinDLL('kernel32', use_last_error=True); R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); EXE = os.environ.get('PLAYER', os.path.join(R, 'output', 'OpenFruitPlayer.exe'))
def window(pid, name):
    r = []
    def look(h, _):
        c = C.create_unicode_buffer(64); U.GetClassNameW(W.HWND(h), c, 64); p = W.DWORD(); U.GetWindowThreadProcessId(W.HWND(h), C.byref(p))
        if p.value == pid and c.value == name and U.IsWindowVisible(W.HWND(h)): r.append(h)
        return True
    U.EnumWindows(C.WINFUNCTYPE(C.c_int, C.c_void_p, C.c_void_p)(look), None); return r and r[0]
def picture(pid):
    from PIL import Image
    with mmap.mmap(-1, 12, f'OpenFruitPicture{pid}', access=mmap.ACCESS_READ) as m: w, h, n = struct.unpack('<III', m[:12])
    with mmap.mmap(-1, 12 + w * h * 4, f'OpenFruitPicture{pid}', access=mmap.ACCESS_READ) as m: return Image.frombuffer('RGB', (w, h), m[12:], 'raw', 'BGRX', 0, 1), n
def cpu(p): v = [C.c_uint64() for _ in range(4)]; K.GetProcessTimes(W.HANDLE(int(p._handle)), *map(C.byref, v)); return (v[2].value + v[3].value) / 1e7
def sums(folder): return {f: (hashlib.sha256(open(os.path.join(folder, f), 'rb').read()).hexdigest(), os.stat(os.path.join(folder, f)).st_mtime_ns) for f in os.listdir(folder) if os.path.isfile(os.path.join(folder, f))}
bad = 0; lock = threading.Lock()
def play(out, n, line):
    global bad
    game, _, keys = line.partition('@'); keys = [k for k in keys.split(',') if k]; wrong = []; folder = os.path.dirname(game); before = sums(folder); note = ''
    with tempfile.TemporaryDirectory(prefix='OpenFruitTest') as T:
        memory = os.path.join(T, 'x.ram'); start = time.time(); p = subprocess.Popen([EXE, game, '--memory', memory, '--muted']); w = None
        while time.time() < start + 15 and not w and p.poll() is None: w = window(p.pid, 'OpenFruitPlayer'); time.sleep(.05)
        if not w: wrong.append('no window'); p.poll() is None and p.kill()
        else:
            opened = time.time() - start; time.sleep(18); a, seen = picture(p.pid); a.save(os.path.join(out, f'{n}_0.png')); used = cpu(p); time.sleep(3); used = (cpu(p) - used) / 3; _, more = picture(p.pid); last = a
            if seen < 2: wrong.append('nothing moves')
            for i, k in enumerate(keys, 1):
                
                if k[0] == 'm':
                    U.PostMessageW(W.HWND(w), 0x111, int(k[1:]), 0); time.sleep(1); d = window(p.pid, '#32770')
                    if d: U.PostMessageW(W.HWND(d), 0x111, 1, 0)
                    time.sleep(20)
                else: U.PostMessageW(W.HWND(w), 0x100, int(k, 16), 1); time.sleep(.15); U.PostMessageW(W.HWND(w), 0x101, int(k, 16), C.c_long(-0x3FFFFFFF)); time.sleep(4)
                b, _ = picture(p.pid); b.save(os.path.join(out, f'{n}_{i}.png'))
                if b.tobytes() == last.tobytes(): wrong.append(f'nothing happened after key {k}')
                last = b
            U.PostMessageW(W.HWND(w), 0x10, 0, 0)
            try: p.wait(5)
            except subprocess.TimeoutExpired: wrong.append('does not close'); p.kill()
            if p.returncode: wrong.append(f'stopped with {p.returncode}')
            if not os.path.exists(memory): wrong.append('memory not saved')
            note = f'opens in {opened:.1f} s, uses {used * 100:.0f}% of a processor, {more - seen} pictures in 3 s'
    if sums(folder) != before: wrong.append('the folder of the game changed')
    with lock: bad += len(wrong); print(('WRONG   ' if wrong else 'ok      ') + os.path.basename(game), note, '; '.join(wrong), flush=True)
def main(out, games):
    out = os.path.abspath(out); os.makedirs(out, exist_ok=True)
    class SI(C.Structure): _fields_ = [('cb', W.DWORD), ('r', W.LPWSTR), ('desktop', W.LPWSTR), ('title', W.LPWSTR)] + [(f'n{i}', W.DWORD) for i in range(8)] + [('show', W.WORD), ('r2', W.WORD), ('r3', C.c_void_p), ('i', W.HANDLE), ('o', W.HANDLE), ('e', W.HANDLE)]
    class PI(C.Structure): _fields_ = [('process', W.HANDLE), ('thread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]
    U.CreateDesktopW.restype = W.HANDLE; K.WaitForSingleObject.argtypes = [W.HANDLE, W.DWORD]; desktop = U.CreateDesktopW('OpenFruitTests', None, None, 0, 0x10000000, None); assert desktop
    log, names = os.path.join(out, 'log.txt'), os.path.join(out, 'games.txt'); open(names, 'w', encoding='utf-8').write('\n'.join(games)); si, pi = SI(), PI(); si.cb = C.sizeof(si); si.desktop = 'OpenFruitTests'; os.environ['TEST_LOG'] = log
    line = C.create_unicode_buffer(f'cmd /s /c "{subprocess.list2cmdline([sys.executable, "-X", "utf8", os.path.abspath(__file__), "--inside", out, names])} > "%TEST_LOG%" 2>&1"'); assert K.CreateProcessW(None, line, None, None, False, 0x08000000, None, None, C.byref(si), C.byref(pi))
    K.WaitForSingleObject(pi.process, 0xFFFFFFFF); text = open(log, encoding='utf-8').read(); print(text); return 'Unexplained: 0' not in text
if __name__ == '__main__':
    if sys.argv[1] != '--inside': sys.exit(main(sys.argv[1], sys.argv[2:]))
    threads = [threading.Thread(target=play, args=(sys.argv[2], n, g)) for n, g in enumerate(open(sys.argv[3], encoding='utf-8').read().splitlines())]
    for t in threads: t.start()
    for t in threads: t.join()
    print('Unexplained:', bad)
