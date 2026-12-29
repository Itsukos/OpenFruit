"""Makes src/cpu/m6800/m6800_ops.cpp and .h from MAME's 6800 and 6801."""
import re
from mame import source, between, swap, save
first, second, ops = source('m6800/m6800.cpp'), source('m6800/m6801.cpp'), source('m6800/6800ops.hxx')
ops = re.sub(r'\tlogerror\(.*\n', '', ops[ops.index('#define OP_HANDLER'):])
text = between(first, '#define pPPC', '/* include the opcode functions */') + ops
text += '#define XX 4 // illegal opcode unknown cycle count\n\n'
for file, tables in ((first, ('cycles_6800', 'm6800_insn')), (second, ('cycles_63701', 'hd63701_insn'))):
    for name in tables: text += re.search(r'const [^\n]*::%s\[\w+\] ?=\s*\{.*?\n\};\n' % name, file, re.S).group() + '\n'
text = swap(text, ('(m_program.read_byte(Addr))', 'read(Addr)'), ('(m_program.write_byte(Addr,Value))', 'write(Addr, Value)'), ('(m_copcodes.read_byte(Addr))', 'read(Addr)'), ('(m_cprogram.read_byte(Addr))', 'read(Addr)'),
    ('m6800_cpu_device', 'M6800'), ('m6801_cpu_device', 'M6800'), ('M6800_WAI)', 'WAITING)'), ('M6800_WAI;', 'WAITING;'), ('M6800_SLP', 'SLEEPING'))
handlers = re.findall(r'^OP_HANDLER\( (\w+) \)', ops, re.M); assert len(handlers) == len(set(handlers))
save('m6800/m6800_ops.cpp', '#include "m6800.hpp"\n' + text, 'import_m6800.py', 'Aaron Giles')
save('m6800/m6800_ops.h', ''.join(f'void {h}();\n' for h in handlers), 'import_m6800.py', 'Aaron Giles')
print(len(handlers), '6800 instructions')
