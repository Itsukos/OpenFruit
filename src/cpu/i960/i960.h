// Intel 80960KA and KB, using MAME's instructions. The owner provides the memory.
#pragma once
#include <cstdint>
#include <memory>
#include <utility>
class I960Bus {
public:
	virtual uint8_t read_byte(uint32_t address) = 0;
	virtual uint16_t read_word(uint32_t address) = 0;
	virtual uint32_t read_dword(uint32_t address) = 0;
	virtual void write_byte(uint32_t address, uint8_t value) = 0;
	virtual void write_word(uint32_t address, uint16_t value) = 0;
	virtual void write_dword(uint32_t address, uint32_t value) = 0;
	// Every place takes long reads and writes at one address after another. That is what the 1 says.
	std::pair<uint8_t, uint16_t> read_byte_flags(uint32_t a) { return { read_byte(a), uint16_t(1) }; }
	std::pair<uint32_t, uint16_t> read_dword_flags(uint32_t a) { return { read_dword(a), uint16_t(1) }; }
	uint16_t write_byte_flags(uint32_t a, uint8_t v) { write_byte(a, v); return 1; }
	uint16_t write_dword_flags(uint32_t a, uint32_t v) { write_dword(a, v); return 1; }
protected:
	~I960Bus() = default;
};
struct I960Core;
class I960 {
public:
	explicit I960(I960Bus &bus); ~I960();
	void reset();                                       // reads the first words of the memory
	int run(int cycles);                                // at least this many. Returns how many it took
	void line(int number, bool on);                     // the four interrupts
	uint32_t place() const;
	bool would_take(int number) const;                  // an interrupt, if it came now
	bool broken() const;                                // after an instruction that does not exist
private:
	std::unique_ptr<I960Core> core;
};
