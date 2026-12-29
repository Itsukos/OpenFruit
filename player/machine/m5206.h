// Machines with a Motorola ColdFire 5206: a processor with chip selects, two timers, two serial ports and an I2C bus (Motorola calls it M-Bus) in the same chip.
#pragma once
#include "machine.h"
#include "../../src/cpu/m68000/m68000.h"
extern "C" {
#include "../../src/chips/mbus5206.h"
#include "../../src/chips/sim5206.h"
#include "../../src/chips/timer5206.h"
#include "../../src/chips/uart5206.h"
}

class Machine5206 : public Machine {
public:
    void run(int microseconds) final;
    uint32_t place() const override { return regs.pc; }
    bool alive() const override { return strange < 100000; }
protected:
    Machine5206();
    static constexpr uint32_t CLOCK = 40000000;
    void reset_chip();                                                                  // call it when the machine can answer reads
    virtual uint32_t outside_read(int select, uint32_t address, int size) = 0;          // select: which chip select, 0 to 7. address: from the start of what it covers. size: 1, 2 or 4 bytes
    virtual void outside_write(int select, uint32_t address, int size, uint32_t value) = 0;
    virtual void devices(int cycles) = 0;                                               // everything that is not in the chip
    virtual void before() {}                                                            // each instruction
    virtual uint8_t port_in() { return 0xFF; } virtual void port_out(uint8_t) {}
    virtual void serial(int port, uint8_t v) { (void)port; (void)v; }
    // The I2C bus. at: counts the bytes since the address, and starts at the address
    virtual void bus_start() {} virtual void bus_stop(uint8_t device) { (void)device; } virtual bool bus_answers(uint8_t device) = 0;
    virtual void bus_write(uint8_t device, int at, uint8_t v) = 0; virtual uint8_t bus_read(uint8_t device, int at) = 0;
    void interrupt(int line, bool on);                                                  // line: the pin, 1 to 7. The program gives each a level
    uint32_t read(uint32_t address, int size); void write(uint32_t address, int size, uint32_t value);

    M68kRegisters regs{}; Sim5206 sim{}; Timer5206 timer{}; Uart5206 uart{}; Mbus5206 mbus{}; uint64_t now = 0; int extra = 0, strange = 0;
private:
    struct Bus; enum Source { TIMER_1 = 8, TIMER_2, BUS, UART_1, UART_2, SOURCES };
    static Machine5206 *me(void *m) { return static_cast<Machine5206 *>(m); }
    int step(); void signal(int source, bool on, uint32_t mask_bit, uint32_t control);
    int find(uint32_t address, int fetch); int fetch_kind(uint32_t address); uint32_t get(uint32_t address, int size, int fetch); void waits(int cycles) { extra += cycles; }
    uint8_t chip_read(uint32_t o); void chip_write(uint32_t o, uint8_t v);
    uint16_t masked() const { return (uint16_t)(sim.bytes[0xC9] << 8 | sim.bytes[0xC8]); }
    static const M68kHost cpu_host; static const MbusHost bus_host; std::vector<uint64_t> cpu_memory; M68k *cpu; double budget = 0;
    uint32_t chip_at = 0, ram_at = 0; bool chip_on = false, ram_on = false, cache = false; std::array<uint8_t, 0x2000> own_ram{};
    std::array<uint32_t, 32> lines{}; uint32_t page = 0, page_line = 0;                 // the instruction cache, to know how long reading takes
    uint8_t pin_direction = 0, pins = 0, pins_before = 0; std::array<bool, SOURCES> taken{};
};
