/* Machines from before the microprocessor: relays, motors with cams, steppers and lamps on a few rails. There is no program. The "ROM" is a text that lists the parts and the wires between them, and this works out where current flows.
   The words of that text, what each part does and the numbers of its lamps are those of MFME. How the currents are found is our own. Written without a game to try. Capacitors do nothing. */
#include "machine.h"
#include <cctype>
#include <cstring>
#include <map>
namespace {
constexpr int STEP = 1000, DEGREES = 360, NONE = 0xFF, NOWHERE = -1;                    // microseconds between two looks at the circuit: about the time that a relay needs

class Electro final : public Machine {
public:
    explicit Electro(const Game &g) : game(g) {
        if (!g.roms.empty()) read(std::string(g.roms[0].begin(), g.roms[0].end()));
        for (size_t i = 0; i < parts.size(); i++) if (g.memory.size() == parts.size() * 2) parts[i].place = g.memory[i * 2] | g.memory[i * 2 + 1] << 8; else if (parts[i].kind == MOTOR || parts[i].kind == REEL_MOTOR) parts[i].place = parts[i].first_place < 0 ? (int)(i * 97 % DEGREES) : parts[i].first_place % DEGREES;
        reset();
    }
    void reset() override { for (Part &p : parts) { p.on = false; p.turned = 0; } volts.assign(net_count, 0); out.lamp = {}; out.meters = 0; changed = true; to_go = 0; click = bell = 0; }
    void run(int microseconds) override {
        for (to_go += microseconds; to_go >= STEP; to_go -= STEP) { look_at_switches(); turn_motors(); if (changed) { changed = false; solve(); obey(); } noise(); }
        for (const Part &p : parts) if (p.kind == REEL && p.number < (int)out.reel.size()) { const int steps = std::max(1, game.reel[(size_t)p.number].steps); out.reel[(size_t)p.number] = p.place * steps / DEGREES % steps; }
    }
    std::vector<uint8_t> memory() const override { std::vector<uint8_t> v; for (const Part &p : parts) { v.push_back((uint8_t)p.place); v.push_back((uint8_t)(p.place >> 8)); } return v; }       // where everything stands
    uint32_t place() const override { return (uint32_t)parts.size(); }
    CoinTimes coin_times() const override { return { -1, 100, 5, 0 }; }                  // coins are switches like any other
    void turn(Switch which, bool on) override {
        static constexpr int settings[4] = { BACK_DOOR_INPUT, CASH_DOOR_INPUT, REFILL_INPUT, TEST_INPUT }; if (const int n = (int)game.setting(settings[which], NONE); n != NONE) press(n, on);
    }
private:
    enum Kind { NOTHING, SWITCH, MOTOR, RAIL, LAMP, SOLENOID, RELAY, CAM, METER, FUSE, REEL, WIPER, BELL, CONTACT, REEL_WIPER, HOPPER, STEPPER, REEL_MECH, WIPER_CONTACT, CONNECTIONS, NODE, SOUND_ON, SOUND_OFF, COUNTER, CAPACITOR, RESISTOR, DIODE, REEL_MOTOR, KINDS };
    struct Part {
        Kind kind = NOTHING; std::string name; int parent = NOWHERE, number = 0; std::vector<int> children, wire;      // number: among those of its kind, or of its parent. wire: the net at each terminal
        int rated = 0; double ohms = 0; int speed = 0, way = 1, first_place = 0, stops = 1, width = 0; bool flag = false; std::array<bool, DEGREES> profile{};
        bool on = false, blocks = false; int place = 0; double turned = 0;                // on: has current, or is pressed. blocks: a diode the wrong way
        bool load() const { return kind == LAMP || kind == SOLENOID || kind == RELAY || kind == METER || kind == BELL || kind == MOTOR || kind == REEL_MOTOR || kind == RESISTOR; }
    };

    /* The text: a word for the kind, a name in quotes, names of terminals in quotes and numbers. What belongs to a part follows until "End" and the word. */
    struct Token { std::string text; bool quoted; };
    static std::vector<Token> split(const std::string &s) {
        std::vector<Token> all; for (size_t i = 0; i < s.size();) {
            if (isspace((unsigned char)s[i])) { i++; continue; }
            const bool quoted = s[i] == '"'; const size_t from = quoted ? ++i : i; while (i < s.size() && (quoted ? s[i] != '"' && s[i] != '\n' : !isspace((unsigned char)s[i]))) i++;
            all.push_back({ s.substr(from, i - from), quoted }); if (quoted && i < s.size()) i++;
        }
        return all;
    }
    static Kind kind_of(const std::string &word) {
        static constexpr const char *words[KINDS] = { "None", "Switch", "Motor", "Rail", "Lamp", "Solenoid", "Relay", "Cam", "Meter", "Fuse", "Reel", "Wiper", "Bell", "Contact", "ReelWiper", "Hopper", "Stepper", "ReelMech", "WiperContact", "Connections", "Node", "SoundOn", "SoundOff", "CreditCounter", "Capacitor", "Resistor", "Diode", "ReelMotor" };
        if (word == "Counter") return METER; for (int i = 1; i < KINDS; i++) if (word == words[i]) return (Kind)i; return NOTHING;
    }
    int new_net() { nets.push_back((int)nets.size()); return (int)nets.size() - 1; }
    int root(int n) const { while (nets[(size_t)n] != n) n = nets[(size_t)n]; return n; }
    std::string full_name(int i) const { std::string s = parts[(size_t)i].name; for (int p = parts[(size_t)i].parent; p != NOWHERE; p = parts[(size_t)p].parent) s = parts[(size_t)p].name + "." + s; return s; }
    void read(const std::string &text) {
        const std::vector<Token> t = split(text); std::vector<int> inside; std::map<std::string, int> terminals; std::array<int, KINDS> count{}; int group = NOWHERE;
        for (size_t i = 0; i < t.size();) {
            const std::string word = t[i++].text; if (word == "End") { const Kind k = i < t.size() ? kind_of(t[i++].text) : NOTHING; if (k == CONNECTIONS) group = NOWHERE; else if (!inside.empty()) inside.pop_back(); continue; }
            const Kind k = kind_of(word); if (k == NOTHING) continue;
            std::vector<std::string> strings; std::vector<int> numbers;
            if (k == NODE) { std::string n; for (; i < t.size() && kind_of(t[i].text) == NOTHING && t[i].text != "End"; i++) n += (n.empty() ? "" : " ") + t[i].text; if (const auto it = terminals.find(n); it != terminals.end() && group != NOWHERE) nets[(size_t)root(it->second)] = root(group); continue; }
            for (; i < t.size() && (t[i].quoted || isdigit((unsigned char)t[i].text[0]) || t[i].text[0] == '-'); i++) if (t[i].quoted) strings.push_back(t[i].text); else numbers.push_back(atoi(t[i].text.c_str()));
            if (k == CONNECTIONS) { group = new_net(); continue; } if (k == SOUND_ON || k == SOUND_OFF) continue;
            Part p; p.kind = k; if (!strings.empty()) { p.name = strings[0]; strings.erase(strings.begin()); } p.parent = inside.empty() ? NOWHERE : inside.back();
            const auto number = [&](size_t n, int missing = 0) { return n < numbers.size() ? numbers[n] : missing; };
            const Kind above = p.parent == NOWHERE ? NOTHING : parts[(size_t)p.parent].kind; int among = 0; if (p.parent != NOWHERE) for (int c : parts[(size_t)p.parent].children) among += parts[(size_t)c].kind == k;
            p.number = k == SOLENOID || k == WIPER_CONTACT ? (p.parent == NOWHERE ? count[k]++ : among) : count[k]++;
            switch (k) {
            case RAIL: p.rated = number(0); if (strings.empty()) strings.push_back("+VE"); break; case RESISTOR: p.ohms = number(0); break;
            case SWITCH: p.flag = number(0) != 0; break; case SOLENOID: p.flag = number(2) != 0; [[fallthrough]]; case LAMP: case RELAY: case METER: case BELL: p.rated = number(0); p.ohms = number(1); break;
            case MOTOR: case REEL_MOTOR: p.rated = number(0); p.ohms = number(1); p.speed = number(2); if (above == REEL_MECH) p.way = number(3) < 0 ? -1 : 1; else p.first_place = number(3); break;
            case REEL: p.stops = std::clamp(number(0, 1), 1, DEGREES); break; case WIPER: p.stops = above == STEPPER ? parts[(size_t)p.parent].stops : std::clamp(number(0, 1), 1, DEGREES); p.width = number(1); break;
            case REEL_WIPER: p.width = number(0); p.stops = above == REEL ? parts[(size_t)p.parent].stops : 1; break; case STEPPER: case COUNTER: p.stops = std::clamp(number(0, 1), 1, DEGREES); p.flag = number(1) != 0; break;
            case CAM: if (!strings.empty()) { ranges(strings[0], p.profile); strings.clear(); } break; default: break;
            }
            if (k == WIPER) { strings = { "C" }; for (int n = 1; n <= p.stops; n++) strings.push_back(std::to_string(n)); } if (k == WIPER_CONTACT) strings = { "C1", "O1", "C2", "O2", "C3", "O3", "C4", "O4" };
            const int at = (int)parts.size(); if (p.parent != NOWHERE) parts[(size_t)p.parent].children.push_back(at); for (size_t n = 0; n < strings.size(); n++) p.wire.push_back(new_net());
            parts.push_back(p); const std::string name = full_name(at) + "."; for (size_t n = 0; n < strings.size(); n++) terminals[name + strings[n]] = p.wire[n]; inside.push_back(at);
        }
        // From here on the nets are numbered from 0.
        std::map<int, int> number; for (Part &p : parts) for (int &w : p.wire) w = number.emplace(root(w), (int)number.size()).first->second;
        net_count = number.size();
    }
    static void ranges(const std::string &s, std::array<bool, DEGREES> &to) {              // "10-20,45": without the last degree of each
        for (const char *c = s.c_str(); *c;) { char *e; const long from = strtol(c, &e, 10); if (e == c) { c++; continue; } long end = from + 1; c = e; while (*c == ' ') c++; if (*c == '-') end = strtol(c + 1, &e, 10), c = e; for (long i = std::max(0l, from); i < end && i < DEGREES; i++) to[(size_t)i] = true; }
    }

    /* The circuit. */
    bool active(const Part &p) const {                                                  // whether the thing that moves a contact has moved it
        if (p.parent == NOWHERE) return false; const Part &o = parts[(size_t)p.parent];
        switch (o.kind) { case STEPPER: case COUNTER: return !o.place; case SWITCH: return o.on != o.flag; case CAM: return o.parent == NOWHERE || !o.profile[(size_t)parts[(size_t)o.parent].place]; default: return o.on; }
    }
    static std::array<int, 2> studs(const Part &p, int place) {                          // an arm can touch two at once
        std::array<int, 2> s{ NOWHERE, NOWHERE }; const int each = DEGREES / p.stops; for (int i = 0; i <= p.stops; i++) if (std::abs(place - i * each) <= p.width) { if (s[0] == NOWHERE) s[0] = i % p.stops; s[1] = i % p.stops; } return s;
    }
    void solve() {
        joined.resize(net_count); for (size_t i = 0; i < net_count; i++) joined[i] = (int)i;
        const auto find = [&](int n) { while (joined[(size_t)n] != n) n = joined[(size_t)n] = joined[(size_t)joined[(size_t)n]]; return n; }; const auto join = [&](int a, int b) { joined[(size_t)find(a)] = find(b); };
        for (const Part &p : parts) {
            if (p.kind == FUSE && p.wire.size() > 1) join(p.wire[0], p.wire[1]);
            else if (p.kind == CONTACT && p.wire.size() > 1) { const size_t to = active(p) ? 1 : 2; if (to < p.wire.size()) join(p.wire[0], p.wire[to]); }
            else if (p.kind == WIPER && p.parent != NOWHERE) { const Part &o = parts[(size_t)p.parent]; const auto s = o.kind == STEPPER ? std::array<int, 2>{ o.place, o.place } : studs(p, o.place); for (int n : s) if (n != NOWHERE && (size_t)n + 1 < p.wire.size()) join(p.wire[0], p.wire[(size_t)n + 1]); }
            else if (p.kind == REEL_WIPER && p.parent != NOWHERE) { if (const int n = studs(p, parts[(size_t)p.parent].place)[0]; n != NOWHERE) for (int c : p.children) if (const Part &w = parts[(size_t)c]; w.kind == WIPER_CONTACT && w.number == n) for (size_t i = 0; i + 1 < w.wire.size(); i += 2) join(w.wire[i], w.wire[i + 1]); }
        }
        fixed.assign(net_count, false); for (const Part &p : parts) if (p.kind == RAIL && !p.wire.empty()) if (const size_t n = (size_t)find(p.wire[0]); !fixed[n]) { fixed[n] = true; volts[n] = p.rated; }
        struct Link { size_t a, b; double siemens; Part *diode; }; std::vector<Link> links;
        for (Part &p : parts) {
            if (p.kind == DIODE && p.wire.size() > 1) links.push_back({ (size_t)find(p.wire[0]), (size_t)find(p.wire[1]), 1, &p });
            if (!p.load() || p.wire.size() < 2) continue; const double siemens = 1 / std::max(1.0, p.ohms);
            if (p.kind == REEL_MOTOR && p.wire.size() > 2) { links.push_back({ (size_t)find(p.wire[0]), (size_t)find(p.wire[2]), siemens, nullptr }); links.push_back({ (size_t)find(p.wire[1]), (size_t)find(p.wire[2]), siemens, nullptr }); } else links.push_back({ (size_t)find(p.wire[0]), (size_t)find(p.wire[1]), siemens, nullptr });
        }
        // Each net goes to the voltage at which as much current comes in as goes out, again and again until nothing moves.
        std::vector<double> sum(net_count), weight(net_count); for (size_t i = 0; i < net_count; i++) if (!fixed[i]) volts[i] = 0;
        for (int round = 0; round < 400; round++) {
            std::fill(sum.begin(), sum.end(), 0); std::fill(weight.begin(), weight.end(), 0); double moved = 0;
            for (const Link &l : links) { if (l.a == l.b || (l.diode && volts[l.a] < volts[l.b])) continue; sum[l.a] += volts[l.b] * l.siemens; weight[l.a] += l.siemens; sum[l.b] += volts[l.a] * l.siemens; weight[l.b] += l.siemens; }
            for (size_t i = 0; i < net_count; i++) if (!fixed[i] && weight[i] > 0) { const double v = volts[i] + (sum[i] / weight[i] - volts[i]) * 0.9; moved = std::max(moved, std::abs(v - volts[i])); volts[i] = v; }
            if (moved < 0.01) break;
        }
        const auto between = [&](int a, int b) { return volts[(size_t)find(a)] - volts[(size_t)find(b)]; };
        for (Part &p : parts) if (p.load() && p.wire.size() > 1) {
            double v = std::abs(between(p.wire[0], p.wire[1])); if (p.kind == REEL_MOTOR && p.wire.size() > 2) { const double a = std::abs(between(p.wire[0], p.wire[2])), b = std::abs(between(p.wire[1], p.wire[2])); p.way = a >= b ? 1 : -1; v = std::max(a, b); }
            const bool now = v > 1 && v >= p.rated * 0.4; p.blocks = now != p.on; p.on = now;    // blocks: it changed, for obey
        }
    }
    void light(size_t n, bool on) { if (n < out.lamp.size()) out.lamp[n] = on ? 255 : 0; }
    void obey() {
        for (Part &p : parts) if (p.load() && p.blocks) {
            p.blocks = false; const size_t n = (size_t)p.number; Part *o = p.parent == NOWHERE ? nullptr : &parts[(size_t)p.parent];
            switch (p.kind) {
            case LAMP: light(n, p.on); break; case RELAY: light(0x40 + n, p.on); changed = true; click = 1; break; case BELL: light(0x78 + n, p.on); break; case MOTOR: case REEL_MOTOR: light(0x80 + n, p.on); break;
            case METER: if (n < 32) out.meters = p.on ? out.meters | 1u << n : out.meters & ~(1u << n); click = 1; break;
            case SOLENOID:
                light((o ? 0x30 : 0x20) + n, p.on); click = 1; if (!o) break;
                if (o->kind == REEL) { o->on = false; for (int c : o->children) o->on |= parts[(size_t)c].kind == SOLENOID && parts[(size_t)c].on; break; }
                if (p.on || !p.flag) break;                                             // the arm moves when the coil lets go
                if (o->kind == STEPPER) { const int before = o->place; if (n == 0) o->place = o->place + 1 < o->stops ? o->place + 1 : o->flag ? o->place : 0; else if (n == 1) o->place = o->place ? o->place - 1 : o->flag ? 0 : o->stops - 1; else if (n == 2 && o->flag) o->place = 0; changed |= before != o->place; }
                if (o->kind == COUNTER) { const int before = o->place; if (n == 0) o->place = std::min(o->place + 1, o->stops); else if (n == 1) o->place = std::max(0, o->place - 1); changed |= before != o->place; }
                break;
            default: break;
            }
        }
    }
    void look_at_switches() { for (Part &p : parts) if (p.kind == SWITCH && p.number < 256) if (const bool on = inputs[(size_t)p.number >> 3] >> (p.number & 7) & 1; on != p.on) { p.on = on; changed = true; } }
    void turn_motors() {
        for (Part &p : parts) if ((p.kind == MOTOR || p.kind == REEL_MOTOR) && p.on) for (p.turned += p.speed * 6 * (STEP / 1e6); p.turned >= 1; p.turned--) {
            p.place = (p.place + p.way + DEGREES) % DEGREES; for (int c : p.children) if (parts[(size_t)c].kind == CAM || parts[(size_t)c].kind == WIPER) changed = true;
            if (p.parent == NOWHERE) continue; Part &o = parts[(size_t)p.parent];
            if (o.kind == HOPPER) { const bool coin = p.place % 36 < 8; if (coin != o.on) { o.on = coin; changed = true; } }
            if (o.kind == REEL_MECH) for (int c : o.children) if (Part &r = parts[(size_t)c]; r.kind == REEL && (r.on || r.place % (DEGREES / r.stops))) { r.place = (r.place - p.way + DEGREES) % DEGREES; changed = true; }      // a reel only stops where its catch fits
        }
    }
    void noise() {                                                                       // relays click and the bell rings. The recordings of real ones are not ours to give
        bool rings = false; for (const Part &p : parts) rings |= p.kind == BELL && p.on; bell = rings ? 1 : bell * 0.99f;
        for (; heard < SOUND_RATE / 1000; heard++) { seed = seed * 1664525 + 1013904223; click *= 0.985f; phase += 2 * 3.14159265 * 2100 / SOUND_RATE; if (phase > 6.2831853) phase -= 6.2831853; sound.push_back((int16_t)(click * (float)(int16_t)(seed >> 16) * 0.2f + bell * 6000 * std::sin(phase) * (0.6 + 0.4 * std::sin(phase * 1.503)))); }
        heard = 0;
    }
    const Game &game; std::vector<Part> parts; std::vector<int> nets, joined; std::vector<bool> fixed; std::vector<double> volts; size_t net_count = 0; int to_go = 0, heard = 0; bool changed = true; float click = 0, bell = 0; double phase = 0; uint32_t seed = 1;
};
}
std::unique_ptr<Machine> make_electro(const Game &g) { return std::make_unique<Electro>(g); }
