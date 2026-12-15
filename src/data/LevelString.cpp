#include "LevelString.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {
struct Ev { float x; int kind; int val; };   // kind: 0 mode, 1 dual, 2 mini, 3 speed, 4 mirror, 5 gravity
const char* kNames[8] = {"Cube", "Ship", "Ball", "UFO", "Wave", "Robot", "Spider", "Swing"};

int modeOf(int id) {
    switch (id) { case 12: return 0; case 13: return 1; case 47: return 2; case 111: return 3;
                  case 660: return 4; case 745: return 5; case 1331: return 6; case 1933: return 7; }
    return -1;
}
int speedOf(int id) { switch (id) { case 200: return 0; case 201: return 1; case 202: return 2; case 203: return 3; case 1334: return 4; } return -1; }

std::string pct(float v) { char b[16]; std::snprintf(b, sizeof b, "%d%%", (int)(v + 0.5f)); return b; }

// Parses "k,v,k,v" pairs from a segment.
template <class F> void pairs(std::string const& s, F&& f) {
    size_t i = 0;
    while (i < s.size()) {
        size_t a = s.find(',', i); if (a == std::string::npos) break;
        size_t b = s.find(',', a + 1); if (b == std::string::npos) b = s.size();
        f(s.substr(i, a - i), s.substr(a + 1, b - a - 1));
        i = b + 1;
    }
}
}

namespace levelstring {

ModeStats analyze(std::string const& s) {
    ModeStats m;
    if (s.size() < 8) return m;
    size_t semi = s.find(';');
    if (semi == std::string::npos) return m;
    int startMode = 0, startSpeed = 1; bool sMini = false, sDual = false;
    pairs(s.substr(0, semi), [&](std::string const& k, std::string const& v) {
        int n = std::atoi(v.c_str());
        if (k == "kA2") startMode = (n >= 0 && n < 8) ? n : 0;
        else if (k == "kA3") sMini = n != 0;
        else if (k == "kA8") sDual = n != 0;
        else if (k == "kA4") { static const int map[5] = {1, 0, 2, 3, 4}; startSpeed = (n >= 0 && n < 5) ? map[n] : 1; }
    });
    std::vector<Ev> ev;
    float maxX = 0.f;
    size_t i = semi + 1;
    while (i < s.size()) {
        size_t e = s.find(';', i); if (e == std::string::npos) e = s.size();
        if (e > i) {
            int id = -1; float x = 0.f; bool hasX = false;
            size_t j = i;
            while (j < e) {                       // key,value pairs inside [i,e)
                size_t a = s.find(',', j); if (a == std::string::npos || a >= e) break;
                size_t b = s.find(',', a + 1); if (b == std::string::npos || b > e) b = e;
                int key = std::atoi(s.c_str() + j);
                if (key == 1) id = std::atoi(s.c_str() + a + 1);
                else if (key == 2) { x = (float)std::atof(s.c_str() + a + 1); hasX = true; }
                j = b + 1;
            }
            if (id >= 0 && hasX) {
                ++m.objects;
                maxX = std::max(maxX, x);
                int md = modeOf(id), sp = speedOf(id);
                if (md >= 0) ev.push_back({x, 0, md});
                else if (sp >= 0) { ev.push_back({x, 3, sp}); ++m.speedChanges; }
                else if (id == 286) ev.push_back({x, 1, 1});
                else if (id == 287) ev.push_back({x, 1, 0});
                else if (id == 101) ev.push_back({x, 2, 1});
                else if (id == 99) ev.push_back({x, 2, 0});
                else if (id == 45 || id == 46) ++m.mirrors;
                else if (id == 10 || id == 11) ++m.gravityFlips;
            }
        }
        i = e + 1;
    }
    if (m.objects == 0 || maxX <= 0.f) return m;
    std::stable_sort(ev.begin(), ev.end(), [](Ev const& a, Ev const& b) { return a.x < b.x; });
    m.length = maxX; m.startsMini = sMini; m.startsDual = sDual;
    int cur = startMode; bool dual = sDual, mini = sMini; int spd = startSpeed;
    m.maxSpeed = spd;
    float last = 0.f;
    std::array<float, 8> acc{}; float dualLen = 0.f, miniLen = 0.f;
    auto flush = [&](float to) {
        float d = std::max(0.f, std::min(to, maxX) - last);
        acc[cur] += d; if (dual) dualLen += d; if (mini) miniLen += d;
        last = std::max(last, std::min(to, maxX));
    };
    for (auto const& v : ev) {
        flush(v.x);
        switch (v.kind) {
            case 0: cur = v.val; break;
            case 1: dual = v.val != 0; break;
            case 2: mini = v.val != 0; break;
            case 3: spd = v.val; m.maxSpeed = std::max(m.maxSpeed, spd); break;
        }
    }
    flush(maxX);
    for (int k = 0; k < 8; ++k) m.mode[k] = acc[k] * 100.f / maxX;
    m.dual = dualLen * 100.f / maxX; m.mini = miniLen * 100.f / maxX;
    m.valid = true;
    return m;
}

std::string summary(ModeStats const& m, Lang L) {
    using namespace i18n;
    if (!m.valid) return tr(S::M_NONE, L);
    std::vector<std::pair<float, int>> o;
    for (int k = 0; k < 8; ++k) if (m.mode[k] >= 1.f) o.push_back({m.mode[k], k});
    std::sort(o.begin(), o.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
    std::string modes;
    for (auto const& p : o) { if (!modes.empty()) modes += ", "; modes += pct(p.first) + " " + kNames[p.second]; }
    std::string t = trf(S::M_MODES_FMT, L, {modes}) + "\n";
    if (m.dual >= 1.f) t += trf(S::M_DUAL_FMT, L, {pct(m.dual)}) + "\n";
    if (m.mini >= 1.f) t += trf(S::M_MINI_FMT, L, {pct(m.mini)}) + "\n";
    static const char* sp[5] = {"0.5x", "1x", "2x", "3x", "4x"};
    t += trf(S::M_SPEED_FMT, L, {sp[std::clamp(m.maxSpeed, 0, 4)], std::to_string(m.speedChanges)}) + "\n";
    if (m.mirrors > 0) t += trf(S::M_MIRROR_FMT, L, {std::to_string(m.mirrors)}) + "\n";
    return t;
}

std::string compact(ModeStats const& m) {
    if (!m.valid) return "";
    std::string s = "Level gamemodes by distance:";
    for (int k = 0; k < 8; ++k) if (m.mode[k] >= 1.f) s += std::string(" ") + kNames[k] + " " + pct(m.mode[k]) + ";";
    if (m.dual >= 1.f) s += " dual " + pct(m.dual) + ";";
    if (m.mini >= 1.f) s += " mini " + pct(m.mini) + ";";
    return s;
}

}
