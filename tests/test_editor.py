"""Uses the layout editor without a window: test_editor.py <a layout> [another ...]. Works on copies. OpenFruitPlayer.exe is taken from output, or from PLAYER."""
import hashlib, os, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); EXE = os.environ.get('PLAYER', os.path.join(R, 'output', 'OpenFruitPlayer.exe')); PLACE = (0, 46, 940, 788)      # of the layout in the picture
SAVE, UNDO, REDO, COPY, PASTE, TWIN, FRONT, BACK, ADD = 1, 5, 6, 7, 8, 9, 13, 16, 100
def run(layout, png, *steps): return subprocess.run([EXE, '--edit', layout, *('--do=' + s for s in steps), '--test-picture', png], timeout=60).returncode
def test(layout):
    wrong = []; check = lambda what, good: good or wrong.append(what); digest = lambda f: hashlib.sha256(open(f, 'rb').read()).hexdigest(); before = digest(layout)
    with tempfile.TemporaryDirectory(prefix='OpenFruitTest') as T:
        copy, look = os.path.join(T, 'x.fml'), lambda n: Image.open(os.path.join(T, f'{n}.png')).convert('RGB').crop(PLACE).tobytes(); shutil.copyfile(layout, copy); at = lambda n: os.path.join(T, f'{n}.png'); red = at('red'); Image.new('RGB', (40, 20), (255, 0, 0)).save(red)
        check('does not open', run(copy, at(0)) == 0); check('opening writes something', digest(copy) == before and not os.path.exists(copy + '.original'))
        # Item 6 of the list to add is a light, 3 a text, 4 a picture
        make = [f'act,{ADD + 4}', 'set,Left,10', 'set,Top,10', 'set,Width,200', 'set,Height,100', f'set,Picture,{red}', f'act,{ADD + 3}', 'set,Left,20', 'set,Top,150', 'set,Text,Hello, everybody', 'set,See-through,No', 'set,Background,00FF00']
        check('new items cannot be made', run(copy, at(1), *make, 'key,27') == 0); check('new items cannot be seen', look(1) != look(0))
        check('undo and redo fail', run(copy, at(2), *make, 'key,27', *[f'act,{UNDO}'] * 12, 'key,27') == 0); check('undo leaves something', look(2) == look(0))
        run(copy, at(3), *make, *[f'act,{UNDO}'] * 12, *[f'act,{REDO}'] * 12, 'key,27'); check('redo is not the same', look(3) == look(1))
        check('saving fails', run(copy, at(4), *make, f'act,{TWIN}', 'set,Top,190', 'key,39', 'key,40', f'act,{BACK}', f'act,{FRONT}', 'click,470,300', 'drag,470,300,480,310', 'save', 'key,27') == 0); check('the first layout is not kept', os.path.exists(copy + '.original') and digest(copy + '.original') == before)
        check('it does not open again', run(copy, at(5)) == 0); check('it looks different after saving', look(5) == look(4)); kept = digest(copy); check('a wrong value was taken', run(copy, at(6), f'act,{ADD + 3}', 'set,Left,ten', f'act,{UNDO}', 'key,27') == 0 and look(6) == look(5)); check('it was saved without being asked', digest(copy) == kept)
        shutil.copyfile(at(5), os.path.join(R, 'output', 'test_editor.png'))
    check('the original changed', digest(layout) == before); print(('WRONG   ' if wrong else 'ok      ') + os.path.basename(layout), '; '.join(wrong), flush=True); return len(wrong)
if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    with ThreadPoolExecutor(6) as pool: sys.exit(sum(pool.map(test, sys.argv[1:])) != 0)
