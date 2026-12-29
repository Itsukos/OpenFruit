// Machines with a Motorola 68307: a 68000 processor with chip selects, two ports, two timers, a serial port and an I2C bus (Motorola calls it M-Bus) in the same chip.
#pragma once
#include "machine.h"
#include "../../src/cpu/m68000/m68000.h"
extern "C" {
#include "../../src/chips/timer68307.h"
#include "../../src/chips/uart68307.h"
}

class Machine68307 : public Machine {
public:
    void run(int microseconds) final;
    uint32_t place() const override { return regs.pc; }
    bool alive() const override { return strange < 100000; }
protected:
    explicit Machine68307(uint32_t cycles_per_second);
    void reset_chip();                                                                  // call it when the machine can answer reads
    virtual uint32_t outside_read(int select, uint32_t address, int size) = 0;          // address: from the start of what the chip select covers. size: 1, 2 or 4 bytes
    virtual void outside_write(int select, uint32_t address, int size, uint32_t value) = 0;
    virtual void devices(int cycles) = 0;                                               // everything that is not in the chip
    virtual void before() {}                                                            // each instruction
    virtual uint16_t port_b_in() { return 0; }
    virtual void port_a_out(uint8_t changed, uint8_t now) { (void)changed; (void)now; } virtual void port_b_out(uint16_t changed, uint16_t now) { (void)changed; (void)now; }
    virtual void serial(uint8_t) {}
    // The I2C bus. at: counts the bytes since the address, and starts at the address
    virtual void bus_write(uint8_t device, int at, uint8_t value) { (void)device; (void)at; (void)value; } virtual uint8_t bus_read(uint8_t device, int at) { (void)device; (void)at; return 0xFF; }
    bool external_interrupt() const { return vectors_set && sim_word(LICR2) & 7 && sim_word(PBCNT) & 0x8000; }      // whether the program listens to the line that shares a pin with port B
    bool interrupt(bool line) { return external_interrupt() && signal(EXTERNAL, line, sim_word(LICR2) & 7, 9); }                          // true if the processor takes it now
    uint32_t read(uint32_t address, int size); void write(uint32_t address, int size, uint32_t value);

    M68kRegisters regs{}; Timer68307 timer{}; Uart68307 uart{}; const uint32_t clock; uint64_t now = 0; int extra = 0, strange = 0;
private:
    enum { PACNT = 0x10, PADDR = 0x12, PADAT = 0x14, PBCNT = 0x16, PBDDR = 0x18, PBDAT = 0x1A, LICR1 = 0x20, LICR2 = 0x22, PICR = 0x24, PIVR = 0x26, SELECTS = 0x40 };
    struct Bus; int step(); bool raise(uint32_t level, uint32_t vector); enum Source { TIMER_1, TIMER_2, UART, BUS, EXTERNAL }; std::array<bool, 5> taken{};
    bool signal(Source s, bool line, uint32_t level, uint32_t vector) { if (!line) { taken[s] = false; return false; } if (level == 7 && taken[s]) return false; return taken[s] = raise(level, vector); }        // level 7 cannot be refused, so it only counts when the line changes
    uint16_t sim_word(uint32_t o) const { return (uint16_t)(sim[o] << 8 | sim[o + 1]); }
    int find(uint32_t address) const { for (size_t i = 0; i < 4; i++) if (on[i] && (address & mask[i]) == base[i]) return (int)i + 1; return 0; }
    uint8_t sim_read(uint32_t o); void sim_write(uint32_t o, int size, uint32_t v);
    uint8_t mbus_read(uint32_t o); void mbus_write(uint32_t o, uint8_t v); void mbus_run(int cycles);
    static Machine68307 *me(void *m) { return (Machine68307 *)m; }
    static const M68kHost cpu_host; std::vector<uint64_t> cpu_memory; M68k *cpu; double budget = 0; int uart_wait = 0;
    std::array<uint8_t, 0x50> sim{}; std::array<uint32_t, 4> base{}, mask{}; std::array<bool, 4> on{}; bool vectors_set = false;
    uint16_t module_register = 0xBFFF; uint32_t module_base = 0, second_register = 0x7F010; bool module_on = false;
    enum Phase { IDLE, ADDRESS, SENDING, RECEIVING };
    struct { uint8_t address = 0, divider = 0, control = 0, status = 0, out = 0, in = 0, device = 0; bool reading = false; int phase = IDLE, at = 0, wait = 0; } mbus;
};
