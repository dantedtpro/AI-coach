#include "Nlw.hpp"
#include "../util/Text.hpp"
#include <algorithm>
#include <cstdlib>
#include <set>

namespace nlw {
namespace {
State g_state = State::Idle;
std::vector<NlwLevel> g_levels;

// RFC 4180 CSV (quotes, escaped quotes, newlines inside quotes).
std::vector<std::vector<std::string>> csvRows(std::string const& s) {
    std::vector<std::vector<std::string>> rows;
    std::vector<std::string> row; std::string cell; bool q = false;
    auto endCell = [&] { row.push_back(cell); cell.clear(); };
    auto endRow = [&] { endCell(); rows.push_back(std::move(row)); row.clear(); };
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (q) {
            if (c == '"') { if (i + 1 < s.size() && s[i + 1] == '"') { cell += '"'; ++i; } else q = false; }
            else cell += c;
        } else if (c == '"') q = true;
        else if (c == ',') endCell();
        else if (c == '\r') {}
        else if (c == '\n') endRow();
        else cell += c;
    }
    if (!cell.empty() || !row.empty()) endRow();
    return rows;
}

int findCol(std::vector<std::string> const& hdr, std::vector<std::string> const& keys) {
    for (size_t i = 0; i < hdr.size(); ++i) {
        std::string f = txt::fold(hdr[i]);
        for (auto const& k : keys) if (f.find(k) != std::string::npos) return (int)i;
    }
    return -1;
}
std::string cellAt(std::vector<std::string> const& r, int c) { return (c >= 0 && c < (int)r.size()) ? txt::trim(r[c]) : std::string(); }
}

State state() { return g_state; }
void setState(State s) { g_state = s; }
std::vector<NlwLevel> const& all() { return g_levels; }
void set(std::vector<NlwLevel> v) { g_levels = std::move(v); g_state = State::Ready; }

int parseLength(std::string const& s) {
    size_t c = s.find(':');
    if (c == std::string::npos) return -1;
    for (size_t i = 0; i < s.size(); ++i) if (i != c && !std::isdigit((unsigned char)s[i])) return -1;
    if (c + 1 >= s.size()) return -1;
    int m = c == 0 ? 0 : std::atoi(s.substr(0, c).c_str());
    return m * 60 + std::atoi(s.substr(c + 1).c_str());
}

bool parseCsv(std::string const& csv, std::vector<NlwLevel>& out) {
    auto rows = csvRows(csv);
    int cName = -1, cCreator = -1, cLen = -1, cSkill = -1, cEnj = -1, cNotes = -1;
    std::string tier;
    for (auto const& r : rows) {
        if (cName < 0) {                                   // find the header row
            int e = findCol(r, {"enj"});
            int n = findCol(r, {"names", "level"});
            if (e >= 0 && n >= 0) {
                cName = n; cEnj = e;
                cCreator = findCol(r, {"creator"}); cLen = findCol(r, {"length"});
                cSkill = findCol(r, {"skill"}); cNotes = findCol(r, {"description", "notes"});
            }
            continue;
        }
        std::string name = cellAt(r, cName);
        if (name.empty()) continue;
        if (name[0] == '|') {                              // tier banner: "| Beginner Tier"
            std::string t = txt::trim(name.substr(1));
            std::string ft = txt::fold(t);
            if (ft == "shortcuts") continue;
            if (ft.size() > 5 && ft.compare(ft.size() - 5, 5, " tier") == 0) ft.resize(ft.size() - 5);
            tier = ft;
            continue;
        }
        std::string creator = cellAt(r, cCreator);
        if (creator.empty() || tier.empty()) continue;     // shortcut list rows / noise
        NlwLevel l;
        l.name = name; l.creator = creator; l.tier = tier;
        l.lengthText = cellAt(r, cLen); l.lengthSec = parseLength(l.lengthText);
        std::string enj = cellAt(r, cEnj);
        bool digits = !enj.empty() && std::all_of(enj.begin(), enj.end(), [](char c) { return std::isdigit((unsigned char)c); });
        l.enjoyment = digits ? std::atoi(enj.c_str()) : -1;
        l.skillsRaw = cellAt(r, cSkill);
        l.notes = txt::truncateUtf8(cellAt(r, cNotes), 220);
        std::string cur;
        for (char c : l.skillsRaw + ",") {
            if (c == ',') { std::string t = txt::trim(txt::fold(cur)); if (!t.empty()) l.skills.push_back(t); cur.clear(); }
            else cur += c;
        }
        out.push_back(std::move(l));
    }
    return !out.empty();
}

std::vector<std::string> tiers() {
    std::vector<std::string> t;
    for (auto const& l : g_levels) if (std::find(t.begin(), t.end(), l.tier) == t.end()) t.push_back(l.tier);
    return t;
}

std::vector<std::string> skillVocabulary() {
    std::set<std::string> s;
    for (auto const& l : g_levels) for (auto const& k : l.skills) if (k.size() >= 3 && k.size() <= 24) s.insert(k);
    return {s.begin(), s.end()};
}

std::vector<NlwLevel const*> query(NlwQuery const& q) {
    std::vector<NlwLevel const*> r;
    for (auto const& l : g_levels) {
        if (!q.tier.empty() && l.tier != q.tier) continue;
        if (l.enjoyment < q.minEnjoyment) continue;
        if (q.maxLenSec > 0 && (l.lengthSec < 0 || l.lengthSec > q.maxLenSec)) continue;
        if (q.minLenSec > 0 && (l.lengthSec < 0 || l.lengthSec < q.minLenSec)) continue;
        bool ok = true;
        for (auto const& sk : q.skills) {
            bool f = false;
            for (auto const& t : l.skills) if (t.find(sk) != std::string::npos) { f = true; break; }
            if (!f) { ok = false; break; }
        }
        if (ok) r.push_back(&l);
    }
    std::stable_sort(r.begin(), r.end(), [](auto* a, auto* b) { return a->enjoyment > b->enjoyment; });
    if (r.size() > q.n) r.resize(q.n);
    return r;
}
}
