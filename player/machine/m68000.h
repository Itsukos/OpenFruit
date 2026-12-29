// Machines with a plain Motorola 68000, where everything else is on the board.
#pragma once
#include "machine.h"
#include "../../src/cpu/m68000/m68000.h"

class Machine68000 : public Machine {
public:
    void run(int microseconds) final { for (budget += microseconds * (clock / 1e6); budget > 0;) budget -= step(); }
    uint32_t place() const override { return regs.pc; }
    bool alive() const override { return strange < 100000; }
protected:
    explicit Machine68000(uint32_t cycles_per_second);
    void reset_processor();                                                             // call it when the machine can answer reads
    virtual uint32_t read(uint32_t address, int size) = 0;                              // size: 1, 2 or 4 bytes
    virtual void write(uint32_t address, int size, uint32_t value) = 0;
    virtual void devices(int cycles) = 0;                                               // everything else
    virtual void before() {}                                                            // each instruction
    virtual void outside_reset() {}                                                     // the RESET instruction
    bool interrupt(uint32_t level) { return interrupt(level, 24 + level); } bool interrupt(uint32_t level, uint32_t vector);      // true if the processor takes it now
    static std::vector<uint8_t> pairs(const std::vector<std::vector<uint8_t>> &files, bool lower_first = false);      // programs in two files: one has the upper half of each word

    M68kRegisters regs{}; const uint32_t clock; uint64_t now = 0; int extra = 0, strange = 0;   // strange: reads and writes where nothing is
private:
    struct Bus; int step(); static Machine68000 *me(void *m) { return (Machine68000 *)m; }
    static const M68kHost cpu_host; std::vector<uint64_t> cpu_memory; M68k *cpu; double budget = 0;
};
