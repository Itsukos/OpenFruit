"""Makes src/cpu/tms9900/tms9980_ops.h and tms9995_ops.h from MAME's TMS9900 and TMS9995."""
import re
from mame import source, between, swap, save
def clean(text, device):
    text = re.sub(r'^[ \t]*(if \([^\n]*\)\n?[ \t]*)?(LOGMASKED|LOG|logerror|debugger_instruction_hook)\(.*\);[^\n]*\n', lambda m: '' if not m[1] else '\1' + m[0], text, flags=re.M)
    assert '\1' not in text, text[text.index('\1'):][:300]
    text = swap(text, (f'const {device}::tms_instruction {device}::s_command[]', 'static constexpr tms_instruction s_command[]'), (f'const {device}::ophandler {device}::s_microoperation[]', 'const Cpu::ophandler Cpu::s_microoperation[]'), ('static const uint8_t _MP[]', 'static constexpr uint8_t _MP[]'), ('static const int format_mask_len', 'static constexpr int format_mask_len'))
    # TI's manual: JLE also jumps when the equal bit is on, and JH only when it is off. That matters after TB, COC and CZC, which change only that bit
    text = swap(text, ('cond = ((ST & ST_LH)==0);', 'cond = ((ST & ST_LH)==0 || (ST & ST_EQ)!=0);'), ('cond = ((ST & ST_LH)!=0);', 'cond = ((ST & (ST_LH | ST_EQ)) == ST_LH);'))
    return text.replace(device + '::', 'Cpu::').replace('inline void Cpu::', 'void Cpu::')
def fix(name, text, device):
    assert 'LOG' not in text and 'else\n\t\t}' not in text; save('tms9900/' + name, text, 'import_tms9900.py', 'Michael Zapf')
def no_logs(text):
    text = re.sub(r'^[ \t]*else\s*\n?[ \t]*LOGMASKED\(.*\n', '', text, flags=re.M)
    text = re.sub(r'^[ \t]*if \(m_irq_level == LOAD_INT\)\n[ \t]*LOGMASKED\(.*\n', '', text, flags=re.M)
    return re.sub(r'^[ \t]*else LOGMASKED\(.*\n', '', text, flags=re.M)

cpp = source('tms9900/tms9900.cpp')
text = between(cpp, 'enum\n{\n\tST_LH', '/*\n    The following') + between(cpp, 'enum\n{\n\tIAQ = 0', '/*\n    Create a B-tree') + between(cpp, 'inline bool tms99xx_device::byte_operation', 'void tms99xx_device::acquire_instruction')
text += between(cpp, 'void tms99xx_device::register_read', '/*\n    Memory write:') + between(cpp, 'void tms99xx_device::register_write', '/*\n    CRU support') + between(cpp, 'void tms99xx_device::cru_input_operation', 'void tms99xx_device::command_completed')
text += 'void tms99xx_device::command_completed()\n{\n\tm_program_index = NOPRG;\n}\n\n' + between(cpp, '/*\n    This is a switch to a subprogram', '/*\n    The minimum number')
text = swap(clean(no_logs(text), 'tms99xx_device'), ('inline bool Cpu::', 'bool Cpu::'))
fix('tms9980_ops.h', text, 0)

cpp = source('tms9900/tms9995.cpp')
text = between(cpp, 'enum\n{\n\tST_LH', 'enum\n{\n\tPENDING') + between(cpp, 'enum\n{\n\tPREFETCH', '/*\n    Create a B-tree') + between(cpp, 'void tms9995_device::return_with_address()', '/*\n    CRU support')
text += between(cpp, 'void tms9995_device::operand_address_subprogram', '/**************************************************************************/\n/*\n    The minimum')
text = no_logs(text); text = re.sub(r'static const char opname.*?\};\n', '', text, flags=re.S)
text = clean(text, 'tms9995_device')
# An interrupt that arrives while another is being taken: the owner of this class decides about interrupts
start = text.index('\t\tif (((m_int_pending & PENDING_MID)'); end = text.index('\t\tpulse = 0;', start); text = text[:start] + text[end:]
# Times that MAME calls a guess, or that differ from the table in TI's manual: DIV 28, DIVS 33, MPYS 25
text, n = re.subn(r'\t\t(value1|dwait) = m_value_copy[^\n]*\n\t\twhile \(\1 != 0\)\n\t\t\{.*?\n\t\t\}\n', lambda m: '\t\tn = %d;     // TI: always the same time\n' % (19 if m[1] == 'value1' else 24), text, flags=re.S); assert n == 2
text = swap(text, ('n = 16;\n', 'n = 19;\n'), ('\tuint16_t value1;\n', ''), ('uint16_t w1, w2, dwait;', 'uint16_t w1, w2;'), ('LWPI, 8,', 'LWPI, 7,'), ('LIMI, 8,', 'LIMI, 7,'))     # the last two: TI's list of unknown instructions has these with other bits on
# TI: the signed instructions compare their result with 0
text = swap(text, ('\t\t\tm_current_value = (results >> 16) & 0xffff;\n', '\t\t\tset_status_bit(ST_LH, results != 0); set_status_bit(ST_AGT, results > 0); set_status_bit(ST_EQ, results == 0);\n\t\t\tm_current_value = (results >> 16) & 0xffff;\n'), ('(uint16_t)(dividend / (int16_t)m_source_value);\n', '(uint16_t)(dividend / (int16_t)m_source_value);\n\t\tcompare_and_set_lae(m_current_value, 0);\n'), ('m_address = m_address_saved;\n\t\tcompare_and_set_lae(m_current_value, 0);\n\t\tn = 13;', 'm_address = m_address_saved;\n\t\tcompare_and_set_lae(m_byteop ? m_current_value << 8 : m_current_value, 0);     // MAME forgets that bit 7 is the sign of a byte\n\t\tn = 13;'))
fix('tms9995_ops.h', text, 0); print('imported')
