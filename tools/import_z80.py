"""Makes src/cpu/z80/z80_ops.h (one instruction, and the interrupts), z80_class.h and z80_functions.h from MAME's Z80.
MAME can stop in the middle of an instruction when its time is up. Ours always finishes one, so those exits are left out."""
import os, re, sys, tempfile
from mame import R, source, between, swap, save
D = os.path.join(R, 'third_party', 'mame', 'z80'); sys.path.insert(0, D); sys.dont_write_bytecode = True
from z80make import OpcodeList, IndStr
# Our versions of the parts that talk to the rest of MAME
OURS = '''macro   ours:nomreq_addr   %addr
	+ 1

macro   ours:rop
	m_m1_cycles !! TDAT8 = opcode_read();
	PC++;
	R++;
	Q = QT;
	QT = YXF;

macro   ours:retn
	m_host->retn(m_to);
	@pop
	PC = TDAT;
	WZ = PC;
	m_iff1 = m_iff2;

macro   ours:irqfetch
	;

'''
with tempfile.TemporaryDirectory() as t:
    path = os.path.join(t, 'z80.lst')
    with open(path, 'w', newline='\n') as f: f.write(OURS + source('z80/z80.lst'))
    ops = OpcodeList('ours', path)
def lines(source_lines, indent):
    out = ''
    for l in source_lines:
        text, tokens = l.line(), l.line().split()
        if re.match(r'LOGMASKED|logerror|m_irqack_cb|using std::swap', text): continue
        if tokens[0] == '+': text = f'm_icount -= {" ".join(tokens[1:])};'
        elif len(tokens) > 2 and tokens[1] == '!!': text = f'{" ".join(tokens[2:])} m_icount -= {tokens[0]};'
        out += indent + l.get_indent()[1:] + text + '\n'
    return out
text = 'inline void Z80::execute(u32 m_ref)\n{\nprocess:\n\tswitch (u8(m_ref >> 16)) // prefix\n\t{\n'
count = 0
for prefix in sorted(ops.opcode_info.keys() - {'ff'}):
    text += f'\tcase 0x{prefix}:\n\t\tswitch (u8(m_ref >> 8))\n\t\t{{\n'
    for o in ops.opcode_info[prefix]:
        if o.code == '/dev/null': continue
        text += f'\t\tcase 0x{o.code}:\n' + ('\t\t{\n' + lines(o.source, '\t\t\t') + '\t\t}\n') + '\t\t\treturn;\n'; count += 1
    text += '\t\t}\n\t\treturn;\n'
text += '\t}\n}\n\n'
assert count == 6 * 256 and all(len({o.code for o in v}) == 256 for k, v in ops.opcode_info.items() if k != 'ff'), 'instructions missing'
for name in ('take_nmi', 'take_interrupt'): text += f'inline void Z80::{name}()\n{{\n' + lines(ops.pre_process(IndStr('\t@' + name)), '\t') + '}\n\n'
who = 'Juergen Buchmueller, Andrei I. Holub'
save('z80/z80_ops.h', source('z80/z80.inc')[source('z80/z80.inc').index('#define HAS_LDAIR'):] + '\n' + text, 'import_z80.py', who)
h = source('z80/z80.h')
c = between(h, '\tvoid illegal_1();', '\tvoid halt();') + between(h, '\tvoid halt();', '\tvirtual u8 data_read') + between(h, '\tstatic constexpr u8 SA_BUSREQ', '\tu8 m_service_attention') + between(h, '\tstruct\n\t{\n\t\tu8 s_val;', '\tint    m_icount;')
save('z80/z80_class.h', c, 'import_z80.py', who)
cpp = source('z80/z80.cpp')
f = between(cpp, 'u8 z80_device::get_f()', '/***************************************************************\n * Read a byte') + between(cpp, '/***************************************************************\n * INC  r8', 'void z80_device::illegal_1()')
f = re.sub(r'\tm_halt_cb\(\d\);\n', '', f.replace('\t\tm_halt_cb', '\tm_halt_cb')); f = f.replace('\tusing std::swap;\n', '')
f = re.sub(r'^(void|u8) z80_device::', r'inline \1 Z80::', f, flags=re.M)
save('z80/z80_functions.h', f, 'import_z80.py', who)
print(count, 'Z80 instructions')
