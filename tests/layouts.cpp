// Opens layouts and says what is in them, or what is wrong. Also writes each one, in memory, and checks that it is still the same. Give it a file with a path on each line: layouts.exe list.txt [threads]
#include "../player/layout/layout.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <thread>
static bool same(const Settings &a, const Settings &b) {
    const auto image = [](const auto &x, const auto &y) { return x.first == y.first && x.second.width == y.second.width && x.second.height == y.second.height && x.second.pixels == y.second.pixels; }; const auto font = [](const auto &x, const auto &y) { return x.first == y.first && x.second.name == y.second.name && x.second.size == y.second.size && x.second.charset == y.second.charset && x.second.colour == y.second.colour && x.second.style == y.second.style; };
    return a.numbers == b.numbers && a.blocks == b.blocks && a.texts == b.texts && std::equal(a.images.begin(), a.images.end(), b.images.begin(), b.images.end(), image) && std::equal(a.fonts.begin(), a.fonts.end(), b.fonts.begin(), b.fonts.end(), font);
}
static bool same(const Layout &a, const Layout &b) { return a.machine == b.machine && std::equal(a.items.begin(), a.items.end(), b.items.begin(), b.items.end(), [](const Item &x, const Item &y) { return x.kind == y.kind && x.left == y.left && x.top == y.top && x.width == y.width && x.height == y.height && x.screen == y.screen && x.number == y.number && same(x.common, y.common) && same(x.own, y.own); }); }
int main(int argc, char **argv) {
    if (argc < 2) { puts("layouts <file with a path on each line> [threads]"); return 2; }
    std::ifstream list(argv[1]); std::vector<std::string> paths; for (std::string l; std::getline(list, l);) if (!l.empty()) paths.push_back(l);
    std::atomic<size_t> next = 0; std::map<int, int> kinds; int good = 0, bad = 0; size_t before = 0, after = 0; std::mutex lock; std::vector<std::thread> threads;
    for (int i = argc > 2 ? atoi(argv[2]) : 4; i--;) threads.emplace_back([&] {
        for (size_t n; (n = next++) < paths.size();) {
            std::ifstream f(std::filesystem::path((const char8_t *)paths[n].c_str()), std::ios::binary); Bytes b((std::istreambuf_iterator<char>(f)), {}); Layout l; std::string why; bool ok = read_layout(b, l, why); size_t size = 0; if (ok) { Layout again; const Bytes w = write_layout(l); size = w.size(); if (!read_layout(w, again, why) || !same(l, again)) { ok = false; why = "it changed when it was written: " + why; } }
            std::scoped_lock hold(lock); before += b.size(); after += size; if (ok) good++; else { bad++; printf("WRONG %s: %s (%zu items read)\n", paths[n].c_str(), why.c_str(), l.items.size()); } for (const Item &it : l.items) kinds[(int)it.kind]++;
        }
    });
    for (auto &t : threads) t.join();
    printf("%d good, %d wrong. %zu MB, written again %zu MB. Items by kind:", good, bad, before >> 20, after >> 20); for (auto [k, n] : kinds) printf(" %02X:%d", k, n); puts(""); return bad != 0;
}
