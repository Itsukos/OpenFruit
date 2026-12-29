// Coin devices on a serial line with the ccTalk protocol, that machines from about 1998 on use: a coin acceptor, a note acceptor and two hoppers.
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "des.h"
struct Game;
class CcTalk {
public:
    enum Kind { COINS, NOTES, HOPPER }; enum { COIN_ADDRESS = 2, HOPPER_ADDRESS, SECOND_HOPPER_ADDRESS, NOTE_ADDRESS = 40 };
    std::function<void(const std::vector<uint8_t> &)> reply;                            // a whole answer. The machine sends it back over the line
    void fit(const Game &game, bool with_coins = true);                                 // the devices that the layout asks for, with the keys that the game knows
    uint8_t hopper_key(int place) const { for (const Device &d : devices) if (d.own_address == HOPPER_ADDRESS) return d.secret_key[(size_t)place & 7]; return 0; }
    std::vector<uint8_t> keys() const; void set_keys(const std::vector<uint8_t> &kept, size_t at);  // programs change them, so they stay with the memory of the machine
    void reset(); void receive(uint8_t byte); void run(int microseconds);
    bool insert(Kind kind, int number);                                                 // coin or note 1 and so on. False if the program refuses it
    bool present(Kind kind) const { for (const Device &d : devices) if (d.kind == kind) return true; return false; }
    bool restart_wanted = false;                                                        // a device could not read the program. It is ready to pair when the machine starts again
    int paid = 0;                                                                       // coins out of the hoppers
private:
    struct Device {
        Kind kind; int own_address, model, address = 0; uint32_t serial = 0; std::string category, product, maker, build, software;
        bool enabled = true, on = false, escrow = false; uint16_t wanted = 0; uint8_t path = 4, status = 0, sorter = 0; int waiting = 0;
        struct Event { uint8_t a = 0, b = 0; }; std::array<Event, 5> events{}; uint8_t count = 0; std::array<uint8_t, 128> stored{}; std::vector<uint8_t> memory = std::vector<uint8_t>(2048);
        int left = 0, given = 0, orders = 0, total = 0; int64_t next = 0; std::array<uint8_t, 8> cipher{}; std::array<uint8_t, 6> key{}, saved_key{};
        bool secret = false, pairing = false, coded = false, paired_again = false, guessed = false, used = false, searched = false; int place = 0, repeats = 0; std::vector<uint8_t> asked; int strange = 0; std::vector<std::vector<uint8_t>> unread; int64_t heard = 0; Des::Block secret_key{};   // secret: talks in DES too. pairing: gives its keys to the program that asks. coded: messages are in code. used: the program asked it for coins or notes
        bool pair_again() { if (paired_again) return false; return pairing = paired_again = true; }    // once
        void event(uint8_t a, uint8_t b) { for (size_t i = 4; i; i--) events[i] = events[i - 1]; events[0] = Event{ a, b }; if (!++count) count = 1; }
    };
    bool find_key(Device &d); void add(Kind kind, int address, int model, bool secret); uint8_t any() { return (uint8_t)((random = random * 1103515245 + 12345) >> 16); }
    void send_secret(const Device &d, std::array<uint8_t, 14> data); void restart(Device &d); void message(Device &d); void send(const std::vector<uint8_t> &data, uint8_t header = 0); void text(const std::string &s) { send({ s.begin(), s.end() }); }
    const std::array<uint8_t, 6> *key = nullptr; /* of the message now: null for an open one */ std::vector<Device> devices; std::vector<uint8_t> in; int64_t now = 0, last = 0, answer_at = -1; std::vector<uint8_t> answer; uint32_t random = 1;
};
