// Runs games in the new player and saves pictures of them. scene.exe list.txt folder [seconds] [threads]
#include "../player/game.h"
#include "../player/controls.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <thread>
extern "C" void chip_message(const char *, ...) {}
static void save(const std::string &path, const Paint &p) {
    uint32_t size = (uint32_t)p.pixels.size() * 4; uint8_t h[54] = { 'B', 'M' }; auto put = [&](int at, uint32_t v) { for (int i = 0; i < 4; i++) h[at + i] = (uint8_t)(v >> 8 * i); };
    put(2, size + 54); put(10, 54); put(14, 40); put(18, (uint32_t)p.width); put(22, (uint32_t)-p.height); h[26] = 1; h[28] = 32; put(34, size); std::ofstream f(path, std::ios::binary); f.write((const char *)h, 54); f.write((const char *)p.pixels.data(), size);
}
int main(int argc, char **argv) {
    std::ifstream list(argv[1]); std::vector<std::string> paths; for (std::string l; std::getline(list, l);) if (!l.empty()) paths.push_back(l);
    int seconds = argc > 3 ? atoi(argv[3]) : 20; std::atomic<size_t> next = 0; std::mutex lock; std::vector<std::thread> threads;
    for (int t = argc > 4 ? atoi(argv[4]) : 4; t--;) threads.emplace_back([&] { for (size_t n; (n = next++) < paths.size();) {
        Game g; std::string why, line; char b[300]; std::unique_ptr<Machine> m; auto now = [] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); };
        if (load_game(std::filesystem::path((const char8_t *)paths[n].c_str()), g, why)) m = make_machine(g, why);
        if (!m) line = "CANNOT " + why; else {
            double a = now(); Scene s(g.layout); Controls hands(s, *m); double c = now(), drawing = 0; int frames = 0;
            for (int i = 0; i < seconds * 50; i++) { m->play(20000); m->sound.clear(); if (i >= (seconds - 4) * 50) { double d = now(); s.update(m->out); drawing += now() - d; frames++; } }
            Paint whole = s.canvas; std::string missing; for (Kind k : s.missing) missing += " " + std::to_string((int)k);
            snprintf(b, sizeof b, "%4zu %4dx%-4d items %4zu made in %6.0f ms, drawing %6.2f ms per picture%s%s", n, s.canvas.width, s.canvas.height, s.items.size(), (c - a) * 1000, drawing * 1000 / frames, missing.empty() ? "" : ", not drawn:", missing.c_str()); line = b;
            save(std::string(argv[2]) + "/" + std::to_string(n) + ".bmp", s.canvas);
        }
        std::scoped_lock hold(lock); printf("%-50.50s %s\n", paths[n].substr(paths[n].find_last_of("/\\") + 1).c_str(), line.c_str()); fflush(stdout);
    } });
    for (auto &t : threads) t.join();
}
