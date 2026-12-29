// The container was made with a component called EasyCompression. In front is a header of 128 bytes, then blocks, each with a header of 16.
// The algorithms are public: RIPEMD-128 makes a key from a password, AES-128 decrypts in the "CTS" mode of the Delphi Encryption Compendium, deflate (RFC 1951) unpacks.
#include "unpack.h"
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>
using std::rotl;
static uint32_t word(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

using Block = std::array<uint8_t, 16>;
static Block ripemd128(const std::string &text) {
    static const uint8_t order[2][4][16] = {
        { {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}, {7,4,13,1,10,6,15,3,12,0,9,5,2,14,11,8}, {3,10,14,4,9,15,8,1,2,7,0,6,13,11,5,12}, {1,9,11,10,0,8,12,4,13,3,7,15,14,5,6,2} },
        { {5,14,7,0,9,2,11,4,13,6,15,8,1,10,3,12}, {6,11,3,7,0,13,5,10,14,15,8,12,4,9,1,2}, {15,5,1,3,7,14,6,9,11,8,12,2,10,0,4,13}, {8,6,4,1,3,11,15,0,5,12,2,13,9,7,10,14} } };
    static const uint8_t turn[2][4][16] = {
        { {11,14,15,12,5,8,7,9,11,13,14,15,6,7,9,8}, {7,6,8,13,11,9,7,15,7,12,15,9,11,7,13,12}, {11,13,6,7,14,9,13,15,14,8,13,6,5,12,7,5}, {11,12,14,15,14,15,9,8,9,14,5,6,8,6,5,12} },
        { {8,9,9,11,13,15,15,5,7,7,8,11,14,14,12,6}, {9,13,15,7,12,8,9,11,7,7,12,7,6,15,13,11}, {9,7,15,11,8,6,6,14,12,13,5,14,13,13,7,5}, {15,5,8,11,14,14,6,14,6,9,12,9,12,5,15,8} } };
    static const uint32_t add[2][4] = { { 0, 0x5A827999, 0x6ED9EBA1, 0x8F1BBCDC }, { 0x50A28BE6, 0x5C4DD124, 0x6D703EF3, 0 } };
    auto mix = [](int how, uint32_t x, uint32_t y, uint32_t z) { return how == 0 ? x ^ y ^ z : how == 1 ? (x & y) | (~x & z) : how == 2 ? (x | ~y) ^ z : (x & z) | (y & ~z); };
    std::vector<uint8_t> m(text.begin(), text.end()); m.push_back(0x80); while (m.size() % 64 != 56) m.push_back(0);
    for (int i = 0; i < 8; i++) m.push_back((uint8_t)((uint64_t)text.size() * 8 >> 8 * i));
    uint32_t h[4] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476 };
    for (size_t at = 0; at < m.size(); at += 64) {
        uint32_t v[2][4];
        for (int side = 0; side < 2; side++) {
            uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
            for (int round = 0; round < 4; round++) for (int i = 0; i < 16; i++) { uint32_t t = rotl(a + mix(side ? 3 - round : round, b, c, d) + word(&m[at + 4 * order[side][round][i]]) + add[side][round], turn[side][round][i]); a = d; d = c; c = b; b = t; }
            v[side][0] = a; v[side][1] = b; v[side][2] = c; v[side][3] = d;
        }
        uint32_t t = h[1] + v[0][2] + v[1][3]; h[1] = h[2] + v[0][3] + v[1][0]; h[2] = h[3] + v[0][0] + v[1][1]; h[3] = h[0] + v[0][1] + v[1][2]; h[0] = t;
    }
    Block out; for (int i = 0; i < 16; i++) out[i] = (uint8_t)(h[i / 4] >> 8 * (i % 4)); return out;
}

class Aes {
    uint8_t box[256], back[256], times[4][256], key[11][16];
    static uint8_t twice(uint8_t a) { return (uint8_t)(a << 1 ^ (a & 0x80 ? 0x1B : 0)); }
    static uint8_t multiply(uint8_t a, uint8_t b) { uint8_t r = 0; for (; b; b >>= 1, a = twice(a)) if (b & 1) r ^= a; return r; }
public:
    explicit Aes(const Block &k) {
        uint8_t p = 1, q = 1;                                                  // q is always 1 / p
        do { p ^= twice(p); q ^= q << 1; q ^= q << 2; q ^= q << 4; if (q & 0x80) q ^= 9; box[p] = q ^ rotl(q, 1) ^ rotl(q, 2) ^ rotl(q, 3) ^ rotl(q, 4) ^ 0x63; } while (p != 1);
        box[0] = 0x63; for (int i = 0; i < 256; i++) { back[box[i]] = (uint8_t)i; const uint8_t by[4] = { 14, 11, 13, 9 }; for (int j = 0; j < 4; j++) times[j][i] = multiply((uint8_t)i, by[j]); }
        memcpy(key[0], k.data(), 16); uint8_t extra = 1;
        for (int r = 1; r < 11; r++, extra = twice(extra)) for (int i = 0; i < 16; i++) key[r][i] = key[r - 1][i] ^ (i >= 4 ? key[r][i - 4] : (uint8_t)(box[key[r - 1][12 + (i + 1) % 4]] ^ (i ? 0 : extra)));
    }
    void encrypt(uint8_t *b) const {
        for (int r = 0; r <= 10; r++) {
            if (r) { uint8_t t[16]; for (int i = 0; i < 16; i++) t[i] = box[b[(i + 4 * (i % 4)) % 16]]; if (r == 10) memcpy(b, t, 16); else for (int i = 0; i < 16; i++) { const uint8_t *c = t + i / 4 * 4; b[i] = twice(c[i % 4]) ^ twice(c[(i + 1) % 4]) ^ c[(i + 1) % 4] ^ c[(i + 2) % 4] ^ c[(i + 3) % 4]; } }
            for (int i = 0; i < 16; i++) b[i] ^= key[r][i];
        }
    }
    void decrypt(uint8_t *b) const {
        for (int r = 10; r >= 0; r--) {
            for (int i = 0; i < 16; i++) b[i] ^= key[r][i];
            if (!r) break;
            uint8_t t[16]; if (r == 10) memcpy(t, b, 16); else for (int i = 0; i < 16; i++) { const uint8_t *c = b + i / 4 * 4; t[i] = times[0][c[i % 4]] ^ times[1][c[(i + 1) % 4]] ^ times[2][c[(i + 2) % 4]] ^ times[3][c[(i + 3) % 4]]; }
            for (int i = 0; i < 16; i++) b[(i + 4 * (i % 4)) % 16] = back[t[i]];
        }
    }
};
// Every block starts again with the same chain. What does not fill 16 bytes at the end is mixed with the encrypted chain.
static void decrypt(const Aes &aes, uint8_t *p, size_t size) {
    Block chain; chain.fill(0xFF); aes.encrypt(chain.data());
    for (; size >= 16; size -= 16, p += 16) { Block c; memcpy(c.data(), p, 16); aes.decrypt(p); for (int i = 0; i < 16; i++) { p[i] ^= chain[i]; chain[i] ^= c[i]; } }
    if (size) { aes.encrypt(chain.data()); for (size_t i = 0; i < size; i++) p[i] ^= chain[i]; }
}

bool inflate(std::span<const uint8_t> from, Bytes &to, size_t size) {
    static const uint16_t length_from[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, distance_from[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    struct Codes {                                                           // how many codes have each length, and what they mean in order
        uint16_t count[16] = {}, meaning[320] = {};
        void make(const uint8_t *lengths, int n) { uint16_t at[16] = {}; memset(count, 0, sizeof count); for (int i = 0; i < n; i++) count[lengths[i]]++; count[0] = 0; for (int i = 1; i < 15; i++) at[i + 1] = at[i] + count[i]; for (int i = 0; i < n; i++) if (lengths[i]) meaning[at[lengths[i]]++] = (uint16_t)i; }
    };
    size_t at = 0; uint32_t held = 0; int holds = 0; bool good = true;
    auto bits = [&](int n) { while (holds < n) { if (at >= from.size()) { good = false; return 0u; } held |= (uint32_t)from[at++] << holds; holds += 8; } uint32_t v = held & ((1u << n) - 1); held >>= n; holds -= n; return v; };
    auto next = [&](const Codes &c) { int code = 0, first = 0, index = 0; for (int n = 1; n < 16 && good; n++) { code |= (int)bits(1); int k = c.count[n]; if (code - k < first) return (int)c.meaning[index + code - first]; index += k; first = (first + k) << 1; code <<= 1; } good = false; return 0; };
    to.reserve(to.size() + size); size_t end = to.size() + size;
    for (bool last = false; !last && good;) {
        last = bits(1); uint32_t kind = bits(2); Codes letters, distances;
        if (kind == 0) {
            held = 0; holds = 0; if (at + 4 > from.size()) return false;
            size_t n = from[at] | from[at + 1] << 8; at += 4; if (at + n > from.size() || to.size() + n > end) return false;
            to.insert(to.end(), from.begin() + at, from.begin() + at + n); at += n; continue;
        }
        uint8_t lengths[320] = {};
        if (kind == 1) { for (int i = 0; i < 288; i++) lengths[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; letters.make(lengths, 288); memset(lengths, 5, 30); distances.make(lengths, 30); }
        else if (kind == 2) {
            static const uint8_t order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            int n = (int)bits(5) + 257, d = (int)bits(5) + 1, c = (int)bits(4) + 4; for (int i = 0; i < c; i++) lengths[order[i]] = (uint8_t)bits(3);
            letters.make(lengths, 19); memset(lengths, 0, sizeof lengths);
            for (int i = 0; i < n + d && good;) { int s = next(letters); if (s < 16) lengths[i++] = (uint8_t)s; else { uint8_t v = s == 16 && i ? lengths[i - 1] : 0; int times = s == 16 ? 3 + (int)bits(2) : s == 17 ? 3 + (int)bits(3) : 11 + (int)bits(7); if (i + times > n + d) return false; while (times--) lengths[i++] = v; } }
            distances.make(lengths + n, d); letters.make(lengths, n);
        } else return false;
        while (good) {
            int s = next(letters); if (s < 256) { if (to.size() >= end) return false; to.push_back((uint8_t)s); continue; }
            if (s == 256) break;
            if ((s -= 257) >= 29) return false;
            size_t n = length_from[s] + bits(s < 8 || s == 28 ? 0 : s / 4 - 1); int d = next(distances); if (d >= 30) return false;
            size_t distance = distance_from[d] + bits(d < 4 ? 0 : d / 2 - 1); if (distance > to.size() || to.size() + n > end) return false;
            while (n--) to.push_back(to[to.size() - distance]);
        }
    }
    return good && to.size() == end;
}

uint32_t layout_checksum(const uint8_t *p, size_t n) {                           // CRC-32, but starting at 0 and not inverted at the end
    static const auto table = [] { std::array<uint32_t, 256> t; for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int j = 0; j < 8; j++) v = v >> 1 ^ (v & 1 ? 0xEDB88320 : 0); t[i] = v; } return t; }();
    uint32_t v = 0; while (n--) v = v >> 8 ^ table[(uint8_t)(v ^ *p++)]; return v;
}
static bool open_with(std::span<const uint8_t> file, const std::string &password, Bytes &out, std::string &why) {
    Aes aes(ripemd128(password)); int packed = file[0x14], encrypted = file[0x16];
    if (encrypted) { uint8_t known[100]; memcpy(known, &file[0x1C], 100); decrypt(aes, known, 100); if (layout_checksum(known, 100) != word(&file[8])) { why = "it was saved with an unknown password"; return false; } }
    size_t at = 0x80; why = "it is damaged";
    for (uint32_t n = word(&file[12]); n--;) {
        if (at + 16 > file.size()) return false;
        uint32_t size = word(&file[at]), full = word(&file[at + 4]), sum = word(&file[at + 8]), next = word(&file[at + 12]);
        if (size > file.size() - at - 16 || full > 0x4000000 || (n && next <= at)) return false;
        Bytes b(&file[at] + 16, &file[at] + 16 + size); if (encrypted) decrypt(aes, b.data(), b.size());
        size_t start = out.size();
        if (packed == 0) out.insert(out.end(), b.begin(), b.end());
        else if (packed > 2) { why = "it is compressed in an unknown way"; return false; }
        else if (b.size() < 6 || !inflate(std::span(b).subspan(2), out, full)) return false;
        if (out.size() - start != full || layout_checksum(out.data() + start, full) != sum) return false;
        at = next;
    }
    why.clear(); return true;
}
Bytes unpack_layout(std::span<const uint8_t> file, std::string &why) {
    if (file.size() < 0x84 || memcmp(file.data(), "AACS", 4)) { why = "it is not a layout"; return {}; }
    // The password comes from the last four bytes of the file. A few layouts were saved with the same one for all.
    uint32_t v = word(&file[file.size() - 4]); for (int i = 0; i < 100; i++) { v ^= 0xC59A00; v = rotl((v & 0xFFFF00) | v << 24 | v >> 24, 3); }
    char own[9]; snprintf(own, sizeof own, "%08x", v);
    for (std::string password : { std::string(own), std::string("b67de657") }) { Bytes out; if (open_with(file, password, out, why)) return out; }
    return {};
}
