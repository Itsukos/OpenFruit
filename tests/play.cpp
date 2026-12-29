// Runs games in the new player without a window, and shows what is on their displays. play.exe list.txt [seconds] [threads]: the list has the path of a .gam file on each line.
#include "../player/controls.h"
#include "../player/game.h"
#include <atomic>
#include <cstdio>
#include <fstream>
#include <mutex>
#include <thread>
extern "C" void chip_message(const char *, ...) {}
static std::string text_of(const Letters &l) { std::string s; for (int k = 16; k--;) { uint32_t c = l.text[(size_t)(l.has_dots ? 15 - k : k)]; if (c & 0x10000) { s += '*'; continue; } s += c & 0xFF ? (char)c : ' '; if (c >> 8) s += (char)(c >> 8); } return s; }
static std::string shown_text(const Outputs &o) { std::string all; for (const Letters &l : o.letters) { std::string t = text_of(l); if (t.find_first_not_of(' ') != std::string::npos) all += (all.empty() ? "" : "/") + t; } return all; }
int main(int argc, char **argv) {
    std::ifstream list(argv[1]); std::vector<std::string> paths; for (std::string l; std::getline(list, l);) if (!l.empty()) paths.push_back(l);
    const bool until = argc > 4;                                                            // any fourth argument: stop at a game as soon as it plays, with more coins and only the time to start left alone
    int seconds = argc > 2 ? atoi(argv[2]) : 20; std::atomic<size_t> next = 0; std::mutex lock; std::vector<std::thread> threads;
    for (int t = argc > 3 ? atoi(argv[3]) : 4; t--;) threads.emplace_back([&] { for (size_t n; (n = next++) < paths.size();) {
        Game g; std::string why; std::string line; char b[300]; std::unique_ptr<Machine> m; if (load_game(std::filesystem::path((const char8_t *)paths[n].c_str()), g, why)) m = make_machine(g, why);
        if (!m) line = "CANNOT " + why; else {
            // The first third is left alone. Then come coins, and then every button of the layout is pressed in turn. A game that plays spins its reels now.
            int lit = 0, loud = 0, turned = 0, digits = 0; std::string last, idle; std::array<uint8_t, 1536> ever{}; std::vector<SceneItem *> buttons, coin_buttons; Scene scene(g.layout); Controls hands(scene, *m); bool letters = false, from_none = false; int part = seconds * 50 / 3;
            bool real_coins = false; for (auto &i : scene.items) if (i->item.common.number(0x19)) real_coins = true;   // without coins in the layout, the high inputs are the most likely ones
            auto door = [&](const Item &i) { for (int tag : { 0x1F, 0x20, 0x2B, 0x49 }) if (g.setting(tag, 255) == i.common.number(0x18)) return true; return i.kind == Kind::check_box; };   // doors, keys and settings are left alone.
            for (auto &i : scene.items) if (i->item.common.number(0x19) || (i->item.common.number(0x17) && !door(i->item))) ((real_coins ? i->item.common.number(0x19) != 0 : i->item.common.number(0x18) >= 40) ? coin_buttons : buttons).push_back(i.get());
            // But in some layouts the start button has the number of a door. So those that have a key on the keyboard wait until the last third, and are only pressed if no reel has turned by then.
            std::vector<SceneItem *> doubtful; for (auto &i : scene.items) if (i->item.common.number(0x17) && !i->item.common.number(0x19) && i->item.common.number(0x15) && i->item.kind != Kind::check_box && door(i->item)) doubtful.push_back(i.get());
            if (!doubtful.empty()) { auto again = buttons; for (int k = 0; k < 2; k++) buttons.insert(buttons.end(), again.begin(), again.end()); for (int k = 0; k < 3; k++) for (SceneItem *i : doubtful) { buttons.push_back(i); buttons.insert(buttons.end(), again.begin(), again.end()); } }
            for (const auto &i : g.layout.items) if (i.kind == Kind::letters || i.kind == Kind::dot_letters || i.kind == Kind::new_letters || i.kind == Kind::matrix_letters || i.kind == Kind::epoch_letters) letters = true;
            auto reels = m->out.reel; auto shown = m->out.digit;
            for (int i = 0; i < part * 3; i++) {
                if (i == part) { idle = shown_text(m->out); shown = m->out.digit; }
                if (i >= part) { const int pace = 200; bool coins = (i < part + (until ? 8 : 3) * pace || (until && (i - part) / pace % 12 < 4)) && !coin_buttons.empty(); const auto &from = coins ? coin_buttons : buttons; int k = i - part, step = k % (coins ? pace : 25);   // a machine refuses coins that come too fast
                    if (from.empty()) from_none = true; else if (SceneItem &b = *from[(size_t)k / (coins ? pace : 25) % from.size()]; step == 0) { if ((!turned && i > part * 2) || std::find(doubtful.begin(), doubtful.end(), &b) == doubtful.end()) hands.press(b, true); } else if (step == 8) hands.press(b, false); }
                m->play(20000); for (int16_t s : m->sound) if (s > 1500 || s < -1500) loud++; m->sound.clear(); for (size_t k = 0; k < ever.size(); k++) ever[k] |= m->out.lamp[k] > 40;
                if (i >= part) for (size_t k = 0; k < 12; k++) turned += reels[k] != m->out.reel[k];
                if (i > part) for (size_t k = 0; k < 512; k++) digits += shown[k] != m->out.digit[k];
                reels = m->out.reel; shown = m->out.digit;
                if (until && turned > 30 && (loud || g.sound.empty())) break;
            }
            last = shown_text(m->out); for (uint8_t e : ever) lit += e;
            snprintf(b, sizeof b, "%s %s [%s] then [%s] lamps %3d turned %5d digits %5d sound %6d", m->alive() ? "ok    " : "STRAY ", from_none ? "nobutton" : letters ? "letters " : "none    ", idle.c_str(), last.c_str(), lit, turned, digits, loud); line = b;
        }
        std::scoped_lock hold(lock); printf("%-60.60s %s\n", paths[n].substr(paths[n].find_last_of("/\\") + 1).c_str(), line.c_str()); fflush(stdout);
    } });
    for (auto &t : threads) t.join();
}
