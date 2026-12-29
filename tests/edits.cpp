// Changes layouts at random and undoes it all: edits.exe <list of .fml files> <number of threads>. After undoing everything a layout must be what it was, and after redoing it what it became. Only reads the files.
#include "../player/layout/edit.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <random>
#include <thread>
static bool same(const Settings &a, const Settings &b) {
    if (a.numbers != b.numbers || a.blocks != b.blocks || a.texts != b.texts || a.images.size() != b.images.size() || a.fonts.size() != b.fonts.size()) return false;
    for (auto &[t, i] : a.images) { auto k = b.images.find(t); if (k == b.images.end() || k->second.width != i.width || k->second.height != i.height || k->second.pixels != i.pixels) return false; }
    for (auto &[t, f] : a.fonts) { auto k = b.fonts.find(t); if (k == b.fonts.end() || k->second.name != f.name || k->second.size != f.size || k->second.colour != f.colour || k->second.style != f.style) return false; } return true;
}
static bool same(const Layout &a, const Layout &b) {
    if (a.items.size() != b.items.size() || a.machine != b.machine) return false;
    for (size_t n = 0; n < a.items.size(); n++) { const Item &x = a.items[n], &y = b.items[n]; if (x.kind != y.kind || x.left != y.left || x.top != y.top || x.width != y.width || x.height != y.height || x.number != y.number || x.screen != y.screen || !same(x.common, y.common) || !same(x.own, y.own)) return false; } return true;
}
static const char *check(const Bytes &file, unsigned seed) {
    Layout l; std::string why; if (!read_layout(file, l, why)) return "cannot be read"; const Layout first = l; Editing e(l); std::mt19937 dice(seed); const auto roll = [&](size_t n) { return (size_t)dice() % n; };
    for (int n = 0; n < 60; n++) {
        e.begin(); for (size_t many = 1 + roll(4); many-- > 0;) {
            const size_t size = l.items.size(), at = size ? roll(size) : 0;
            switch (size ? roll(6) : 1) {
            case 0: { Item &i = e.change(at); const auto p = properties(i); if (p.empty()) break; const Property &q = p[roll(p.size())]; if (q.what == What::TEXT) (q.own ? i.own : i.common).texts[q.tag] = "x"; else if (q.what != What::PICTURE && q.what != What::FONT && q.what != What::BLOCK) { const uint32_t v = q.what == What::YES ? 1u : (uint32_t)roll(100) + 1; set_property(i, q, v); if (property_value(i, q) != v) return "a setting was not set"; } break; }
            case 1: e.add(roll(size + 1), new_item(kinds_to_add()[roll(kinds_to_add().size())], l)); break;
            case 2: e.remove(at); break; case 3: e.move(at, roll(size)); break; case 4: e.place(at, (int)roll(500), (int)roll(500), (int)roll(300), (int)roll(300)); break;
            default: if (n % 9 == 0) { e.undo(); e.undo(); e.redo(); e.begin(); } break;
            }
        }
    }
    const Layout last = l; int steps = 0; while (e.undo()) steps++; if (e.changed()) return "says it is changed after undoing everything"; if (!same(l, first)) return "undoing gave something else"; while (steps-- > 0) if (!e.redo()) return "redo stopped early"; if (!same(l, last)) return "redoing gave something else";
    Layout again; if (!read_layout(write_layout(l), again, why)) return "cannot be read after writing"; return same(l, again) ? nullptr : "writing gave something else";
}
int main(int n, char **a) {
    if (n < 3) return 2; std::ifstream list(a[1]); std::vector<std::string> files; for (std::string s; std::getline(list, s);) { while (!s.empty() && s.back() <= ' ' && s.back() > 0) s.pop_back(); if (!s.empty()) files.push_back(s); }
    std::atomic<size_t> next = 0; std::atomic<int> bad = 0; std::mutex one; std::vector<std::thread> t; const int threads = atoi(a[2]);
    for (int k = 0; k < threads; k++) t.emplace_back([&] { for (size_t i; (i = next++) < files.size();) { std::ifstream f(std::filesystem::path(std::u8string(files[i].begin(), files[i].end())), std::ios::binary); const Bytes b{ std::istreambuf_iterator<char>(f), {} }; if (const char *w = check(b, (unsigned)i)) { bad++; std::scoped_lock l(one); printf("WRONG   %s: %s\n", files[i].c_str(), w); } } });
    for (auto &x : t) x.join(); printf("%zu layouts changed and undone, %d wrong\n", files.size(), (int)bad); return bad != 0;
}
