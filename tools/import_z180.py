"""Makes src/cpu/z180/z180_ops.h and z180_class.h from MAME's Z180."""
import re
from mame import source, between, swap, save
who = 'Juergen Buchmueller'; h, cpp = source('z180/z180.h'), source('z180/z180.cpp')
save('z180/z180_class.h', '\ttypedef void (Z180::*opcode_func)();\n' + between(h, '\tstatic const opcode_func', '\tinline void z180_mmu') + between(h, '\tinline u8 RM(', '\tint take_interrupt(') + between(h, '\tvoid op_00();', '};'), 'import_z180.py', who)
part = lambda name: re.sub(r'^// .*\n', '', source('z180/' + name), flags=re.M)
text = between(cpp, '#define Z180_INT_TRAP', '#define Z180_INT_MAX') + between(cpp, '#define CF  0x01', '/* I/O line')
text += between(cpp, '#undef _B\n', '/* 10 TIMER') + between(cpp, '#define Z180_IL_IL', '/* 34 INT') + between(cpp, '#define Z180_PREFIX_op', 'static uint8_t SZ[256]')
text += 'enum\n{\n' + between(h, '\tZ180_TABLE_op', '// input lines')
ops = part('z180ops.h'); start = ops.index('/***************************************************************\n * Input a byte'); end = ops.index('#define MMU_REMAP_ADDR')
text += ops[:start] + ops[end:] + part('z180tbl.h')
for name in ('op', 'cb', 'xy', 'dd', 'fd', 'ed'): text += part(f'z180{name}.hxx')
i = text.index('int z180_device::take_interrupt'); a = text.index('\t\t// retrieve the IRQ vector', i); b = text.index('\t\tLOG(', a)
text = text[:a] + '\t\tirq_vector = m_vector;\n\n' + text[b:]
text = re.sub(r'^\s*LOG\(.*\n', '', text, flags=re.M); text = re.sub(r'\tLOG\(.*?\); +\\\n', '', text)
text = re.sub(r'\tlogerror\(.*?\);\n', '', text, flags=re.S)
text = swap(text, ('z180_device::', 'Z180::'), ('uint8_t', 'u8'), ('uint16_t', 'u16'), ('uint32_t', 'u32'), ('int8_t', 's8'))
save('z180/z180_ops.h', text, 'import_z180.py', who); print('imported')
