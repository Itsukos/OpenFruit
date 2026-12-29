"""Makes src/cpu/mcs51/mcs51_ops.h and mcs51_class.h from MAME's 8051 family."""
import re
from mame import source, between, swap, save
h, cpp = source('mcs51/i8051.h'), source('mcs51/mcs51ops.cpp'); who = 'Steve Ellenoff, Manuel Abadia, Couriersud'
c = '\t' + between(h, 'enum {\n\t\tPSW_CY', 'enum {\n\t\tIE_A').strip() + '\n\n' + between(h, '\ttemplate<int bit> void set_bit', '\tvoid set_tf1') + between(h, '\tvoid push_pc();', '\tvoid transmit_receive') + '\tvoid execute_op(u8 op);\n' + between(h, '\tvoid acall(u8 r);', '};')
save('mcs51/mcs51_class.h', c, 'import_mcs51.py', who)
text = between(cpp, 'const u8 mcs51_cpu_device::parity_value', 'u8 mcs51_cpu_device::bit_address_r') + cpp[cpp.index('u8 mcs51_cpu_device::bit_address_r'):]
text = re.sub(r'^\tLOG\(.*\n', '', text, flags=re.M)
text = swap(text, ('mcs51_cpu_device::', 'Mcs51::'), ('(s8)(data + c)', '(s8)data - c'))       # with a borrow, MAME's gets the overflow of A - 7F wrong
save('mcs51/mcs51_ops.h', text, 'import_mcs51.py', who); print('imported')
