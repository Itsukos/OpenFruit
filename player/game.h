#pragma once
#include "machine/machine.h"
#include <filesystem>
// Reads a .gam file, its layout, ROMs and saved memory. Only reads: nothing in the folder of the game changes.
std::filesystem::path layout_of(const std::filesystem::path &gam, std::string &name);      // where its layout is, and what the game is called. Empty if it names none
uint64_t fingerprint(const Game &game);                                                // of its program, to recognise games that were tried
bool load_game(const std::filesystem::path &gam, Game &game, std::string &why);
// What the owner of a machine sets with keys and switches: stake, jackpot and percentage from these lists (0: no key), and up to three rows of eight switches. The user's own choice is a small text file in the words of a .gam.
enum { STAKE, JACKPOT, PERCENTAGE };
extern const std::vector<const wchar_t *> choices[3];
void choose(Game &game, int what, int number);
void read_choices(const std::filesystem::path &path, Game &game);
bool write_choices(const std::filesystem::path &path, const Game &game);
std::vector<uint8_t> read_file(const std::filesystem::path &path);
