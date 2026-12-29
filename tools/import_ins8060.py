"""Makes src/cpu/ins8060/ins8060_ops.h from MAME's SC/MP."""
import re
from mame import source, between, swap, save
cpp = source('ins8060/scmp.cpp')
text = between(cpp, 'uint16_t scmp_device::ADD12', 'void scmp_device::DEC_ADD') + between(cpp, 'uint16_t scmp_device::GET_ADDR', '/****')        # DEC_ADD is in ins8060.cpp, because MAME's is wrong
text += between(cpp, 'void scmp_device::take_interrupt', 'void scmp_device::execute_run')
text = re.sub(r'^\t(debugger_instruction_hook|LOG)\(.*\n', '', text, flags=re.M)
text = swap(text, ('scmp_device::', 'Ins8060::'), ('illegal(uint8_t opcode)', 'illegal(uint8_t)'), ('GET_PTR_REG(3)->w;', 'GET_PTR_REG(3)->w;'))
save('ins8060/ins8060_ops.h', text, 'import_ins8060.py', 'Miodrag Milanovic'); print('imported')
