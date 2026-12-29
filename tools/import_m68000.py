"""Makes src/cpu/m68000/musashi_*.{h,cpp} from MAME's 68000 (third_party/mame/m68000).
Keeps the instructions of the 68000, CPU32 and ColdFire. Leaves out what belongs to MAME itself (its memory system, the memory
management and floating point units, prefetching, bus and address errors), which src/cpu/m68000/m68000.cpp provides or does without."""
import io, os, re, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); IN = os.path.join(R, 'third_party', 'mame', 'm68000'); OUT = os.path.join(R, 'src', 'cpu', 'm68000')
sys.dont_write_bytecode = True; sys.path.insert(0, IN); import m68kmake
CLASS = 'm68000_musashi_device'; USED = {0: '68000', 6: 'CPU32', 7: 'ColdFire'}
HEAD = '// license:BSD-3-Clause\n// copyright-holders:Karl Stenerud, Olivier Galibert\n// Made by tools/import_m68000.py from MAME. Change that, not this.\n'
def save(name, text): open(os.path.join(OUT, name), 'w', newline='\n').write(re.sub(r'[ \t]+\n', '\n', HEAD + text))

# Instructions
info = m68kmake.Info(os.path.join(IN, 'm68k_in.lst'))
# Coprocessor instructions (F line) all end up as "not present" on these processors. CPU32's own F8xx ones are in m68000.cpp.
ops = [h for h in info.opcode_handlers if any(h.cycles[i] is not None for i in USED) and (h.op_value & 0xF000 != 0xF000 or h.op_mask == 0xF000)]
# The CPU32 is listed as having every 68020 instruction. According to its manual these are missing.
for h in ops:
    if h.function_name.split('_')[1] in ('bfchg', 'bfclr', 'bfexts', 'bfextu', 'bfffo', 'bfins', 'bfset', 'bftst', 'callm', 'cas', 'cas2', 'pack', 'rtm', 'unpk'): h.cycles[6] = None
# MAME also gives the ColdFire nearly everything a 68020 has. Its real instruction set is much smaller: 32-bit arithmetic only, fewer
# addressing modes, and no decimal, bitfield, rotate or DBcc instructions. From the ColdFire Family Programmer's Reference Manual, for the MCF5206.
def coldfire_has(h):
    name, size = h.function_name.split('_')[1:3]; mode = lambda m, r: m if m < 7 else 7 + r       # 0 Dn, 1 An, 2 (An), 3 (An)+, 4 -(An), 5 d(An), 6 d(An,Xi), 7 xxx.W, 8 xxx.L, 9 d(PC), 10 d(PC,Xi), 11 #
    ea = mode(h.op_value >> 3 & 7, h.op_value & 7); line = h.op_value >> 12
    if re.search('_p[id]7_', h.function_name) or (line == 1 and h.op_mask & h.op_value & 0xE00 == 0xE00 and h.op_value >> 6 & 7 in (3, 4)): return False      # bytes move A7 by 1, like any other register
    if line in (1, 2, 3): return mode(h.op_value >> 6 & 7, h.op_value >> 9 & 7) in ((0, 1, 2, 3, 4, 5, 6, 7, 8) if ea < 5 else (0, 1, 2, 3, 4, 5) if ea in (5, 9) else (0, 1, 2, 3, 4))    # MOVE: at most three words
    if name in ('add', 'adda', 'addq', 'and', 'cmp', 'cmpa', 'eor', 'or', 'sub', 'suba', 'subq'): return size == 'l'
    if name in ('addx', 'subx', 'addi', 'andi', 'cmpi', 'eori', 'ori', 'subi', 'neg', 'negx', 'not'): return size == 'l' and ea == 0 and h.op_value & 0xFF != 0x3C
    if name in ('asl', 'asr', 'lsl', 'lsr'): return size == 'l'
    if name in ('btst', 'bchg', 'bclr', 'bset'): return ea < 9 or ea < 11 if h.op_value & 0x100 else ea in (0, 2, 3, 4, 5)
    if name == 'movem': return size == 'l' and ea in (2, 5)
    if name == 'mull': return ea in (0, 2, 3, 4, 5)
    if name == 'move' and line == 4: return h.op_value >> 4 != 0x4E6 and (ea == 0 or (ea == 11 and h.op_value & 0xFDFF == 0x44FC))       # SR and CCR
    if name == 'trapf': return True                                # TPF, a NOP of one to three words
    if name[0] == 's' and h.op_value & 0xF0C0 == 0x50C0: return ea == 0         # Scc
    if name in ('move', 'moveq', 'clr', 'tst', 'ext', 'extb', 'swap', 'divs', 'divu', 'divl', 'muls', 'mulu', 'jmp', 'jsr', 'lea', 'pea', 'nop', 'rte', 'rts', 'stop', 'trap', 'unlk', 'illegal', '1010', '1111', 'bkpt', 'reset'): return True
    if name == 'movec': return h.op_value == 0x4E7B                # only writes
    if name == 'link': return size == 'w'
    return line == 6                                               # branches
# The times MAME gives for the ColdFire are a 68020's. These are the MCF5206's. Memory adds its own waiting time.
def coldfire_time(h):
    name, size = h.function_name.split('_')[1:3]; line = h.op_value >> 12; mode, reg = h.op_value >> 3 & 7, h.op_value & 7
    register = mode < 2 or (mode == 7 and reg == 4); index = mode == 6 or (mode == 7 and reg == 3); memory = 0 if register else 1
    if line == 2 and h.op_value >> 6 & 7 == 1 and memory: return 1 + index     # MFME's: the manual has 2, but games were tuned with this
    if line in (1, 2, 3): return max(1 if register else (3 if size == 'w' or line == 1 else 2) + index, 2 if h.op_value >> 6 & 7 == 6 else 1)
    if name == 'tst': return 1 if register else (2 if size == 'l' else 3) + index
    if name in ('clr', 'lea'): return 1 + index
    if name == 'pea': return 2 + index
    if name in ('jmp', 'jsr'): return 3 + index
    if name in ('bchg', 'bclr', 'bset', 'btst'): return 4 + index - (name == 'btst') if memory else 2 - (name == 'btst' and not h.op_value & 0x100)
    if name in ('muls', 'mulu'): return 9 + 2 * memory + index
    if name == 'mull': return 18 + 2 * memory
    if name in ('divs', 'divu', 'divl'): return {'divs': 158, 'divu': 140, 'divl': 78}[name] + 2 * memory + index      # MFME's
    if line == 6: return {'bra': 2, 'bsr': 3}.get(name, 3)         # a branch not taken is 1, see m_cyc_bcc_notake
    if h.op_value & 0xFFC0 == 0x46C0: return 7
    if name in ('nop', 'link', 'unlk', 'rts', 'rte', 'stop', 'movec', 'movem', 'reset', 'bkpt'): return {'nop': 3, 'link': 2, 'unlk': 2, 'rts': 5, 'rte': 10, 'stop': 3, 'movec': 9, 'movem': 1, 'reset': 0, 'bkpt': 11}[name]
    if line == 4 or line == 7 or line == 14 or line == 0 or name in ('addx', 'subx', 'trapf') or name[0] == 's' and h.op_value & 0xF0C0 == 0x50C0: return 1
    return 1 + 2 * memory + index                                  # arithmetic
for h in ops:
    if h.cycles[7] is not None: h.cycles[7] = coldfire_time(h) if coldfire_has(h) else None
ops = [h for h in ops if any(h.cycles[i] is not None for i in USED)]
for h in ops:                                                      # ColdFire control registers are in m68000.cpp
    h.body = re.sub(r'\n\t\t\tif ?\(m_cpu_type == CPU_TYPE_COLDFIRE\)\s*\{.*?\n\t\t\t\}', '', h.body, flags=re.S)
for h in ops:                                                      # some that are not like any 68000's
    if h.cycles[7] is not None and h.function_name.split('_')[1] == 'movec': h.body = '\tcoldfire_movec();'
    if h.cycles[7] is not None and h.function_name.split('_')[1] in ('asl', 'mull'):       # never report overflow
        h.body = re.sub(r'\breturn;', 'goto done;', re.sub(r'\tdone: ;', '', h.body)); h.body = h.body.rstrip() + ('\n\ndone:' if 'goto done' in h.body else '') + '\n\tif(CPU_TYPE_IS_COLDFIRE())\n\t\tm_v_flag = VFLAG_CLEAR;'
    if h.cycles[7] is not None and h.function_name.split('_')[1] == 'divl':
        h.body, n = re.subn(r'(\tu64 remainder = 0;\n)', r'\1\tif(CPU_TYPE_IS_COLDFIRE()) {\n\t\tcoldfire_divide(word2, u32(divisor));\n\t\treturn;\n\t}\n', h.body); assert n == 1, h.body
for h in ops:
    h.body, n = re.subn(r'\tm68ki_read_(8|16|32)\(ea\);[ \t]*/\* the 68000 does a dummy read[^\n]*\n', '', h.body); assert (n == 1) == (h.function_name.split('_')[1] == 'clr' and h.op_mask & 0x38 and h.cycles[0] is not None and h.op_value & 0x38 != 0), h.function_name
# The 68000 reads before CLR writes. The machines here come from an emulator that never did, so their chips may not expect it.
for h in ops:                                                       # dividing always clears carry, even by zero or when the result does not fit
    name = h.function_name.split('_')[1]; old = {'divu': 'if(src != 0) {', 'divs': 'if(src != 0) {', 'divl': 'if(divisor != 0) {'}.get(name)
    if old: assert h.body.count('\t' + old) == 1, h.body; h.body = h.body.replace('\t' + old, '\tm_c_flag = CFLAG_CLEAR;\n\t' + old)
    if name == 'divl':                                             # the one division that makes a PC stop with an error
        old = '\t\t\t\tquotient  = (u64)((s64)dividend / (s64)((s32)divisor));'; assert h.body.count(old) == 1, h.body
        h.body = h.body.replace(old, '\t\t\t\tif(dividend == 0x8000000000000000U && (s32)divisor == -1) {\n\t\t\t\t\tm_v_flag = VFLAG_SET;\n\t\t\t\t\tgoto done;\n\t\t\t\t}\n' + old)
        old = '\t\t\t\tquotient  = (u64)((s64)((s32)dividend) / (s64)((s32)divisor));\n'; assert h.body.count(old) == 1, h.body
        h.body = h.body.replace(old, old + '\t\t\t\tif(quotient == 0x80000000U) {\n\t\t\t\t\tm_v_flag = VFLAG_SET;\n\t\t\t\t\tgoto done;\n\t\t\t\t}\n')
for name in ('mulu', 'muls'):  # a 68000 multiplies faster the simpler the number
    for h in ops:
        if h.function_name.split('_')[1] == name: h.body, n = re.subn(r'(MASK_OUT_ABOVE_16|MAKE_INT_16)\(DY\(\)\)|(MAKE_INT_16\()?OPER_\w+_16\(\)\)?', lambda m: f'time_{name}({m[0]})', h.body); assert n == 1 and h.body.count('(') == h.body.count(')'), h.body
ops.sort(key=lambda h: (h.bits, h.op_mask, h.op_value)); names = [h.function_name for h in ops]; assert len(set(names)) == len(names)
save('musashi_ops.h', ''.join(f'void {n}();\n' for n in names))
body = '#include "m68000.hpp"\n#pragma clang diagnostic ignored "-Wshorten-64-to-32"      // MAME keeps the low half of 64-bit sums on purpose\n\n' + ''.join(f'void {CLASS}::{h.function_name}()\n{{\n{h.body.rstrip()}\n}}\n\n' for h in ops)
body += f'const {CLASS}::opcode_handler_ptr {CLASS}::m68k_handler_table[] =\n{{\n' + ''.join(f'\t&{CLASS}::{n},\n' for n in names) + '};\n\n'
body += f'const u16 {CLASS}::m68k_state_illegal = {next(i for i, n in enumerate(names) if n.startswith("x4afc_illegal"))};\n\n'
body += f'// match, mask, and cycles on the {", ".join(USED.values())}. 255: does not have it\nconst {CLASS}::opcode_handler_struct {CLASS}::m68k_opcode_table[] =\n{{\n'
body += ''.join('\t{ 0x%04x, 0x%04x, { %s } },\n' % (h.op_value, h.op_mask, ', '.join('%3d' % (255 if h.cycles[i] is None else h.cycles[i]) for i in USED)) for h in ops) + '\t{ 0, 0, { 0, 0, 0 } }\n};\n'
save('musashi_ops.cpp', body)

# Helpers they use
t = open(os.path.join(IN, 'm68kcpu.h')).read(); t = t[t.index('/* Check for > 32bit sizes */'):t.rindex('/* ===', 0, t.index('END OF FILE'))]
def cut(name):                                                     # removes a function and the comment before it
    global t
    m = re.search(r'^(inline|static constexpr)[^\n;{]*[ *&]\(?' + re.escape(name) + r'\(', t, re.M); assert m, name
    i = t.index('{', m.end()); depth = 0
    while True:
        depth += (t[i] == '{') - (t[i] == '}'); i += 1
        if not depth: break
    start = m.start(); c = t.rfind('/*', 0, start)
    if c >= 0 and re.fullmatch(r'/\*(?:(?!\*/).)*\*/\s*', t[c:start], re.S) and '\n\n' not in t[c:start][-2:] and t[c:start].count('----') == 0: start = c
    t = t[:start] + t[i:].lstrip(' \t')
for n in ('REG_DA', 'REG_D', 'REG_A', 'REG_SP_BASE', 'REG_USP', 'REG_ISP', 'REG_MSP', 'REG_SP'): t, k = re.subn(r'^inline u32 [(&*]*' + n + r'\(\)[^\n]*\n', '', t, flags=re.M); assert k == 1, (n, k)
for n in ('m68k_read_pcrelative_8', 'm68k_read_pcrelative_16', 'm68k_read_pcrelative_32', 'm68kx_write_memory_32_pd', 'm68ki_ic_clear', 'm68ki_ic_readimm16', 'm68ki_read_imm_16', 'm68ki_read_imm_32',
          'm68ki_rerun_expire', 'm68ki_rerun_supply', 'm68ki_rerun_match', 'm68ki_read_8_fc', 'm68ki_read_16_fc', 'm68ki_read_32_fc', 'm68ki_write_8_fc', 'm68ki_write_16_fc', 'm68ki_write_32_fc', 'm68ki_write_32_pd_fc',
          'm68ki_stack_frame_buserr', 'm68ki_stack_frame_1000', 'm68ki_stack_frame_1111', 'm68ki_stack_frame_1010', 'm68ki_stack_frame_1011', 'm68ki_stack_frame_0111', 'm68ki_exception_address_error', 'm68ki_check_interrupts', 'm68ki_cp_unimplemented',
          'm68ki_read_imm_8', 'm68ki_jump', 'm68ki_set_sr_noint_nosp', 'm68ki_set_sm_flag_nosp'): cut(n)
t = re.sub(r'^inline (u32|void) m68ki_(read|write)_(pcrel_|program_|data_)?(8|16|32|32_pd)\([^\n]*\n', '', t, flags=re.M)
# MAME runs its 68000 on another core these days, and this one lost the time shifting takes on processors before that one: 2 cycles for each place
# TRAP, CHK, dividing by zero and so on: the time of the exception replaces the instruction's, as it does for the others
old = '/* Use up some clock cycles */\n\tm_icount -= m_cyc_exception[vector];'; assert t.count(old) == 2; t = t.replace(old, '/* Use up some clock cycles and undo the instruction\'s cycles */\n\tm_icount -= m_cyc_exception[vector] - m_cyc_instruction[m_ir];')
old = '\tif (!CPU_TYPE_IS_030_PLUS())\n\t\treturn 0;'; assert old in t; t = t.replace(old, '\tif (!CPU_TYPE_IS_030_PLUS())\n\t\treturn CPU_TYPE_IS_COLDFIRE() ? 0 : shift * m_cyc_shift;')
t = re.sub(r'^void (set_irq_line|m68k_cause_bus_error)\([^\n]*\n', '', t, flags=re.M)
t = t.replace('static const u8    m68ki_exception_cycle_table[8][256];', 'static const u8    m68ki_exception_cycle_table[3][256];')
save('musashi_helpers.h', '// Part of the class in m68000.hpp.\n\n' + t.rstrip() + '\n')

# Tables
c = open(os.path.join(IN, 'm68kcpu.cpp')).read(); out = '#include "m68000.hpp"\n\n'
for n in ('m68ki_shift_8_table', 'm68ki_shift_16_table', 'm68ki_shift_32_table', 'm68ki_ea_idx_cycle_table'):
    m = re.search(r'^const \w+ ' + CLASS + '::' + n + r'\[\d+\] =\n\{.*?^\};\n', c, re.M | re.S); out += m[0] + '\n'
m = re.search(r'^const u8 ' + CLASS + r'::m68ki_exception_cycle_table.*?^\};\n', c, re.M | re.S)[0]; rows = re.findall(r'^\t\{ /\*.*?^\t\}', m, re.M | re.S); assert len(rows) == 8, len(rows)
# MAME marks its ColdFire exception times as not correct. These are the ones MFME uses.
time = lambda i: 32 if i < 2 else 50 if i < 4 else 38 if i == 5 else 40 if i == 6 else 34 if i < 10 else 44 if i == 15 or 24 <= i < 32 else 15 if 32 <= i < 48 else 4
rows[7] = '\t{\n' + ''.join('\t\t' + ''.join('%d,' % time(i + j) for j in range(16)) + '\n' for i in range(0, 256, 16)) + '\t}'
out += f'const u8 {CLASS}::m68ki_exception_cycle_table[3][256] =\n{{\n' + ',\n'.join(rows[i] for i in USED) + '\n};\n'
save('musashi_tables.cpp', out); print(len(ops), 'instructions')
