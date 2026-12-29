"""Makes src/cpu/i960/i960_ops.h and i960_class.h from MAME's Intel 80960."""
import re
from mame import source, between, swap, save
h, cpp = source('i960/i960.h'), source('i960/i960.cpp'); who = "Farfetch'd, R. Belmont"
c = between(h, '\tstatic constexpr uint16_t BURST', 'protected:') + '\tenum { I960_RCACHE_SIZE = 4 };\n' + between(h, '\tvoid burst_stall_save', '\taddress_space_config') + between(h, '\tuint32_t m_r[0x20];', '\tmemory_access') + '\n\tint m_icount = 0;\n\tbool m_broken = false;\n\n' + between(h, '\tuint32_t i960_read_dword_unaligned', '};\n')
save('i960/i960_class.h', 'enum\n' + between(h, '{\n\tI960_PFP', 'class i960_cpu_device') + 'struct I960Core {\n\tI960Bus &m_program, &m_cache;\n\texplicit I960Core(I960Bus &bus) : m_program(bus), m_cache(bus) {}\n' + c + '\tvoid execute_run();\n\tvoid execute_set_input(int irqline, int state);\n\tvoid device_reset();\n};\n', 'import_i960.py', who)
text = between(cpp, 'uint32_t i960_cpu_device::i960_read_dword_unaligned(', 'void i960_cpu_device::device_start()') + between(cpp, 'void i960_cpu_device::device_reset()', 'std::unique_ptr<util::disasm_interface> i960_cpu_device::create')
text = re.sub(r'^[ \t]*(logerror|debugger_instruction_hook|standard_irq_callback)\(.*\);.*\n', '', text, flags=re.M)
text = re.sub(r'fatalerror\(.*\);', 'm_broken = true, m_icount -= 4;', text)
text = swap(text, ('i960_cpu_device::', 'I960Core::'), ('m_broken = true, m_icount -= 4;\n\t\t}\n\t}\n}', 'm_broken = true, m_icount -= 4;\n\t\t}\n\t}\n\treturn 0;\n}'),
    # These would stop the whole program on a PC
    ('((int32_t)t2)%((int32_t)t1)', 'rest_of((int32_t)t2, (int32_t)t1)'), ('((int32_t)t2)/((int32_t)t1)', 'divided((int32_t)t2, (int32_t)t1)'), ('(src2/src1)', 'divided(src2, src1)'),
    ('set_ri(opcode, t2%t1);', 'set_ri(opcode, t1 ? t2 % t1 : 0);'), ('src2 % src1, src2 / src1', 'src1 ? src2 % src1 : 0, src1 ? src2 / src1 : 0'))
save('i960/i960_ops.h', text, 'import_i960.py', who); print('imported')
