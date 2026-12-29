// Packs a layout for write_layout: the same container as in unpack.cpp, with deflate (RFC 1951) but without a password.
#include "unpack.h"
#include <algorithm>
#include <array>
#include <queue>
namespace {
struct Bits { Bytes &to; uint64_t held = 0; int holds = 0; void put(uint32_t v, int n) { held |= (uint64_t)v << holds; for (holds += n; holds >= 8; holds -= 8, held >>= 8) to.push_back((uint8_t)held); } void end() { if (holds) to.push_back((uint8_t)held); held = 0; holds = 0; } };
struct Codes {                                                                          // the shortest codes for how often each thing occurs, up to 15 bits
    std::vector<uint8_t> length; std::vector<uint16_t> code;
    explicit Codes(std::vector<uint32_t> often) : length(often.size()), code(often.size()) {
        if (std::count_if(often.begin(), often.end(), [](uint32_t n) { return n != 0; }) < 2) { often[0]++; often[1]++; }
        for (;; ) {
            struct Node { uint64_t weight; int at; bool operator<(const Node &o) const { return weight != o.weight ? weight > o.weight : at > o.at; } }; std::priority_queue<Node> q; std::vector<int> parent(often.size() * 2, -1); int next = (int)often.size();
            for (size_t i = 0; i < often.size(); i++) if (often[i]) q.push({ often[i], (int)i });
            while (q.size() > 1) { const Node a = q.top(); q.pop(); const Node b = q.top(); q.pop(); parent[(size_t)a.at] = parent[(size_t)b.at] = next; q.push({ a.weight + b.weight, next++ }); }
            int most = 0; for (size_t i = 0; i < often.size(); i++) if (often[i]) { int n = 0; for (int p = parent[i]; p >= 0; p = parent[(size_t)p]) n++; most = std::max(most, n); length[i] = (uint8_t)std::min(n, 255); }
            if (most <= 15) break; for (uint32_t &n : often) if (n) n = n / 2 + 1;
        }
        uint32_t v = 0; for (int n = 1; n < 16; n++, v <<= 1) for (size_t i = 0; i < length.size(); i++) if (length[i] == n) { uint32_t turned = 0; for (int k = 0; k < n; k++) turned |= (v >> k & 1) << (n - 1 - k); code[i] = (uint16_t)turned; v++; }
    }
    void put(Bits &b, size_t i) const { b.put(code[i], length[i]); }
};
constexpr uint16_t LENGTHS[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, DISTANCES[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
size_t class_of(const uint16_t *from, size_t count, uint32_t v) { return (size_t)(std::upper_bound(from, from + count, v) - from) - 1; }

void deflate(std::span<const uint8_t> from, Bytes &to) {
    struct Token { uint16_t length, value; }; Bits bits{ to }; std::vector<int32_t> last(1 << 16, -1), before(from.size(), -1);
    const auto hash = [&](size_t i) { return ((from[i] | from[i + 1] << 8 | (uint32_t)from[i + 2] << 16 | (uint32_t)from[i + 3] << 24) * 2654435761u) >> 16; };
    const auto know = [&](size_t i) { if (i + 4 <= from.size()) { int32_t &h = last[hash(i)]; before[i] = h; h = (int32_t)i; } };
    for (size_t i = 0;;) {
        std::vector<Token> tokens; std::vector<uint32_t> letters(286), distances(30); letters[256] = 1;
        while (i < from.size() && tokens.size() < 60000) {
            size_t best = 0, place = 0; if (i + 4 <= from.size()) { int tries = 24; for (int32_t p = last[hash(i)]; p >= 0 && i - (size_t)p <= 32768 && tries--; p = before[(size_t)p]) { const size_t most = std::min<size_t>(258, from.size() - i); size_t n = 0; while (n < most && from[(size_t)p + n] == from[i + n]) n++; if (n > best) { best = n; place = i - (size_t)p; if (n == most) break; } } }
            if (best >= 4) { tokens.push_back({ (uint16_t)best, (uint16_t)(place - 1) }); letters[257 + class_of(LENGTHS, 29, (uint32_t)best)]++; distances[class_of(DISTANCES, 30, (uint32_t)place)]++; for (size_t k = 0; k < best; k++) know(i + k); i += best; }
            else { tokens.push_back({ 0, from[i] }); letters[from[i]]++; know(i); i++; }
        }
        const bool end = i == from.size(); const Codes a(letters), d(distances); bits.put(end, 1); bits.put(2, 2); bits.put(29, 5); bits.put(29, 5); bits.put(15, 4);
        for (int k = 0; k < 19; k++) bits.put(k < 3 ? 0 : 4, 3);                        // the lengths themselves are all sent with 4 bits
        const auto four = [&](uint8_t v) { bits.put((uint32_t)((v & 1) << 3 | (v & 2) << 1 | (v & 4) >> 1 | v >> 3), 4); }; for (uint8_t v : a.length) four(v); for (uint8_t v : d.length) four(v);
        for (const Token &t : tokens) {
            if (!t.length) { a.put(bits, t.value); continue; }
            const size_t n = class_of(LENGTHS, 29, t.length), m = class_of(DISTANCES, 30, t.value + 1u); a.put(bits, 257 + n); bits.put(t.length - LENGTHS[n], n < 8 || n == 28 ? 0 : (int)n / 4 - 1); d.put(bits, m); bits.put(t.value + 1u - DISTANCES[m], m < 4 ? 0 : (int)m / 2 - 1);
        }
        a.put(bits, 256); if (end) break;
    }
    bits.end();
}
uint32_t adler(std::span<const uint8_t> s) { uint32_t a = 1, b = 0; for (uint8_t v : s) { a = (a + v) % 65521; b = (b + a) % 65521; } return b << 16 | a; }
void word(Bytes &b, uint32_t v) { for (int i = 0; i < 32; i += 8) b.push_back((uint8_t)(v >> i)); }
}
Bytes pack_layout(std::span<const uint8_t> data) {
    constexpr size_t PART = 1 << 20; const size_t parts = std::max<size_t>(1, (data.size() + PART - 1) / PART); Bytes to{ 'A', 'A', 'C', 'S' }; word(to, 0); word(to, 0); word(to, (uint32_t)parts); word(to, 0); to.push_back(1); to.resize(0x80);
    for (size_t i = 0; i < parts; i++) {
        const auto from = data.subspan(i * PART, std::min(PART, data.size() - i * PART)); Bytes packed{ 0x78, 0x9C }; deflate(from, packed); const uint32_t sum = adler(from); for (int k = 24; k >= 0; k -= 8) packed.push_back((uint8_t)(sum >> k));
        word(to, (uint32_t)packed.size()); word(to, (uint32_t)from.size()); word(to, layout_checksum(from.data(), from.size())); word(to, (uint32_t)(to.size() + 4 + packed.size())); to.insert(to.end(), packed.begin(), packed.end());
    }
    return to;
}
