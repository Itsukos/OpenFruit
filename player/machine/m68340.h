// Machines with a Motorola 68340: a CPU32 processor with chip selects, two timers, two serial ports and two DMA channels in the same chip.
#pragma once
#include "machine.h"
#include "../../src/cpu/m68000/m68000.h"
extern "C" {
#include "../../src/chips/dma68340.h"
#include "../../src/chips/sim68340.h"
#include "../../src/chips/timer68340.h"
#include "../../src/chips/uart68340.h"
}

class Machine68340 : public Machine {
public:
    void run(int microseconds) final;
    uint32_t place() const override { return regs.pc; }
    bool alive() const override { return strange < 100000; }
protected:
    Machine68340();
    void reset_chip();                                                                  // call it when the machine can answer reads
    // The outside. select: which of the four chip selects answers, or 0. size: 1, 2 or 4 bytes
    virtual uint32_t outside_read(int select, uint32_t address, int size) = 0;
    virtual void outside_write(int select, uint32_t address, int size, uint32_t value) = 0;
    virtual void outside_reset() {}                                                     // the RESET instruction
    virtual void devices(int cycles) = 0;                                               // everything that is not in the chip
    virtual void before() {}                                                            // each instruction
    virtual uint8_t port_a_in() { return 0xFF; } virtual uint8_t port_b_in() { return 1; }
    virtual void port_a_out(uint8_t) {} virtual void port_b_out(uint8_t) {}
    virtual void serial_a(uint8_t) {} virtual void serial_b(uint8_t) {}
    virtual bool dma_waits(int channel) { (void)channel; return false; }                // channel 0 is the first
    virtual void dma_started(int channel) { (void)channel; } virtual void dma_stopped(int channel) { (void)channel; }
    virtual void clock_changed() {}
    void interrupt(int level, int vector) { sim68340_interrupt(&sim, &sim_host, (uint32_t)level, (uint32_t)vector); }
    uint32_t read(uint32_t address, int size, uint32_t space = 5); void write(uint32_t address, int size, uint32_t value, uint32_t space = 5);

    M68kRegisters regs{}; Sim68340 sim{}; Timer68340 timer{}; Uart68340 uart{}; Dma68340 dma{};
    uint32_t clock = 8388608; uint64_t now = 0; int extra = 0, strange = 0;             // now: cycles. extra: cycles that a slow device takes
private:
    struct Bus;
    int step(); bool raise(uint32_t level, uint32_t vector); uint32_t mask() const { return m68k_status(cpu) >> 8 & 7; }
    static Machine68340 *me(void *m) { return (Machine68340 *)m; }
    static const M68kHost cpu_host; static const Sim68340Host sim_host; static const Uart68340Host uart_host; static const DmaHost dma_host;
    struct Known { uint32_t block = ~0u; uint8_t read = 0, write = 0; }; std::array<Known, 1024> known;            // which chip select answers for a block of 256 bytes
    const Known &answers(uint32_t address); void forget() { known.fill({}); }
    std::vector<uint64_t> cpu_memory; M68k *cpu; uint32_t module_base = 0; double budget = 0;
};
