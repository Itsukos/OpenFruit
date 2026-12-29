// Makes player/tested.h, the fingerprints of games that were tried: tested.exe <list of .gam files> <threads>. A fingerprint is a number made from the program of a game. Nothing of the game can be read from it.
#include "../player/game.h"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <set>
#include <thread>
extern "C" void chip_message(const char *, ...) {}
int main(int n, char **a) {
    if (n < 3) return 2; std::ifstream list(a[1]); std::vector<std::string> files; for (std::string s; std::getline(list, s);) { while (!s.empty() && s.back() > 0 && s.back() <= ' ') s.pop_back(); if (!s.empty()) files.push_back(s); }
    std::atomic<size_t> next = 0; std::mutex one; std::set<uint64_t> marks; int bad = 0; std::vector<std::thread> t;
    for (int k = atoi(a[2]); k-- > 0;) t.emplace_back([&] { for (size_t i; (i = next++) < files.size();) { Game g; std::string why; const bool good = load_game(std::filesystem::path(std::u8string(files[i].begin(), files[i].end())), g, why); std::scoped_lock l(one); if (good) marks.insert(fingerprint(g)); else { bad++; fprintf(stderr, "left out: %s\n", files[i].c_str()); } } });
    for (auto &x : t) x.join(); printf("// Fingerprints of the games that were tried. Made by tests/tested.cpp.\n#pragma once\n#include <cstdint>\nstatic constexpr uint64_t tested[] = {"); int c = 0; for (uint64_t m : marks) printf("%s0x%016llX,", c++ % 8 ? " " : "\n    ", (unsigned long long)m); printf("\n};\n"); fprintf(stderr, "%d programs, %d left out\n", c, bad); return 0;
}
