"""Makes release/OpenFruit-VERSION.zip: release.py VERSION. Run build.py first. Only takes files that are made from this source code."""
import os, re, sys, zipfile
R = os.path.dirname(os.path.abspath(__file__)); version = sys.argv[1].removeprefix('v') if len(sys.argv) > 1 else sys.exit(__doc__); os.makedirs(os.path.join(R, 'release'), exist_ok=True); name = os.path.join(R, 'release', f'OpenFruit-{version}.zip')
numbered = re.search(r'"ProductVersion", "([^"]+)"', open(os.path.join(R, 'launcher', 'launcher.rc'), encoding='utf-8').read())[1]
if version[0].isdigit() and version != numbered: sys.exit(f'launcher.rc says version {numbered}, not {version}')
READ_ME = """OpenFruit, beta version. Some games and features might not work yet.

OpenFruit is free. If you paid for it, you have been tricked. The real one is always free at https://itsukos.github.io/OpenFruit/

1. Unpack these files into any folder.
2. Start OpenFruitLauncher.exe and choose the folder with your games.
3. In a game, click with the right mouse button for the menu.
4. To change how a game looks, click on it in the launcher with the right mouse button and choose "Edit the layout".

OpenFruit comes without games. It converts games that were made for MFME, the Multi Fruit Machine Emulator, by itself when you open them, and does not change your files. If nobody has tried a game yet, it tells you.
"""
licence = lambda *path: open(os.path.join(R, *path), encoding='utf-8').read().strip()
YMFM = '\n\n\nThe Yamaha sound in OpenFruitPlayer.exe is ymfm, https://github.com/aaronsgiles/ymfm\n\n' + licence('third_party', 'ymfm', 'LICENSE')
LETTERS = '\n\n\nThe shapes of the small dot matrix letters are from the Adafruit GFX Library, https://github.com/adafruit/Adafruit-GFX-Library\n\n' + licence('third_party', 'adafruit_gfx', 'LICENSE.txt')
LICENCES = 'OpenFruit\n\n' + licence('LICENSE') + '\n\n\nThe processors in OpenFruitPlayer.exe, and facts about the machines, are from MAME\n\n' + licence('third_party', 'mame', 'README.md').split('\n', 2)[2].strip() + '\n\n' + licence('third_party', 'mame', 'BSD-3-Clause.txt') + '\n'
with zipfile.ZipFile(name, 'w', zipfile.ZIP_DEFLATED) as z:
    for f in ('OpenFruitLauncher.exe', 'OpenFruitPlayer.exe'): z.write(os.path.join(R, 'output', f), f)
    for f, text in (('Read me first.txt', READ_ME), ('Licences.txt', LICENCES + YMFM + LETTERS)): z.writestr(f, text.replace('\n', '\r\n'))
print('made', name, os.path.getsize(name) // 1024, 'KB')
