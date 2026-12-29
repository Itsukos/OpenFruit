#include "cctalk.h"
#include "machine.h"
#include <algorithm>
#include <iterator>
namespace {
constexpr const char *coin_names[] = { "GB100B", "GB050B", "GB020A", "GB010B", "TK477A", "GB200A", "GB005A" }, *note_names[] = { "GB0005A", "GB0010A", "GB0020A" };
/* Note acceptors talk in code. Address and length stay readable. Six digits are the key, and the user of the line may change them. Real ones come with 1 to 6. Files without the digits mean six zeros. */
constexpr uint8_t bits_of[10] = { 7, 4, 5, 3, 1, 2, 3, 2, 6, 1 };
uint8_t mirrored(uint8_t v) { uint8_t r = 0; for (int i = 0; i < 8; i++) r |= (v >> i & 1) << (7 - i); return r; }
uint16_t crc16(uint16_t c, uint8_t v) { c ^= v << 8; for (int i = 0; i < 8; i++) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); return c; }
void swap_bits(uint8_t *p, int n, const std::array<uint8_t, 6> &key) { for (int i = 0; i < n; i++) if (key[3] >> (i & 3) & 1) p[i] = mirrored(p[i]); }
void mix(uint8_t *p, int n, uint8_t v) { for (int i = 0; i < n; i++) p[i] ^= v; }
void encode(uint8_t *p, int n, const std::array<uint8_t, 6> &key) {
    mix(p, n, (uint8_t)~(key[0] * 16 + key[4])); swap_bits(p, n, key);
    for (int round = 0; round < 12; round++) {
        int in = p[n - 1] & 1; for (int i = 0; i < n; i++) in ^= p[i] >> bits_of[(key[1] + i) % 10] & 1;
        for (int i = 0; i < n; i++) { int out = p[i] & 1; out ^= (key[5] ^ 99) >> (round + i & 7) & 1; p[i] = (uint8_t)(p[i] >> 1 | in << 7); in = out; }
    }
    mix(p, n, (uint8_t)(key[2] * 0x11));
}
void decode(uint8_t *p, int n, const std::array<uint8_t, 6> &key) {
    mix(p, n, (uint8_t)(key[2] * 0x11));
    for (int round = 11; round >= 0; round--) {
        int in = p[0] >> 7; for (int i = 0; i < n; i++) in ^= p[i] >> (bits_of[(key[1] + i) % 10] - 1) & 1;
        for (int i = n - 1; i >= 0; i--) { int out = p[i] >> 7; out ^= (key[5] ^ 99) >> (round + i - 1 & 7) & 1; p[i] = (uint8_t)(p[i] << 1 | in); in = out; }
    }
    swap_bits(p, n, key); mix(p, n, (uint8_t)~(key[0] * 16 + key[4]));
}
uint16_t sum_of(const std::vector<uint8_t> &m) { uint16_t c = 0; for (size_t i = 0; i + 1 < m.size(); i++) if (i != 2) c = crc16(c, m[i]); return c; }
bool readable(const std::vector<uint8_t> &m, const std::array<uint8_t, 6> &k) { std::vector<uint8_t> clear = m; decode(&clear[2], (int)clear.size() - 2, k); const uint16_t c = sum_of(clear); return clear[2] == (uint8_t)c && clear.back() == c >> 8 && (clear.size() > 5 || clear[3] == 254 || clear[3] == 1 || clear[3] == 159); }
constexpr int PAUSE = 50000, ANSWER = 2400, COIN_TIME = 250000, SILENT = 5000000, RETRY = 150000, STRANGE = 7, PATIENT = 5, FEW = 3;                         // microseconds
}
void CcTalk::fit(const Game &g, bool with_coins) {
    enum { SECRET = 0x5F, HOPPER_MODELS = 0x90, ACCEPTORS = 0x91 }; const uint32_t secret = g.setting(SECRET);
    if (with_coins && g.setting(ACCEPTORS, 1)) add(COINS, COIN_ADDRESS, 1, secret & 1);
    if (g.setting(ACCEPTORS, 1, 1)) add(NOTES, NOTE_ADDRESS, 1, secret & 2);
    for (int i = 0; i < 2; i++) if (int model = (int)g.setting(HOPPER_MODELS, 1, i)) add(HOPPER, HOPPER_ADDRESS + i, model, secret & 4 << i && model != 1);
    bool first = true; for (const auto &k : g.secret_keys) first &= k.empty();        // never paired: the devices are ready for it
    for (Device &d : devices) {
        const size_t n = d.kind == COINS ? 0 : d.kind == NOTES ? 1 : (size_t)d.own_address - 1; const std::string &digits = g.code_keys[n], &hex = g.secret_keys[n];
        if (digits.size() >= 6) for (size_t i = 0; i < 6; i++) d.key[i] = (uint8_t)(digits[i] - '0' & 15);
        d.saved_key = d.key; if (hex.size() >= 16) for (size_t i = 0; i < 8; i++) d.secret_key[i] = (uint8_t)strtoul(hex.substr(i * 2, 2).c_str(), nullptr, 16); else d.pairing = d.secret && first;
    }
}
std::vector<uint8_t> CcTalk::keys() const {
    std::vector<uint8_t> r; for (const Device &d : devices) { r.insert(r.end(), d.key.begin(), d.key.end()); r.insert(r.end(), d.secret_key.begin(), d.secret_key.end()); r.push_back(d.pairing); } return r;
}
void CcTalk::set_keys(const std::vector<uint8_t> &kept, size_t at) {
    if (kept.size() < at + devices.size() * 15) return;
    for (Device &d : devices) { for (uint8_t &k : d.key) k = kept[at++]; for (uint8_t &k : d.secret_key) k = kept[at++]; d.pairing = kept[at++]; }
}
void CcTalk::add(Kind kind, int address, int model, bool secret) {
    Device d{}; d.secret = secret; d.coded = kind == NOTES; d.kind = kind; d.own_address = address; d.model = model; d.serial = (kind == HOPPER ? 0x121140u : 0x121160u) + (uint32_t)address;
    if (kind == HOPPER) { const char *names[3] = { "SCH2", "SCH3", "SCH5" }; d.category = "Payout"; d.product = names[std::clamp(model, 1, 3) - 1]; d.maker = "Money Controls"; d.build = "Lev HiLo"; d.software = d.product + (model == 2 ? "-V2.3" : "-V2.3J"); }
    else if (kind == COINS) { d.category = "Coin Acceptor"; d.product = "SR5i"; d.maker = "Money Controls"; d.build = "STD01   "; d.software = "CRS-F1-V1.09"; }
    else { d.category = "Bill Validator"; d.product = "EBA-22-PB2"; d.maker = "JCM"; d.build = "Standard"; d.software = "V4.03-07"; }
    restart(d); devices.push_back(d);
}
void CcTalk::restart(Device &d) {
    d.address = d.own_address; d.enabled = d.kind != NOTES; d.on = d.escrow = false; d.wanted = 0; d.path = d.kind == NOTES ? 2 : 4; d.status = 0; d.sorter = 0; d.count = 0; d.left = d.given = d.orders = 0; d.waiting = 0; d.events = {};
}
void CcTalk::reset() { restart_wanted = false; for (Device &d : devices) { restart(d); d.total = 0; } in.clear(); answer.clear(); answer_at = -1; paid = 0; }
// The program still knows the digits of a device that is long gone. There are only a million, so its own messages tell which: the short ones ask whether the device is there.
bool CcTalk::find_key(Device &d) {
    std::array<uint8_t, 6> k{};
    for (int &n = d.place; n < 1000000;) {
        for (int i = 0, q = n; i < 6; i++, q /= 10) k[(size_t)i] = (uint8_t)(q % 10);
        n++;
        bool all = true; for (const auto &m : d.unread) if (!readable(m, k)) { all = false; break; }
        if (all) { d.key = k; return true; }
    }
    d.place = 0; return false;
}
void CcTalk::receive(uint8_t v) {
    if (now - last > PAUSE) in.clear();
    last = now; in.push_back(v); if (in.size() < 5 || in.size() < 5u + in[1]) return;
    key = nullptr;
    for (Device &d : devices) if (d.coded && d.address == in[0]) {
        for (const std::array<uint8_t, 6> &k : { d.key, d.saved_key, std::array<uint8_t, 6>{}, std::array<uint8_t, 6>{ 1, 2, 3, 4, 5, 6 }, std::array<uint8_t, 6>{ 15, 15, 15, 15, 15, 15 } }) {      // files without the digits: a program keeps what it learned, or has empty memory
            std::vector<uint8_t> clear = in; decode(&clear[2], (int)clear.size() - 2, k); const uint16_t c = sum_of(clear);
            if (clear[2] == (uint8_t)c && clear.back() == c >> 8) {
                if (k != d.key && d.strange >= FEW && d.pair_again()) restart_wanted = true;                                                    // it tried a code we do not know, then the one of a new device
                if (!d.asked.empty() && clear != d.asked && d.asked[3] != 254 && d.asked[3] != 1 && k == d.key) d.place = 0;                     // it understood an answer and went on: this code is right
                const bool again = d.place && clear == d.asked && now - d.heard < RETRY; d.repeats = again ? d.repeats + 1 : 0; d.asked = clear;
                d.guessed |= k != d.key; d.heard = now; d.key = k; d.strange = 0; in = std::move(clear); in[2] = 1; if (d.repeats) { d.repeats = 0; find_key(d); }                                              // two codes can look alike in short messages. It does not understand the answers: try the next one
                key = &d.key; message(d); in.clear(); return; }
        }
    }
    uint8_t sum = 0; for (uint8_t b : in) sum += b;
    if (sum) for (Device &d : devices) if (d.coded && d.address == in[0]) {
        if (d.unread.size() < 4 && std::find(d.unread.begin(), d.unread.end(), in) == d.unread.end()) { d.unread.push_back(in); d.searched = false; d.place = 0; }
        // One long message fits a dozen codes, so it takes two. Programs try one code three times, and may know the right one too.
        if (d.strange + 1 >= PATIENT && !d.searched && (d.unread.size() > 1 || in.size() == 5)) { d.searched = true; if (find_key(d)) { d.guessed = true; d.heard = now; d.strange = 0; decode(&in[2], (int)in.size() - 2, d.key); in[2] = 1; key = &d.key; message(d); in.clear(); return; } }
    }
    for (Device &d : devices) if (d.address == in[0]) {
        if (!sum) { message(d); break; }
        if (d.coded && ++d.strange == STRANGE && d.pair_again()) { restart_wanted = true; if (d.key == std::array<uint8_t, 6>{}) d.key = { 1, 2, 3, 4, 5, 6 }; }     // the program knows another code: tell it ours when it starts again
        break;
    }
    in.clear();
}
void CcTalk::send(const std::vector<uint8_t> &data, uint8_t header) {
    std::vector<uint8_t> m = { in[2], (uint8_t)data.size(), in[0], header }; m.insert(m.end(), data.begin(), data.end());
    if (key) { m[2] = 0; m.push_back(0); const uint16_t c = sum_of(m); m[2] = (uint8_t)c; m.back() = (uint8_t)(c >> 8); encode(&m[2], (int)m.size() - 2, *key); }
    else { uint8_t sum = 0; for (uint8_t b : m) sum += b; m.push_back((uint8_t)-sum); }
    answer = std::move(m); answer_at = now + ANSWER;
}
// Sixteen bytes in two blocks: a checksum around fourteen.
void CcTalk::send_secret(const Device &d, std::array<uint8_t, 14> data) {
    uint16_t c = 0; for (uint8_t b : data) c = crc16(c, b);
    std::vector<uint8_t> v = { (uint8_t)c }; v.insert(v.end(), data.begin(), data.end()); v.push_back((uint8_t)(c >> 8)); const Des des(d.secret_key); des.encode(&v[0]); des.encode(&v[8]); send(v);
}
void CcTalk::run(int microseconds) {
    now += microseconds; if (answer_at >= 0 && now >= answer_at) { answer_at = -1; if (reply) reply(answer); }
    for (Device &d : devices) {
        if (d.kind == NOTES && d.guessed && !d.used && d.secret && now - d.heard > SILENT) { d.guessed = false; if (d.pair_again()) restart_wanted = true; }          // it found the device but does not want it, because they never met
        if (d.left && now >= d.next) { d.left--; d.given++; d.total++; paid++; d.next = now + COIN_TIME; }
        if (d.waiting < 0 && now >= d.next) { d.event((uint8_t)-d.waiting, 0); d.waiting = 0; }
    }
}
bool CcTalk::insert(Kind kind, int n) {
    for (Device &d : devices) if (d.kind == kind) {
        if (!d.enabled || n < 1 || n > 16 || !(d.wanted >> (n - 1) & 1)) { if (kind == COINS) d.event(0, d.enabled ? (uint8_t)(127 + n) : 2); return false; }
        if (kind == COINS) d.event((uint8_t)n, d.stored[(size_t)(d.sorter >> (n - 1) & 1 ? n * 4 : n * 4 + 1) & 127]);
        else { if (d.waiting) return false; d.waiting = n; if (d.path & 2) d.event((uint8_t)n, 1); else { d.event((uint8_t)n, 0); d.waiting = 0; } }
        return true;
    }
    return false;
}
void CcTalk::message(Device &d) {
    const uint8_t *data = &in[4]; const size_t length = in[1]; const uint8_t a = length ? data[0] : 0, b = length > 1 ? data[1] : 0;
    switch (in[3]) {                                                                    // the same for all
    case 1: restart(d); send({}); return;
    case 2: send({ 0, 0, 0 }); return;
    case 3: case 136: case 254: send({}); return;
    case 137: send({}); d.place = 0; d.unread.clear(); for (size_t i = 0; i < 3 && i < length; i++) { d.key[i * 2] = data[i] & 15; d.key[i * 2 + 1] = data[i] >> 4; } return;
    case 4: send({ 1, 4, (uint8_t)(d.kind != HOPPER ? 6 : d.model == 1 ? 0x35 : 0x36) }); return;
    case 110: {                                                                         // a new key: the old and the new one, a byte of each in turn
        if (!d.secret || length < 16) return;
        const Des des(d.secret_key); std::array<uint8_t, 16> v; std::copy_n(data, 16, v.begin()); des.decode(&v[0]); des.decode(&v[8]);
        for (size_t i = 0; i < 8; i++) if (v[i * 2] != d.secret_key[i]) return;
        for (size_t i = 0; i < 8; i++) d.secret_key[i] = v[i * 2 + 1];
        send({}); return;
    }
    case 111: {                                                                         // how it can keep secrets. While it is pairing it tells the keys
        if (d.kind == HOPPER && !d.secret) return;
        std::vector<uint8_t> v = { (uint8_t)(d.kind != HOPPER), (uint8_t)(d.secret ? 101 : 0), 24, 64, 64, (uint8_t)(d.pairing ? 255 : 0) }; v.resize(17);
        if (d.pairing) {
            if (d.kind != HOPPER) for (size_t i = 0; i < 3; i++) v[6 + i] = (uint8_t)(d.key[i * 2 + 1] << 4 | d.key[i * 2]);
            if (d.secret) { for (uint8_t &k : d.secret_key) k = any(); std::copy(d.secret_key.begin(), d.secret_key.end(), v.begin() + 9); }
            d.pairing = false;
        }
        key = nullptr; send(v); if (d.kind != HOPPER) d.coded = true; return;
    }
    case 192: text(d.build); return;
    case 214: for (size_t i = 1; i < length && i <= 8; i++) d.memory[a * 8u + i - 1] = data[i]; send({}); return;   // blocks of 8 bytes for the program's own use
    case 215: send({ &d.memory[a * 8u], &d.memory[a * 8u] + 8 }); return;
    case 232: send({ 0 }); return;
    case 241: text(d.software); return;
    case 242: send({ (uint8_t)d.serial, (uint8_t)(d.serial >> 8), (uint8_t)(d.serial >> 16) }); return;
    case 244: text(d.product); return;
    case 245: text(d.category); return;
    case 246: text(d.maker); return;
    case 251: send({}); d.address = a; return;
    case 252: send({ (uint8_t)d.address }); return;
    }
    auto events = [&] { std::vector<uint8_t> v = { d.count }; for (auto &e : d.events) { v.push_back(e.a); v.push_back(e.b); } send(v); };
    if (d.kind == HOPPER) switch (in[3]) {
    case 109: if (d.secret && length > 2) send_secret(d, { a, (uint8_t)d.orders, (uint8_t)d.left, (uint8_t)d.given, 0, any(), b, data[2], (uint8_t)(d.on ? 0 : 0x80), d.status, 0, 0x30, any(), any() }); return;
    case 160: { for (uint8_t &c : d.cipher) c = any(); auto v = d.cipher; if (d.secret) Des(d.secret_key).encode(v.data()); send({ v.begin(), v.end() }); return; }
    case 161: send({}); return;                                                         // random numbers, for a lock that this hopper does not check
    case 163: { std::vector<uint8_t> v = { (uint8_t)(d.on ? 0 : 0x80), d.status }; if (d.model == 3) v.push_back(0); send(v); return; }
    case 164: d.on = a == 0xA5; send({}); return;
    case 165: if (length > 3 && !d.status) d.status = data[3] ? 2 : 0; send({}); return;            // 2: one coin at a time
    case 166: send({ (uint8_t)d.orders, (uint8_t)d.left, (uint8_t)d.given, 0 }); return;
    case 167: if (!length || !d.on || (data[length - 1] > 1 && d.status) || d.pairing) { send({}, 5); return; }
        if (d.secret && length == 9) { auto v = d.cipher; std::copy_n(data, 8, v.begin()); Des(d.secret_key).decode(v.data()); for (size_t i = 0; i < 8; i++) if ((v[i] ^ data[8]) != d.cipher[i]) { send({}, 5); return; } }
        d.orders = d.orders == 255 ? 1 : d.orders + 1; d.left = data[length - 1]; d.given = 0; d.next = now + COIN_TIME; send({ (uint8_t)d.orders }); return;
    case 168: send({ (uint8_t)d.total, (uint8_t)(d.total >> 8), (uint8_t)(d.total >> 16) }); return;
    case 169: send({ 0x4A }); return;
    case 171: text("GB100A"); return;
    case 172: send({ (uint8_t)d.left }); d.left = 0; return;
    case 217: send({ 0x30 }); return;                                                   // neither nearly empty nor full
    case 247: send({ 0, 0, 0, 0, 0, 0 }); return;
    } else switch (in[3]) {
    case 108: {                                                                         // what coin or note a number is
        const size_t names = d.kind == NOTES ? std::size(note_names) : std::size(coin_names); std::array<uint8_t, 14> v = { a, '.', '.', '.', 0, 0, b, any(), '.', '.', '.', '.', '.', '.' };
        if (a >= 1 && a <= names) { const std::string n = d.kind == NOTES ? note_names[a - 1] : std::string(coin_names[a - 1]).insert(2, "0"); v[1] = '#'; v[2] = (uint8_t)n[0]; v[3] = (uint8_t)n[1]; v[4] = d.kind == NOTES ? 2 : 0; for (size_t i = 0; i < 5; i++) v[8 + i] = (uint8_t)n[2 + i]; v[13] = '1'; }
        if (d.secret) send_secret(d, v); return;
    }
    case 112: d.used = true; if (d.secret && !d.pairing) { const auto &e = d.events; send_secret(d, { any(), d.count, e[0].a, e[0].b, e[1].a, e[1].b, a, any(), e[2].a, e[2].b, e[3].a, e[3].b, e[4].a, e[4].b }); } return;
    case 145: send({ '0', '0', '1' }); return;                                          // currency revision
    case 152: send({ d.path }); return;
    case 153: d.path = a; send({}); return;
    case 154: if (a == 0) { d.waiting = 0; } else if (a == 1 && d.waiting > 0) { int n = d.waiting; d.event((uint8_t)n, 0); d.waiting = 0; } send({}); return;
    case 155: case 156: { const bool ours = length < 2 || (a == 'G' && b == 'B'); if (in[3] == 156) send({ (uint8_t)(ours ? 100 : 0), 0, (uint8_t)(ours ? 2 : 0) }); else send({ (uint8_t)(ours ? 7 : 0), 0 }); return; }      // which notes are of this country, and what one is worth
    case 157: text(a >= 1 && a <= std::size(note_names) ? note_names[a - 1] : "......."); return;
    case 159: case 229: d.used = true; events(); return;
    case 184: text(a >= 1 && a <= std::size(coin_names) ? coin_names[a - 1] : "......"); return;
    case 177: send({}); return;
    case 188: send({ d.path }); return;
    case 189: d.path = a; send({}); return;
    case 209: { size_t k = (size_t)(a & 31) * 4; send({ d.stored[k], d.stored[k + 1 & 127], d.stored[k + 2 & 127], d.stored[k + 3 & 127] }); return; }
    case 210: for (size_t i = 1; i < length; i++) d.stored[((size_t)(a & 31) * 4 + i - 1) & 127] = data[i]; send({}); return;
    case 221: send({ d.sorter }); return;
    case 222: d.sorter = a; send({}); return;
    case 227: send({ d.enabled }); return;
    case 228: d.enabled = a & 1; send({}); return;
    case 230: send({ (uint8_t)d.wanted, (uint8_t)(d.wanted >> 8) }); return;
    case 231: d.wanted = (uint16_t)(a | b << 8); send({}); return;
    case 248: send({ 0 }); return;
    case 249: if (d.kind == COINS) send({ 1, 200 }); else send({ 3, 2 }); return;       // how often the program should ask
    }
}
