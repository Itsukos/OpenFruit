"""Shared by the tools that make src/cpu from the files in third_party/mame."""
import os, re
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def source(name): return open(os.path.join(R, 'third_party', 'mame', name), encoding='utf-8').read().replace('\r\n', '\n')
def between(text, start, end, after=0):
    """The text from start up to end."""
    i = text.index(start, after); return text[i:text.index(end, i + len(start))]
def swap(text, *pairs):
    """Replaces each old text, which must be there."""
    for old, new in pairs:
        assert old in text, 'MAME changed: ' + old
        text = text.replace(old, new)
    return text
def save(name, text, tool, authors):
    text = re.sub(r'[ \t]+\n', '\n', text).strip() + '\n'
    with open(os.path.join(R, 'src', 'cpu', name), 'w', encoding='utf-8', newline='\n') as f:
        f.write(f'// license:BSD-3-Clause\n// copyright-holders:{authors}\n// Made by tools/{tool} from MAME, see third_party/mame. Do not edit.\n' + text)
