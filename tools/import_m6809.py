"""Makes src/cpu/m6809/m6809_ops.h (one instruction, as cases and labels), m6809_class.h and m6809_functions.h from MAME's 6809.
MAME can stop in the middle of an instruction when its time is up. Ours always finishes one, so those exits are left out."""
import os, re, subprocess, sys
from mame import R, source, between, swap, save
D = os.path.join(R, 'third_party', 'mame', 'm6809')
made = subprocess.run([sys.executable, '-B', 'm6809make.py', 'm6809.lst'], cwd=D, capture_output=True, text=True, check=True).stdout.replace('\r\n', '\n')
made, n = re.subn(r'[ \t]*if \(UNEXPECTED\(m_icount <= 0\)\) \{ push_state\(\d+\); return; \}\n', '', made); print(n, 'exits removed')
used = set(re.findall(r'push_state\((\d+)\)', made)) | {'0', '1'}                                                                       # only calls remain
made = re.sub(r'\tcase (\d+):\tgoto \w+;\n', lambda m: m.group() if m[1] in used else '', made)
made = re.sub(r'state_(\d+):\n?', lambda m: m.group() if m[1] in used else '', made)
text = swap(made,
    # Waiting for an interrupt: remember it and stop here. interrupt() goes on.
    (between(made, '\tm_syncack_write_func(1);', '\treturn;'), '\tm_state |= SYNCING;\n'),
    (between(made, '\twhile((m_ea.w = get_pending_interrupt()) == 0)', '\tgoto INTERRUPT_VECTOR;') + '\tgoto INTERRUPT_VECTOR;', '\tm_state |= WAITING;\n\treturn;'),
    # The test mode that only a reset ends: stay here
    ('\tif (m_free_run) goto FREERUN;\n', ''), ('\tm_free_run = true;', '\tm_pc.w--;'),
    # The stack is not really read here
    ('(void)read_memory(regop16().w);', 'eat(1);'))
text = swap(text, ('fatalerror("Unexpected state");', ''))
text = re.sub(r'[ \t]*(standard_irq_callback|debugger_\w+_hook|m_lic_func)\(.*\);\n', '', text)
save('m6809/m6809_ops.h', text, 'import_m6809.py', 'Nathan Woods, Olivier Galibert')
h = source('m6809/m6809.h')
c = between(h, '\t// addressing modes\n', '\t// exception numbers') + between(h, '\t// eat cycles\n', '\t// read_opcode() is like') + between(h, '\t// read_opcode() and bump', '\t// interrupt registers\n') + between(h, '\t// interrupt registers\n', '\tuint16_t get_pending')
c = swap(c, ('\tvoid eat_remaining();\n', ''), ('m_mintf->read(address)', 'm_host->read(m_to, address)'), ('m_mintf->write(address, data)', 'm_host->write(m_to, address, data)'), ('virtual ', ''),
    ('{ read_opcode_arg(m_pc.w + delta); }', '{ (void)delta; eat(1); }'), ('{ for(int i=0; i != count; i++) { read_opcode_arg(0xffff); } }', '{ eat(count); }'),
    ('return read_opcode(m_pc.w++)', 'return read_memory(m_pc.w++)'), ('return read_opcode_arg(m_pc.w++)', 'return read_memory(m_pc.w++)'), ('m_state = (m_state << 9) | state', 'm_calls = (m_calls << 9) | state'), ('m_state & 0x1ff; m_state >>= 9', 'm_calls & 0x1ff; m_calls >>= 9'))
c = re.sub(r'\tvoid reset_state.*\n', '', c); c = re.sub(r'assert\(.*?\); ', '', c)
c += '\tuint8_t read_opcode_arg(uint16_t address)       { return read_memory(address); }\n'
save('m6809/m6809_class.h', c, 'import_m6809.py', 'Nathan Woods')
inl = source('m6809/m6809inl.h'); cpp = source('m6809/m6809.cpp')
i = between(inl, '//-------------------------------------------------\n//  rotate_right', '//-------------------------------------------------\n//  eat_remaining') + between(inl, '//-------------------------------------------------\n//  is_register_addressing_mode', '//-------------------------------------------------\n//  get_pending')
i = swap(i, ('\tif(m_vector_read_func.isunset())\n\t\treturn', '\treturn'), ('\telse\n\t\treturn m_vector_read_func(m_ea.w + ordinal);\n', ''), ('fatalerror("Unexpected");', ''))
i += between(cpp, 'uint16_t m6809_base_device::read_tfr_exg_816_register', '//-------------------------------------------------\n//  log_illegal')
save('m6809/m6809_functions.h', '#include "m6809.hpp"\n' + swap(i, ('m6809_base_device', 'M6809')) + '\n', 'import_m6809.py', 'Nathan Woods')
