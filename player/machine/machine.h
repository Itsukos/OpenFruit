// What every fruit machine has in common, and the parts that many of them share. No Windows here.
#pragma once
#include "../layout/layout.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

// Everything a player can see. The numbers are the ones that layouts use.
struct Letters { std::array<uint32_t, 16> text{}; int brightness = 31; std::array<uint8_t, 96> dots{}; bool has_dots = false; };        // ASCII, with a comma or dot in the second byte. dots: six columns for each letter, the highest bit on top
inline constexpr int MATRIX_ROWS = 21, MATRIX_ACROSS = 9;                             // of a dot matrix. The last byte of a row has one light
struct Video { int width = 0, height = 0; std::vector<uint32_t> pixels; uint32_t turn = 0; };                      // a screen. turn: another number for each new picture
struct Outputs {
    std::array<uint8_t, 1536> lamp{};                                                   // brightness
    int lights = 0;                                                                     // where the numbers for lights that share lines with digits start: 0 if they are the same as the lamps
    std::array<uint32_t, 512> digit{}; std::array<uint8_t, 512> digit_light{};          // segments as the machine sends them
    std::array<Letters, 5> letters{}; std::array<uint8_t, MATRIX_ROWS * MATRIX_ACROSS> matrix{};
    std::array<uint8_t, 0x400> frame{}; bool frame_turned = false;                      // of the displays of Epoch, 35 by 42 dots, and spACE, 60 by 21, in the order of their memory
    std::array<uint8_t, 80> text{};                                                     // of a display of four lines, ASCII
    std::array<int, 12> reel{};                                                         // steps
    std::array<Video, 2> video;
    uint32_t meters = 0;                                                                // coils with current
};
struct ReelSetup { bool present = false, inverted = false, flip = false; int stops = 16, steps = 96, tab = 0, position = -1; };      // tab: which piece of metal the sensor looks for. position: when the game was last played, or -1
struct Game {                                                                           // a .gam file and what it needs
    std::string name, system; std::vector<uint8_t> rom_files, sound, matrix_rom, answers; /* of a security chip, .chr */ std::vector<std::vector<uint8_t>> roms, video_roms, slave_roms; std::vector<uint8_t> memory, clock, settings, small, card;   // memory: from the .ram file, clock: .rtc, settings: .eep, small: .e2p, card: .wsp
    std::array<uint8_t, 3> switches{}; bool data_port = false; std::array<std::string, 4> code_keys, secret_keys; /* of the coin device, the note reader and two hoppers */ int stake = 0, jackpot = 0, percentage = 0;      // as the machine sees them
    std::array<int, 3> chosen{};                                                        // the same three as numbers in the lists of game.h
    Layout layout; std::array<ReelSetup, 12> reel{};
    uint32_t setting(int tag, uint32_t missing = 0, int place = 0) const;                              // of the machine, from the layout
};

class Machine {
public:
    virtual ~Machine() = default;
    virtual void reset() = 0;
    virtual void run(int microseconds) = 0;
    virtual std::vector<uint8_t> memory() const = 0;                                    // what the battery keeps
    virtual uint32_t place() const = 0;                                                 // where the program is, for tests
    virtual bool alive() const { return true; }                                         // false after something no real program does
    // Coins. A coin is a short signal on one or more inputs. Its code is one or two steps of 12 bits: eight lines of the row for coins, or 0x100 and the number of any input.
    // Coins and notes for a device on a serial line are SERIAL_COIN or SERIAL_NOTE and their number.
    enum { SERIAL_COIN = 0x1000000, SERIAL_NOTE = 0x2000000, READER_NOTE = 0x3000000, USUAL_COIN = 0x4000000 };
    struct CoinTimes { int row = 5, on = 100, after = 5, pause = 0; };                  // milliseconds
    virtual uint8_t coin_lines(uint8_t usual) const { return usual; }                   // for a USUAL_COIN: some machines have the lines of the coin device in another order
    virtual CoinTimes coin_times() const { return {}; }
    virtual bool coin_input(int input) const { (void)input; return false; }             // inputs that only take the short signal of a coin. Some layouts have a plain button there
    virtual bool serial_coin(bool note, int number) { (void)note; (void)number; return false; }
    virtual bool reader_note(int number) { (void)number; return false; }                // for a note reader with lines of its own
    bool coin(uint32_t code);                                                           // false while the last coin is still going through
    void play(int microseconds);                                                        // like run, and moves the coins. What a player should call
    enum Switch { BACK_DOOR, CASH_DOOR, REFILL_KEY, TEST_BUTTON };
    virtual void turn(Switch which, bool on) { (void)which; (void)on; }                 // the parts behind the door
    virtual bool has_ball() const { return false; } virtual void roll(int x, int y) { (void)x; (void)y; }      // a trackball, in steps to the right and down
    void press(int input, bool down) { if (input < 0) { input = -input; down = !down; } int row = input >> 3; if (row >= 32) return; if (down) inputs[row] |= 1 << (input & 7); else inputs[row] &= ~(1 << (input & 7)); }
    Outputs out; std::array<uint8_t, 32> inputs{}; std::vector<int16_t> sound;          // sound: SOUND_RATE, one channel. The player empties it
private:
    void coin_line(bool on); uint32_t coin_code = 0; int coin_left = 0, coin_waits = 0;
};
constexpr int SOUND_RATE = 48000;
// How loud a volume of 0 to 1 is. The root: many programs only turn it up a hundredth of the way, because the machine has a strong amplifier.
inline float gain_of(float volume) { return std::sqrt(volume); }
std::unique_ptr<Machine> make_machine(const Game &game, std::string &why);              // none if we do not have it yet
std::unique_ptr<Machine> make_mpu4(const Game &game);
std::unique_ptr<Machine> make_mpu4_video(const Game &game);
std::unique_ptr<Machine> make_mpu4_plasma(const Game &game);
std::unique_ptr<Machine> make_pluto5(const Game &game);
std::unique_ptr<Machine> make_m1_video(const Game &game);
std::unique_ptr<Machine> make_ace_video(const Game &game);
std::unique_ptr<Machine> make_pcl_maxi(const Game &game);
std::unique_ptr<Machine> make_mpu5(const Game &game);
std::unique_ptr<Machine> make_scorpion4(const Game &game);
std::unique_ptr<Machine> make_scorpion5(const Game &game);
std::unique_ptr<Machine> make_epoch(const Game &game);
std::unique_ptr<Machine> make_impact(const Game &game);
std::unique_ptr<Machine> make_mps2(const Game &game);
std::unique_ptr<Machine> make_scorpion1(const Game &game);
std::unique_ptr<Machine> make_scorpion2(const Game &game);
std::unique_ptr<Machine> make_mpu3(const Game &game);
std::unique_ptr<Machine> make_proconn(const Game &game);
std::unique_ptr<Machine> make_system80(const Game &game);
std::unique_ptr<Machine> make_sru(const Game &game);
std::unique_ptr<Machine> make_system5(const Game &game);
std::unique_ptr<Machine> make_astra1(const Game &game);
std::unique_ptr<Machine> make_electrocoin(const Game &game);
std::unique_ptr<Machine> make_ace1(const Game &game);
std::unique_ptr<Machine> make_space(const Game &game);
std::unique_ptr<Machine> make_system85(const Game &game);
std::unique_ptr<Machine> make_mmm(const Game &game);
std::unique_ptr<Machine> make_system83(const Game &game);
std::unique_ptr<Machine> make_phoenix(const Game &game);
std::unique_ptr<Machine> make_mpu2(const Game &game);
std::unique_ptr<Machine> make_blackbox(const Game &game);
std::unique_ptr<Machine> make_m1(const Game &game);
// Written without a game to try, because we had none:
std::unique_ptr<Machine> make_inder(const Game &game);
std::unique_ptr<Machine> make_coinmaster(const Game &game);
std::unique_ptr<Machine> make_mach2000a(const Game &game);
std::unique_ptr<Machine> make_mach2000e(const Game &game);
std::unique_ptr<Machine> make_igt_splus(const Game &game);
std::unique_ptr<Machine> make_igt_s2000(const Game &game);
std::unique_ptr<Machine> make_electro(const Game &game);
// Settings that mean the same for every machine: which input a door, key or button is. 0xFF: the usual one, if there is one.
enum SwitchSetting { BACK_DOOR_INPUT = 0x1F, CASH_DOOR_INPUT, REFILL_INPUT = 0x2B, TEST_INPUT = 0x49 };

// A stepper motor with a tab that a sensor sees once in a turn.
class Reel {
public:
    void setup(const ReelSetup &s, int tab_start, int tab_end, int first) { setting = s; start = tab_start; end = tab_end; shift = first; if (s.position >= 0) { position = s.position % s.steps; phase = position & 7; } }
    void setup_usual(const ReelSetup &s, int first);                                    // with one of the places for the tab that most machines share
    bool drive(uint8_t coils);                                                          // true when it moved. The lines in the order that Barcrest uses
    bool drive_bfm(uint8_t coils);                                                      // the same for Bell-Fruit, who swapped two of them. Also moves flip reels
    void move(int steps) { if (setting.present) position = ((position + steps) % setting.steps + setting.steps) % setting.steps; }       // for machines whose reels have a processor of their own
    int at() const { return position; }
    bool tab() const;
    bool present() const { return setting.present; }
    bool flips() const { return setting.flip; }
    int shown() const { return ((shift - position) % setting.steps + setting.steps) % setting.steps; }
private:
    ReelSetup setting; int start = 92, end = 4, shift = 0, position = 1, phase = 0; uint8_t coils_now = 0;
};

// Lamps in rows that are lit one after another. Finds out for how much of its turn each lamp was on.
class LampRow {
public:
    void write(int row, uint8_t value, uint64_t now, uint8_t *lamps);                   // lamps: eight for each row
    void select(int row, uint64_t now, uint8_t *lamps);
private:
    void finish(uint64_t now, uint8_t *lamps);
    int row = -1; uint8_t value = 0; uint64_t since = 0, begin = 0; std::array<uint64_t, 8> on{}; std::array<std::array<uint8_t, 8>, 16> before{};
};
// Lamps that are written eight at a time. Programs dim one by leaving it out every other time.
template <size_t N> class DimLamps {
public:
    void write(size_t first, uint8_t value, uint8_t *lamps) {
        for (size_t i = 0; i < 8; i++) { uint8_t &h = history[first + i]; h = (uint8_t)((h << 1 | (value >> i & 1)) & 15); lamps[first + i] = 0x0420 >> h & 1 ? 60 : 0xE8C8 >> h & 1 ? 255 : 0; }
    }
private:
    std::array<uint8_t, N> history{};
};
// A lamp that the program switches directly. One that goes on and off quickly is dimmed.
class SwitchedLamp {
public:
    void set(bool v, uint64_t now) { if (v == on) return; const uint64_t t = now - since; (v ? dark : lit) = t; since = now; on = v; settled = false; if (t < STEADY) level = (uint8_t)(lit * 255 / std::max<uint64_t>(1, lit + dark)); }
    uint8_t shown(uint64_t now) { if (!settled && now - since >= STEADY) { settled = true; level = on ? 255 : 0; } return level; }
private:
    static constexpr uint64_t STEADY = 25000;
    bool on = false, settled = true; uint8_t level = 0; uint64_t since = 0, lit = 0, dark = 0;
};
class DigitRow {                                                                        // the same for digits of segments
public:
    void write(int row, uint8_t value, uint64_t now, uint32_t *digits, uint8_t *light);
    void select(int row, uint64_t now, uint32_t *digits, uint8_t *light);
private:
    int row = -1; uint8_t value = 0, best = 0; uint64_t since = 0, begin = 0, longest = 0;
};

// The controller of a display of sixteen letters: Rockwell 10937, OKI MSC1937 and others.
class LetterDisplay {
public:
    void reset_line(bool high); void clock(bool level, bool data);
    void byte(uint8_t value); void hold(bool line) { level = line; }                   // hold: the clock line, without taking a bit
    Letters shown;
private:
    bool running = false, level = true; uint8_t bits = 0, shift = 0, count = 0; int at = 15, digits = 16;
};
