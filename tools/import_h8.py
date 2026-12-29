"""Makes src/cpu/h8/h8_ops.h and h8_class.h from MAME's H8/300H, using MAME's own generator for the decoding."""
import importlib.util, io, os, re, sys, tempfile
from mame import R, source, between, swap, save
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location('h8make', os.path.join(R, 'third_party', 'mame', 'h8', 'h8make.py')); h8make = importlib.util.module_from_spec(spec); spec.loader.exec_module(h8make)
who = 'Olivier Galibert'; lst = source('h8/h8.lst')
# MAME reads the next instruction while it does this one. We read it when it starts, as the original does, and only count the time here.
lst = swap(lst, ('macro fetch_noinc\n\tm_PIR = read16i(m_PC);', 'macro fetch_noinc\n\tfetch_time();'), ('macro fetch\n\tm_PIR = read16i(m_PC);', 'macro fetch\n\tfetch_time();'), ('\tm_TMP2 = read16i(m_TMP1);\n\tif(%cond)\n\t\tprefetch_switch(m_TMP1, m_TMP2);', '\tm_time += extra;\n\tif(%cond)\n\t\tm_NPC = m_TMP1 & 0xffffff;'), ('macro bxx_8 %cond\n', 'macro bxx_8 %cond\n\tconst int extra = 3;\n'), ('macro bxx_16 %cond\n', 'macro bxx_16 %cond\n\tconst int extra = 2;     // Hitachi: 2 internal states, not another read\n'))
def change(start, end, *pairs):
    global lst
    old = between(lst, start, end); lst = lst.replace(old, swap(old, *pairs))
# Times from Hitachi's manual: an interrupt also reads one more instruction word, and has 4 internal states before it. TRAPA the same, with 2 less
change('10001 irq h\n', '10002 trace', ('\tinternal(1);\n\tirq_setup();', '\tinternal(3);\n\tfetch_time();\n\tirq_setup();'))
change('5700         ffcf', '5800', ('\tinternal(1);\n\tm_TMP1 = r32_r(7) - 2;', '\tfetch_time();\n\tinternal(1);\n\tm_TMP1 = r32_r(7) - 2;'), ('m_NPC', 'm_PC'))     # and it returns to the next instruction
change('5300         ff08', '5470', ('internal(11);', 'internal(19);'), ('m_TMP2 & 0x80)', 'm_TMP2 & 0x8000)'))      # MAME has the time and the sign of the 8-bit one
# The original has the highest bit of the register number off in STC, and MAME on. Both work here
lst = swap(lst, ('014078006b20 ffffff8fffff', '014078006b20 ffffff0fffff'), ('014078806ba0 ffffff8fffff', '014078006ba0 ffffff0fffff'))
# When the register to store is the one that holds the address, the original stores it after the decrease
for start, end, size, i in (('01006d80 ', 'prefetch_done', 'r32', 1), ('6c80         ff80         0 mov.b    r8l      pr32h    h', 'prefetch_done', 'r8', 0), ('6d80         ff80         0 mov.w    r16l     pr32h    h', 'prefetch_done', 'r16', 0)):
    line = f'\tm_TMP1 = {size}_r(m_IR[{i}]);\n'; after = f'\tr32_w(m_IR[{i}] >> 4, m_TMP2);\n'; change(start, end, (line, ''), (after, after + line))
for name in ('7b5c598f     ffffffff     0 eepmov.b -        -        h', '7bd4598f     ffffffff     0 eepmov.w -        -        h'): change(name, '\tprefetch\n', ('\twhile(', '\tm_time += access_time(r32_r(5)) + access_time(r32_r(6));     // reads and writes once more than needed\n\twhile('))
old = between(lst, '0180         ffff         0 sleep', '01c05000'); lst = lst.replace(old, '0180         ffff         0 sleep    -        -\n\tm_asleep = true;\n\tprefetch\n\n')
with tempfile.TemporaryDirectory() as folder:
    path = os.path.join(folder, 'h8.lst'); open(path, 'w', encoding='utf-8').write(lst); opcodes = h8make.OpcodeList(path, 1)
opcodes.build_dispatch(); out = io.StringIO(); names = []; seen = {}
def function(name, lines): names.append(name); out.write(f'void H8::{name}_full()\n{{\n' + '\n'.join(lines) + '\n}\n\n')
for o in opcodes.opcode_info:
    if o.enabled:
        name = o.function_name(); assert seen.setdefault(name, o.source) == o.source, name
        if name not in names: function(name, o.source)
for s in opcodes.states_info:
    if s.enabled and s.name == 'irq': function('state_irq', s.source)
for d in opcodes.dispatch_info:
    if d.enabled: function('dispatch_' + d.name, d.source())
opcodes.states_info = [s for s in opcodes.states_info if s.name == 'irq']; opcodes.save_exec(out, 'H8', 1, 'full')
text = re.sub(r'^\tdebugger_exception_hook\(.*\n', '', out.getvalue(), flags=re.M).replace('_full(', '(')
h, cpp = source('h8/h8.h'), source('h8/h8.cpp')
helpers = between(h, '\tu8 do_addx8(u8 a, u8 b);', '\tinline void r8_w'); flags = between(h, '\tenum {\n\t\tF_I  = 0x80', '\t\tEXR_T').rstrip() + '\n\t};\n'
# Leave out what only the H8S uses
code = between(cpp, 'u8 h8_device::do_addx8', 'std::unique_ptr').replace('h8_device::', 'H8::')
for name in re.findall(r'\w+ (\w+)\(', helpers):
    if not re.search(rf'\b{name}\(', text): code = re.sub(rf'^\w+ H8::{name}\(.*?^\}}\n\n?', '', code, flags=re.M | re.S); helpers = re.sub(rf'^\t\w+ {name}\(.*\n', '', helpers, flags=re.M)
save('h8/h8_class.h', '\t' + flags.strip() + '\n\n\t' + re.sub(r'\n{3,}', '\n\n', helpers.strip()) + '\n\n' + ''.join(f'\tvoid {n}();\n' for n in names) + '\tvoid do_exec();\n', 'import_h8.py', who)
text = code + text
text = re.sub(r'(\tu64 res = [^}]*(?:\}[^}]*?)*?\treturn )res;', r'\1u32(res);', text)
save('h8/h8_ops.h', text, 'import_h8.py', who); print('imported', len(names))
